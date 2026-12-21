/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotDungeonMgr.h"
#include "BotAI.h"
#include "BotEventLog.h"
#include "BotExternalPlanner.h"
#include "BotGatherCapacity.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPullPlan.h"
#include "BotResourcePlanner.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "ChallengeModeRun.h"
#include "Creature.h"
#include "CombatManager.h"
#include "BotRotationMgrInternal.h"
#include <algorithm>
#include <set>

using namespace BotRotationDetail;

namespace
{
    /// The reach a lasting ground hazard is searched round a corpse.
    constexpr float BOT_BATTLE_RES_HAZARD_SEARCH_YD = 15.0f;
    /// An open external order on a member counts as its cover this long ahead.
    constexpr uint32 BOT_DEFENSIVE_EXTERNAL_ORDER_COVER_MS = 8000;

    BotOrder::MemberRole RoleOf(Player const* player)
    {
        if (sBotLfgMgr->IsPartyTank(player))
            return BotOrder::MemberRole::Tank;
        if (sBotRotationMgr->IsPartyHealer(player))
            return BotOrder::MemberRole::Healer;
        return BotOrder::MemberRole::Damage;
    }

    bool CanAct(Player const* player)
    {
        return !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
            && !player->HasAuraType(SPELL_AURA_MOD_SILENCE) && !player->HasAuraType(SPELL_AURA_MOD_PACIFY_SILENCE);
    }

    /// Whether \a dead's corpse lies in a lasting hazard: a harmful liquid, or a ground effect (an area trigger, a persistent
    /// area, a creature's harmful aura) it lies inside. A cast in progress, a front arc, a moving wave and an announced impact
    /// pass; the member raised there would not die again at once from them.
    /// \a spell receives the hazard's spell (the liquid's spell for a liquid).
    bool CorpseInHazard(Player* dead, uint32& spell)
    {
        spell = 0;
        if (!dead->GetMap())
            return false;
        BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(dead, dead->GetPositionX(), dead->GetPositionY(), dead->GetPositionZ());
        if (liquid.Contact && liquid.Harmful)
        {
            spell = liquid.SpellId;
            return true;
        }
        for (BotHazard::Hazard const& hazard : BotHazard::Collect(dead, BOT_BATTLE_RES_HAZARD_SEARCH_YD))
        {
            if (hazard.Frontal || hazard.Moving || hazard.LandsAtMs || hazard.TriggerSpellId || !hazard.Inside)
                continue;
            if (BotHazard::GetHazardDistance(dead, hazard) <= hazard.Radius)
            {
                spell = hazard.AuraTriggerSpellId ? hazard.AuraTriggerSpellId : hazard.SpellId;
                return true;
            }
        }
        return false;
    }

    /// One area cast of the pull plan due within the timeline's horizon, with its learned damage on one member.
    struct PlannedAreaHit
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 LandMs = 0;              // game time
        float Damage = 0.0f;
    };

    /// The pull plan's declared boss casts (`BotPullPlan`) of \a party that land within \a horizonMs: an area cast (an effect
    /// with a radius) not seen to start yet, with the learned damage it deals one member (per cast, else per hit; a cast with
    /// no learned damage is left out).
    std::vector<PlannedAreaHit> PlannedAreaHits(BotInstanceController& controller, ObjectGuid party, Map* map, uint32 gameNow,
        uint32 horizonMs)
    {
        std::vector<PlannedAreaHit> out;
        auto const found = controller.PullPlanBoard().Parties.find(party);
        if (found == controller.PullPlanBoard().Parties.end() || !found->second.Has || !found->second.Engaged)
            return out;
        BotPullPlanBoard::Party const& pull = found->second;
        uint32 const msNow = getMSTime();
        Difficulty const difficulty = map->GetDifficultyID();
        for (BotPullPlan::Entry const& entry : pull.Plan.Entries)
        {
            if (entry.Kind != BotPullPlan::EntryKind::Cast || !entry.Spell || entry.ActualMs >= 0)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.Spell, difficulty);
            if (!info || !info->IsAffectingArea())
                continue;
            uint32 const landAt = pull.PullMs + entry.AtMs + uint32(std::max<int32>(0, info->CalcCastTime()));
            int64 const inMs = BotOrder::Diff(landAt, msNow);
            if (inMs <= 0 || inMs > int64(horizonMs))
                continue;
            uint32 const casterEntry = entry.CasterEntry ? entry.CasterEntry : pull.BossEntry;
            float damage = 0.0f, hits = 0.0f, durationMs = 0.0f;
            uint32 casts = 0, hitCount = 0;
            if (!sBotHealPredict->LearnedCast(casterEntry, entry.Spell, uint8(difficulty), damage, hits, durationMs, casts))
                if (!sBotHealPredict->Learned(casterEntry, entry.Spell, uint8(difficulty), damage, hitCount))
                    continue;
            if (damage <= 0.0f)
                continue;
            out.push_back({ pull.Boss, entry.Spell, gameNow + uint32(inMs), damage });
        }
        return out;
    }

    uint32 RemainingMs(Player* player, SpellInfo const* info)
    {
        if (player->GetSpellHistory()->IsReady(info))
            return 0;
        return uint32(std::max<int64>(1, std::chrono::duration_cast<Milliseconds>(player->GetSpellHistory()->GetRemainingCooldown(info)).count()));
    }

    /// The raid haste spells a lust order casts (Bloodlust, Heroism, Time Warp, Fury of the Aspects), and the auras they and
    /// the hunter pet's Primal Rage leave on the raid.
    constexpr uint32 BOT_LUST_AURAS[] = { 2825, 32182, 80353, 390386, 264667 };
    /// The exhaustion auras that refuse a lust.
    constexpr uint32 BOT_LUST_EXHAUSTION_AURAS[] = { 57724, 57723, 80354, 390435, 264689, 95809 };
    /// A lust order's member is in the fight within this of the boss.
    constexpr float BOT_LUST_REACH_YD = 40.0f;

    bool IsSated(Player const* player)
    {
        for (uint32 aura : BOT_LUST_EXHAUSTION_AURAS)
            if (player->HasAura(aura))
                return true;
        return false;
    }

    /// The members of \a group on \a map.
    std::vector<Player*> MembersOn(Group* group, Map* map)
    {
        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource())
                if (member->IsInWorld() && member->GetMap() == map)
                    members.push_back(member);
        return members;
    }
}

void BotRotationMgr::PlanResourceOrders(BotInstanceController& controller, Map* map)
{
    PlanBattleResOrders(controller, map);
    PlanDefensiveOrders(controller, map);
    PlanLustOrders(controller, map);
    BotOrder::EmitChanges(controller.OrderBoard(), map);
}

void BotRotationMgr::PlanBattleResOrders(BotInstanceController& controller, Map* map)
{
    BotBattleResPlan::Lane lane = controller.BattleResLane();
    BotBattleResPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    BotBattleResPlan::Snapshot snapshot;
    snapshot.NowMs = now;

    bool const enabled = sBotConfig->Controller.BattleResOrders
        && sBotConfig->Resurrect.Enabled;
    InstanceMap* const instance = map->ToInstanceMap();
    InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
    bool const encounter = script && script->IsEncounterInProgress();
    // A keystone run's charges are the whole dungeon's: a tank or healer that dies in a trash fight is raised in it, as
    // retail groups do; the damage dealers wait for the resurrection after the fight.
    bool const keystone = script && script->IsKeystoneCombatResurrection();
    snapshot.Encounter = encounter;
    snapshot.Charges = script ? script->GetCombatResurrectionCharges() : 0;

    std::map<ObjectGuid, uint32> hazardSpells;
    if (enabled)
    {
        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> const members = MembersOn(group, map);
            if (members.empty())
                continue;
            bool const fighting = std::any_of(members.begin(), members.end(),
                [](Player const* member) { return member->IsAlive() && member->IsInCombat(); });
            bool const window = encounter || (keystone && fighting);
            if (window)
            {
                snapshot.Encounter = true;
                snapshot.Parties.push_back(groupGuid);
            }

            std::vector<Player*> dead;
            for (Player* const member : members)
            {
                if (member->IsAlive())
                {
                    snapshot.Living.push_back(member->GetGUID());
                    continue;
                }
                dead.push_back(member);
                BotBattleResPlan::Dead entry;
                entry.Guid = member->GetGUID();
                entry.Name = member->GetName();
                entry.Party = groupGuid;
                entry.Role = RoleOf(member);
                auto const since = lane.Own().DeadSince.find(entry.Guid);
                entry.DiedMs = since != lane.Own().DeadSince.end() ? since->second : now;
                entry.Requested = member->IsResurrectRequested();
                entry.Needed = encounter || entry.Role == BotOrder::MemberRole::Tank || entry.Role == BotOrder::MemberRole::Healer;
                uint32 hazardSpell = 0;
                entry.InHazard = window && CorpseInHazard(member, hazardSpell);
                if (entry.InHazard)
                    hazardSpells[entry.Guid] = hazardSpell;
                snapshot.Dead.push_back(std::move(entry));
            }
            if (dead.empty())
                continue;

            for (Player* const member : members)
            {
                if (!member->IsAlive() || !sBotMgr->IsBotLoggedIn(member->GetGUID()))
                    continue;
                ResurrectSpells const spells = GetResurrectSpells(member);
                if (!spells.BattleRes)
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(spells.BattleRes, DIFFICULTY_NONE);
                if (!info)
                    continue;
                BotBattleResPlan::Agent agent;
                agent.Bot = member->GetGUID();
                agent.Name = member->GetName();
                agent.Party = groupGuid;
                agent.Role = RoleOf(member);
                agent.CanAct = CanAct(member);
                agent.Spell = spells.BattleRes;
                agent.ReadyInMs = RemainingMs(member, info);
                float const range = ResurrectRange(member, true);
                for (Player* const corpse : dead)
                    if (member->IsWithinDistInMap(corpse, range) && member->IsWithinLOSInMap(corpse))
                        agent.InReach.push_back(corpse->GetGUID());
                snapshot.Agents.push_back(std::move(agent));
            }
        }
    }

    lane.Sweep(snapshot, config);
    std::vector<BotBattleResPlan::Held> held;
    std::vector<BotBattleResPlan::Order> orders = BotBattleResPlan::PlanBattleRes(snapshot, lane, config, held);
    lane.Commit(snapshot, std::move(orders));

    // One row per member and reason a need was held for, while the member stays dead.
    for (BotBattleResPlan::Held const& hold : held)
    {
        std::pair<ObjectGuid, uint32> const key{ hold.Target, uint32(hold.Why) };
        std::vector<std::pair<ObjectGuid, uint32>>& logged = lane.Own().HeldLogged;
        if (std::find(logged.begin(), logged.end(), key) != logged.end())
            continue;
        logged.push_back(key);
        BotEvent event("Group", "controller", "battle_res_hold");
        if (Player const* const player = ObjectAccessor::GetPlayer(map, hold.Target))
            event.Bot(player);
        event.By("framework").Str("target", hold.Name).UInt("party", hold.Party.GetCounter())
            .Str("target_role", BotOrder::MemberRoleName(hold.Role)).Str("reason", BotOrder::ReasonName(hold.Why))
            .UInt("charges", snapshot.Charges).UInt("in_flight", lane.InFlight(snapshot))
            .Int("dead_for_ms", BotOrder::Diff(now, hold.DiedMs)).UInt("dead", uint32(snapshot.Dead.size()))
            .UInt("hazard_spell", hazardSpells.count(hold.Target) ? hazardSpells[hold.Target] : 0).Emit();
    }
}

void BotRotationMgr::PlanDefensiveOrders(BotInstanceController& controller, Map* map)
{
    BotDefensivePlan::Lane lane = controller.DefensiveLane();
    BotDefensivePlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    BotDefensivePlan::Snapshot snapshot;
    snapshot.NowMs = now;

    if (sBotConfig->Controller.DefensiveOrders && sBotTimeline->PredictedDefensive())
    {
        BotExternalPlan::Config const externalConfig;
        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> const members = MembersOn(group, map);
            if (std::none_of(members.begin(), members.end(), [](Player const* member) { return member->IsAlive() && member->IsInCombat(); }))
                continue;
            snapshot.Parties.push_back(groupGuid);

            std::vector<PlannedAreaHit> const planned = PlannedAreaHits(controller, groupGuid, map, now, sBotTimeline->HorizonMs());
            for (Player* const player : members)
            {
                BotRotationDsl::Program const* const program = RotationProgramOf(player);
                if (!program)
                    continue;
                std::vector<uint32> const spells = SelfDeadlySpellsOf(*program);
                if (spells.empty())
                    continue;
                BotDefensivePlan::Member member;
                member.Guid = player->GetGUID();
                member.Name = player->GetName();
                member.Party = groupGuid;
                member.Alive = player->IsAlive();
                member.HealthPct = player->GetHealthPct();
                if (member.Alive)
                {
                    for (uint32 spell : spells)
                    {
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
                        if (!info || !player->HasSpell(spell))
                            continue;
                        BotDefensivePlan::Defensive defensive;
                        defensive.Spell = spell;
                        defensive.ReadyInMs = RemainingMs(player, info);
                        int32 const duration = info->GetMaxDuration();
                        defensive.DurationMs = duration > 0 ? uint32(duration) : 0;
                        defensive.RecoveryMs = SpellRecoveryMs(info, player);
                        if (Aura const* const aura = player->GetAura(spell, player->GetGUID()))
                            defensive.StandsUntilMs = now + uint32(aura->GetDuration() > 0 ? aura->GetDuration() : 10000);
                        member.Defensives.push_back(defensive);
                    }
                    member.CoveredUntilMs = ExternalAuraEndMs(player, now);
                    if (controller.ExternalLane().OpenOrderOn(member.Guid, now, externalConfig.OutcomeMs))
                        member.CoveredUntilMs = std::max(member.CoveredUntilMs, now + BOT_DEFENSIVE_EXTERNAL_ORDER_COVER_MS);

                    // The predicted hit: the timeline ability that takes the member's projection below the floor once the
                    // claimed externals are walked in, at its first landing on the member.
                    BotTimeline::ListPtr list;
                    BotTimeline::View const view = TimelineViewOf(player, nullptr, &list);
                    if (list && view.Present && view.DeadlyClaimed && view.ByAbility && view.Driver >= 0)
                    {
                        BotTimeline::Entry const& driver = list->Entries[uint32(view.Driver)];
                        for (BotTimeline::Member const& projected : list->Members)
                        {
                            if (projected.Guid != member.Guid)
                                continue;
                            for (BotTimeline::PathEvent const& event : projected.Events)
                                if (event.Kind == 0 && event.Entry == view.Driver)
                                {
                                    uint32 const landMs = list->BuiltMs + event.Ms;
                                    if (BotOrder::After(landMs, now))
                                        member.Hits.push_back({ driver.Caster, driver.SpellId, landMs, view.ClaimedLowestPct });
                                    break;
                                }
                            break;
                        }
                    }
                    // The pull plan's area casts: one whose learned damage takes the member below the timeline's floor.
                    float const maxHealth = float(std::max<uint64>(1, player->GetMaxHealth()));
                    float const floor = maxHealth * float(sBotTimeline->DeadlyFloorPct()) / 100.0f;
                    for (PlannedAreaHit const& hit : planned)
                        if (float(player->GetHealth()) - hit.Damage < floor)
                            member.Hits.push_back({ hit.Caster, hit.Spell, hit.LandMs, (float(player->GetHealth()) - hit.Damage) * 100.0f / maxHealth });
                }
                snapshot.Members.push_back(std::move(member));
            }
        }
    }

    lane.Sweep(snapshot, config);
    std::vector<BotDefensivePlan::Order> orders = BotDefensivePlan::PlanDefensives(snapshot, lane, config);
    lane.Commit(snapshot, std::move(orders));

    // One row per predicted hit once its watch ends: what was ordered for it and the member's lowest health.
    for (BotDefensivePlan::Need& need : lane.Needs())
    {
        if (need.Reported || !BotOrder::After(now, need.LandMs + config.WatchMs))
            continue;
        need.Reported = true;
        BotOrder::Order const* const order = need.Order ? controller.OrderBoard().Find(need.Order) : nullptr;
        BotEvent event("Group", "controller", "defensive_hit");
        if (Player const* const player = ObjectAccessor::GetPlayer(map, need.Member))
            event.Bot(player);
        event.By("framework").Str("member", need.Name).UInt("party", need.Party.GetCounter())
            .UInt("caster_guid", need.Caster.GetCounter()).UInt("driver_spell", need.Spell)
            .Real("projected_pct", need.ProjectedPct).Real("lowest_pct", need.LowestPct).Bool("died", need.Died)
            .Bool("covered", need.CoveredUntilMs && !BotOrder::After(need.LandMs, need.CoveredUntilMs))
            .Bool("own_standing", need.OwnStanding).Bool("no_defensive", need.NoDefensive).UInt("orders", need.Orders)
            .UInt("order_id", need.Order).Str("order_state", order ? BotOrder::StateName(order->State) : "")
            .Str("order_reason", order ? BotOrder::ReasonName(order->Why) : "").UInt("spell", order ? order->Spell : 0)
            .Int("fired_lead_ms", order && order->Defense.FiredMs ? BotOrder::Diff(order->Defense.LandMs, order->Defense.FiredMs) : 0)
            .Int("predicted_for_ms", BotOrder::Diff(need.LandMs, need.FirstMs))
            .Int("last_seen_before_land_ms", BotOrder::Diff(need.LandMs, need.LastMs)).Emit();
    }
}

void BotRotationMgr::RunBattleResOrders(Player* bot)
{
    BotBattleResPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    struct Mine { uint64 Id; BotOrder::OrderState State; ObjectGuid Target; uint32 StateMs; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        for (BotOrder::Order const& order : controller->BattleResLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotOrder::Reason::Own && BotOrder::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Target, order.StateMs });
    }
    if (mine.empty())
        return;

    ResurrectSpells const spells = GetResurrectSpells(bot);
    SpellInfo const* const info = spells.BattleRes ? sSpellMgr->GetSpellInfo(spells.BattleRes, DIFFICULTY_NONE) : nullptr;
    std::vector<std::pair<uint64, BotOrder::Reason>> answers;
    for (Mine const& order : mine)
    {
        using Reason = BotOrder::Reason;
        Player* const target = ObjectAccessor::GetPlayer(*bot, order.Target);
        Reason refusal = Reason::None;
        if (!bot->IsAlive())
            refusal = Reason::Dead;
        else if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            refusal = Reason::Stunned;
        else if (bot->HasAuraType(SPELL_AURA_MOD_SILENCE) || bot->HasAuraType(SPELL_AURA_MOD_PACIFY_SILENCE))
            refusal = Reason::Silenced;
        else if (!info)
            refusal = Reason::NotKnown;
        else if (!bot->GetSpellHistory()->IsReady(info))
            refusal = Reason::Cooldown;
        else if (!target || target->IsAlive() || target->GetMap() != bot->GetMap())
            refusal = Reason::TargetDead;
        else if (!bot->IsWithinDistInMap(target, ResurrectRange(bot, true)) || !bot->IsWithinLOSInMap(target))
            refusal = Reason::Range;
        else if (order.State == BotOrder::OrderState::Accepted && BotOrder::Diff(now, order.StateMs) > int64(config.FireTimeoutMs))
            refusal = Reason::Busy;
        if (order.State == BotOrder::OrderState::Issued || refusal != Reason::None)
            answers.emplace_back(order.Id, refusal);
    }
    if (answers.empty())
        return;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    BotOrder::Board& orders = controller->OrderBoard();
    for (auto const& [id, refusal] : answers)
        orders.Ack(id, refusal, now);
    BotOrder::EmitChanges(orders, bot->GetMap());
}

std::optional<ObjectGuid> BotRotationMgr::BattleResOrderTarget(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return std::nullopt;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return std::nullopt;
    BotBattleResPlan::Lane lane = controller->BattleResLane();
    if (!lane.Planned(group->GetGUID()))
        return std::nullopt;
    BotOrder::Order const* const order = lane.AcceptedOrderOf(bot->GetGUID());
    return order ? order->Target : ObjectGuid::Empty;
}

uint64 BotRotationMgr::FireBattleResOrder(Player* bot, Unit* target, uint32 spell)
{
    Group const* const group = bot->GetGroup();
    if (!group || !target)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    uint64 const id = controller->BattleResLane().Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), target->GetGUID(),
        target->GetName(), spell, GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
    return id;
}

void BotRotationMgr::NoteBattleResOutcome(ObjectGuid raiser, Player* target, bool accepted)
{
    if (!target || raiser.IsEmpty())
        return;
    BotControllerRef const controller = BotControllerRef::OfObject(target);
    if (!controller)
        return;
    controller->BattleResLane().Outcome(raiser, target->GetGUID(), accepted, GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), target->GetMap());
}

void BotRotationMgr::RunDefensiveOrders(Player* bot)
{
    uint32 const now = GameTime::GetGameTimeMS();
    struct Mine { uint64 Id; BotOrder::OrderState State; uint32 Spell; uint32 FireAtMs; uint32 DeadlineMs; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        for (BotOrder::Order const& order : controller->DefensiveLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotOrder::Reason::Own && BotOrder::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Spell, order.Defense.FireAtMs, order.Defense.DeadlineMs });
    }
    if (mine.empty())
        return;

    std::vector<std::pair<uint64, BotOrder::Reason>> answers;
    Mine const* due = nullptr;
    for (Mine const& order : mine)
    {
        using Reason = BotOrder::Reason;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE);
        Reason refusal = Reason::None;
        if (!bot->IsAlive())
            refusal = Reason::Dead;
        else if (!info || !bot->HasSpell(order.Spell))
            refusal = Reason::NotKnown;
        else if (int64(RemainingMs(bot, info)) > BotOrder::Diff(order.FireAtMs, now))
            refusal = Reason::Cooldown;
        if (order.State == BotOrder::OrderState::Issued || refusal != Reason::None)
            answers.emplace_back(order.Id, refusal);
        if (refusal == Reason::None && order.State == BotOrder::OrderState::Accepted && !BotOrder::After(order.FireAtMs, now))
            due = &order;
    }
    if (!answers.empty())
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        BotOrder::Board& orders = controller->OrderBoard();
        for (auto const& [id, refusal] : answers)
            orders.Ack(id, refusal, now);
        BotOrder::EmitChanges(orders, bot->GetMap());
    }
    if (!due || !CanAct(bot))
        return;

    // The hit is due: the defensive is cast now (it is off the global cooldown for most specs; one on it waits a tick).
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(due->Spell, DIFFICULTY_NONE);
    if (!info || bot->GetSpellHistory()->HasGlobalCooldown(info))
        return;
    SpellCastResult result;
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        result = bot->CastSpell(bot, due->Spell);
    }
    if (result == SPELL_CAST_OK)
    {
        BotEvent("Combat", "rotation", "defensive_order").Bot(bot).UInt("spell", due->Spell).UInt("order_id", due->Id)
            .Int("land_in_ms", BotOrder::Diff(due->DeadlineMs, now)).Real("hp_pct", bot->GetHealthPct()).Emit();
        OnTimelineDefensiveCast(bot, info);
    }
    else if (SkipLogOnce(bot, 0xF0000050u | (due->Spell & 0xFFFF)))
        BotEvent("Combat", "rotation", "defensive_order").Bot(bot).Str("what", "refused").UInt("spell", due->Spell)
            .UInt("order_id", due->Id).UInt("result", uint32(result)).Emit();
}

bool BotRotationMgr::DefensiveOrderHolds(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    return controller && controller->DefensiveLane().Holds(bot->GetGUID(), GameTime::GetGameTimeMS());
}

uint64 BotRotationMgr::FireDefensiveOrder(Player* bot, SpellInfo const* info)
{
    Group const* const group = bot->GetGroup();
    if (!group || !info)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    uint64 const id = controller->DefensiveLane().Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), info->Id,
        bot->HasAura(info->Id, bot->GetGUID()), GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
    return id;
}

void BotRotationMgr::PlanLustOrders(BotInstanceController& controller, Map* map)
{
    BotLustPlan::Lane lane = controller.LustLane();
    BotLustPlan::Config const config;
    BotLustPlan::Snapshot snapshot;
    snapshot.NowMs = getMSTime();

    // The members with a lust spell, and the raid haste aura on the engaged party: its caster and the members carrying it.
    auto const readParty = [&](BotLustPlan::Party& party, Group* group, bool engaged)
    {
        for (Player* const member : MembersOn(group, map))
        {
            for (uint32 const spell : BOT_LUST_AURAS)
            {
                if (spell != 264667 && member->HasSpell(spell))
                {
                    ++party.Candidates;
                    break;
                }
            }
            if (!engaged)
                continue;
            for (uint32 const spell : BOT_LUST_AURAS)
                if (Aura const* const aura = member->GetAura(spell))
                {
                    ++party.Buffed;
                    if (!party.Spent)
                    {
                        party.Spent = true;
                        party.SpentBy = aura->GetCasterGUID();
                        party.SpentSpell = spell;
                        Unit const* const caster = aura->GetCaster();
                        Player const* const owner = caster ? caster->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
                        if (owner)
                        {
                            party.SpentBy = owner->GetGUID();
                            party.SpentByName = owner->GetName();
                        }
                    }
                    break;
                }
        }
    };

    // The trash of a running Mythic Keystone: a party out of a boss pull lusts once a creature of a route pull the guide's
    // `lust` lines name is in its pull (the one of most maximum health among them), by the member with a lust spell ready
    // within the order's reach of that creature, the pull plan's moment after it qualifies. No member may be sated.
    std::map<ObjectGuid, BotLustPlan::KeystonePull>& pulls = controller.ResourceBoard().Lust.KeystonePulls;
    std::set<ObjectGuid> trashParties;
    InstanceMap const* const instance = map->ToInstanceMap();
    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
    if (challenge && challenge->GetState() == ChallengeModeRunState::Running)
    {
        std::set<ObjectGuid> groups;
        for (MapReference const& reference : map->GetPlayers())
            if (Player const* const player = reference.GetSource())
                if (Group const* const group = player->GetGroup())
                    groups.insert(group->GetGUID());
        for (ObjectGuid const& groupGuid : groups)
        {
            auto const planned = controller.PullPlanBoard().Parties.find(groupGuid);
            if (planned != controller.PullPlanBoard().Parties.end() && planned->second.Has && planned->second.Engaged)
            {
                pulls.erase(groupGuid);
                continue;
            }
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> const members = MembersOn(group, map);
            bool const engaged = std::any_of(members.begin(), members.end(), [](Player const* member) { return member->IsAlive() && member->IsInCombat(); });
            if (!engaged)
            {
                pulls.erase(groupGuid);
                continue;
            }
            auto [it, fresh] = pulls.try_emplace(groupGuid);
            BotLustPlan::KeystonePull& pull = it->second;
            if (fresh)
                pull.PullMs = snapshot.NowMs;
            // A chained gather with a guide stand that holds a `lust` route pull lusts at the stand's start (the reference
            // lusts 3.3 s after its first stand): the route pull's creatures joining the fight during the gather do not
            // qualify it before the stand, and at the stand every creature fighting the party may be the order's victim.
            BotInstanceController::Run const* const run = controller.FindRun(groupGuid);
            bool const standGather = run && run->MapId == map->GetId() && run->Chain.StandKind != BotDungeonMgr::ChainStandKind::None
                && (run->Chain.ChainGathering || run->Chain.ChainFighting);
            uint32 standPull = 0;
            if (standGather)
                for (std::vector<ObjectGuid> const* guids : { &run->Chain.ChainOrder, &run->Pack })
                    for (ObjectGuid const& guid : *guids)
                        if (Creature const* const creature = ObjectAccessor::GetCreature(*members.front(), guid); creature && !standPull)
                            standPull = BotInstanceController::KeystoneLustPull(map->GetId(), creature->GetSpawnId());
            // The guide's chain holds the `lust` route pull even when the gather took only part of it (the capacity lane
            // trims a chain to the packs the party can kill, and a trimmed gather that leaves the stand's own pack out is
            // fought where the puller stops, a stand of no kind): that chain's first stand is still the reference's lust
            // moment. A stand of no kind sets no `StandAtMs`: it starts when the puller stops for the pack to close on it,
            // and holds while the party fights the gathered pack.
            bool const chainGather = run && run->MapId == map->GetId() && run->Chain.ChainId
                && (run->Chain.ChainGathering || run->Chain.ChainFighting);
            if (chainGather && !standPull)
                for (uint64 const spawn : sBotDungeonMgr->PullChainSpawns(run->MapId, run->Chain.ChainId))
                    if ((standPull = BotInstanceController::KeystoneLustPull(map->GetId(), spawn)))
                        break;
            // A pull the gather gate takes `forced` (its projection says the party cannot outlast it) is a lust pull too, at
            // its stand's start when it is a chained gather: the lust is planned for the pull the party is least able to survive.
            std::set<ObjectGuid> const* forcedCreatures = nullptr;
            bool const forced = BotGatherCapacity::ForcedFight(controller, groupGuid, &forcedCreatures);
            bool const standWait = standPull || (forced && chainGather);
            bool const atStand = standWait && (run->Chain.StandAtMs || run->Pull.WalkCollapseMs
                || (run->Chain.StandKind == BotDungeonMgr::ChainStandKind::None && run->Chain.ChainFighting));
            if (pull.Victim.IsEmpty() && (!standWait || atStand))
            {
                Creature const* victim = nullptr;
                uint32 victimPull = 0;
                for (Player* const member : members)
                    for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
                    {
                        Unit* const other = reference->GetOther(member);
                        Creature const* const creature = other ? other->ToCreature() : nullptr;
                        if (!creature || !creature->IsAlive() || creature->IsDungeonBoss() || creature->isWorldBoss())
                            continue;
                        bool const forcedOne = forced && forcedCreatures && forcedCreatures->count(creature->GetGUID());
                        uint32 routePull = atStand && standPull ? standPull : BotInstanceController::KeystoneLustPull(map->GetId(), creature->GetSpawnId());
                        if (forcedOne && !routePull)
                            if (BotDungeonRoute::Route const* const route = run ? run->PullRoute.Route.get() : nullptr)
                                if (BotDungeonRoute::Pull const* const routed = route->PullOfSpawn(creature->GetSpawnId()))
                                    routePull = routed->Number;
                        if ((!routePull && !forcedOne) || (atStand && run->Chain.StandPos.GetExactDist2d(creature) > BOT_LUST_REACH_YD / 2.0f
                            && run->Chain.StandKind == BotDungeonMgr::ChainStandKind::Party))
                            continue;
                        if (!victim || creature->GetMaxHealth() > victim->GetMaxHealth())
                        {
                            victim = creature;
                            victimPull = routePull;
                        }
                    }
                bool const sated = std::any_of(members.begin(), members.end(), [](Player const* member) { return member->IsAlive() && IsSated(member); });
                // A guide lust pull is passed by while the gate's forecast names a forced route pull before the guide's next
                // lust pull: the lust is held for it.
                uint32 heldFor = 0;
                if (victim && !forced && victimPull)
                    if (BotGatherCapacity::Ahead const* const ahead = BotGatherCapacity::ForcedAhead(controller, groupGuid))
                    {
                        uint32 const nextLust = BotInstanceController::NextKeystoneLustPull(map->GetId(), victimPull);
                        for (uint32 const number : ahead->Pulls)
                            if (number > victimPull && (!nextLust || number < nextLust) && !heldFor)
                                heldFor = number;
                    }
                if (heldFor)
                {
                    static std::mutex heldLock;
                    static std::set<std::pair<uint64, uint32>> heldLogged;
                    std::lock_guard<std::mutex> hold(heldLock);
                    if (heldLogged.size() > 4096)
                        heldLogged.clear();
                    if (heldLogged.emplace(groupGuid.GetRawValue(0) ^ (uint64(map->GetInstanceId()) << 40), victimPull).second)
                        BotEvent("Combat", "controller", "keystone_lust").By("framework").UInt("party", groupGuid.GetCounter()).Str("at", "held")
                            .UInt("route_pull", victimPull).UInt("forced_pull", heldFor).UInt("victim_entry", victim->GetEntry())
                            .Bool("sated", sated).UInt("instance_id", map->GetInstanceId()).Emit();
                }
                if (victim && !sated && !heldFor)
                {
                    Player const* caster = nullptr;
                    uint32 casterSpell = 0;
                    for (Player const* const member : members)
                    {
                        if (!member->IsAlive() || (caster && member->GetGUID() > caster->GetGUID())
                            || !member->IsWithinDistInMap(victim, BOT_LUST_REACH_YD))
                            continue;
                        for (uint32 const spell : BOT_LUST_AURAS)
                        {
                            SpellInfo const* const info = spell != 264667 && member->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
                            if (info && member->GetSpellHistory()->IsReady(info))
                            {
                                caster = member;
                                casterSpell = spell;
                                break;
                            }
                        }
                    }
                    if (caster)
                    {
                        pull.Victim = victim->GetGUID();
                        pull.VictimEntry = victim->GetEntry();
                        pull.QualifiedMs = snapshot.NowMs - pull.PullMs;
                        pull.Bot = caster->GetGUID();
                        pull.BotName = caster->GetName();
                        pull.Spell = casterSpell;
                        BotEvent("Combat", "controller", "keystone_lust").Bot(caster).By("framework").UInt("party", groupGuid.GetCounter()).UInt("spell", casterSpell).UInt("victim_entry", pull.VictimEntry)
                            .UInt("victim_spawn", victim->GetSpawnId()).UInt("route_pull", victimPull).UInt("victim_max_hp", victim->GetMaxHealth()).UInt("from_pull_ms", pull.QualifiedMs)
                            .Str("at", forced ? (atStand ? "forced_stand" : "forced") : atStand ? "stand" : "route_pull")
                            .Int("from_stand_ms", atStand && run->Chain.StandAtMs ? BotOrder::Diff(snapshot.NowMs, run->Chain.StandAtMs) : 0).Emit();
                    }
                }
            }
            BotLustPlan::Party party;
            party.Guid = groupGuid;
            party.Boss = pull.Victim;
            party.BossEntry = pull.VictimEntry;
            party.Engaged = true;
            party.PullMs = pull.PullMs;
            if (!pull.Bot.IsEmpty())
            {
                party.EntryId = 1;
                party.EntryAtMs = pull.QualifiedMs + BotPullPlan::LustMomentMs;
                party.EntryEndMs = party.EntryAtMs + BotPullPlan::LustWindowMs;
                party.Bot = pull.Bot;
                party.BotName = pull.BotName;
                party.Spell = pull.Spell;
            }
            readParty(party, group, true);
            trashParties.insert(groupGuid);
            snapshot.Parties.push_back(std::move(party));
        }
    }
    else
        pulls.clear();

    for (auto const& [partyGuid, plan] : controller.PullPlanBoard().Parties)
    {
        if (!plan.Has || trashParties.count(partyGuid))
            continue;
        BotLustPlan::Party party;
        party.Guid = partyGuid;
        party.Boss = plan.Boss;
        party.BossEntry = plan.BossEntry;
        party.Engaged = plan.Engaged;
        party.PullMs = plan.PullMs;
        // The plan's lust entry still to cast: the last one planned (an entry lost to a death or a refusal stays before it).
        for (BotPullPlan::Entry const& entry : plan.Plan.Entries)
            if (entry.Kind == BotPullPlan::EntryKind::Lust && entry.ActualMs < 0)
            {
                party.EntryId = entry.Id;
                party.EntryAtMs = entry.AtMs;
                party.EntryEndMs = entry.EndMs;
                party.Bot = entry.Bot;
                party.BotName = entry.BotName;
                party.Spell = entry.BotSpell;
            }
        if (Group* const group = sGroupMgr->GetGroupByGUID(partyGuid))
            readParty(party, group, plan.Engaged);
        snapshot.Parties.push_back(std::move(party));
    }

    lane.Sweep(snapshot, config);
    lane.Commit(BotLustPlan::PlanLust(snapshot, lane));
}

void BotRotationMgr::RunLustOrders(Player* bot)
{
    uint32 const now = getMSTime();
    struct Mine { uint64 Id; BotOrder::OrderState State; uint32 Spell; ObjectGuid Boss; uint32 PullMs; uint32 FireAtMs; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        for (BotOrder::Order const& order : controller->LustLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotOrder::Reason::Own && BotOrder::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Spell, order.Target, order.Lust.PullMs, order.Lust.FireAtMs });
    }
    if (mine.empty())
        return;

    std::vector<std::pair<uint64, BotOrder::Reason>> answers;
    Mine const* due = nullptr;
    for (Mine const& order : mine)
    {
        using Reason = BotOrder::Reason;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE);
        Creature* const boss = ObjectAccessor::GetCreature(*bot, order.Boss);
        Reason refusal = Reason::None;
        if (!bot->IsAlive())
            refusal = Reason::Dead;
        else if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            refusal = Reason::Stunned;
        else if (bot->HasAuraType(SPELL_AURA_MOD_SILENCE) || bot->HasAuraType(SPELL_AURA_MOD_PACIFY_SILENCE))
            refusal = Reason::Silenced;
        else if (!info || !bot->HasSpell(order.Spell))
            refusal = Reason::NotKnown;
        else if (int64(RemainingMs(bot, info)) > std::max<int64>(0, BotOrder::Diff(order.FireAtMs, now)))
            refusal = Reason::Cooldown;
        else if (IsSated(bot))
            refusal = Reason::Sated;
        else if (!boss || !boss->IsAlive() || !bot->IsWithinDistInMap(boss, BOT_LUST_REACH_YD))
            refusal = Reason::Range;
        if (order.State == BotOrder::OrderState::Issued || refusal != Reason::None)
            answers.emplace_back(order.Id, refusal);
        if (refusal == Reason::None && !BotOrder::After(order.FireAtMs, now))
            due = &order;
    }
    if (!answers.empty())
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        BotOrder::Board& orders = controller->OrderBoard();
        for (auto const& [id, refusal] : answers)
            orders.Ack(id, refusal, now);
        BotOrder::EmitChanges(orders, bot->GetMap());
    }
    // The moment has come: the lust is cast between the bot's own casts (a cast in progress and the global cooldown end
    // first, a tick later at most).
    if (!due || !CanAct(bot) || bot->IsNonMeleeSpellCast(false))
        return;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(due->Spell, DIFFICULTY_NONE);
    if (!info || bot->GetSpellHistory()->HasGlobalCooldown(info))
        return;
    SpellCastResult result;
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        result = bot->CastSpell(bot, due->Spell);
    }
    if (result == SPELL_CAST_OK)
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        uint64 const id = controller->LustLane().Fire(bot->GetGUID(), due->Spell, now);
        BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
        BotEvent("Combat", "rotation", "lust_order").Bot(bot).UInt("spell", due->Spell).UInt("order_id", id)
            .Int("from_pull_ms", BotOrder::Diff(now, due->PullMs)).Int("late_ms", BotOrder::Diff(now, due->FireAtMs)).Emit();
    }
    else if (SkipLogOnce(bot, 0xF0000060u | (due->Spell & 0xFFFF)))
        BotEvent("Combat", "rotation", "lust_order").Bot(bot).Str("what", "refused").UInt("spell", due->Spell)
            .UInt("order_id", due->Id).UInt("result", uint32(result)).Emit();
}

bool BotRotationMgr::LustOrderHolds(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    auto const found = controller->PullPlanBoard().Parties.find(group->GetGUID());
    if (found == controller->PullPlanBoard().Parties.end() || !found->second.Has)
        return false;
    BotPullPlanBoard::Party const& party = found->second;
    if (controller->LustLane().OpenOrderOf(group->GetGUID(), party.PullMs) && party.Engaged)
        return true;
    if (party.LustSpent)
        return false;
    uint32 const nowRel = party.Engaged ? getMSTime() - party.PullMs : 0;
    for (BotPullPlan::Entry const& entry : party.Plan.Entries)
        if (entry.Kind == BotPullPlan::EntryKind::Lust && entry.ActualMs < 0
            && nowRel <= std::max(entry.EndMs, entry.AtMs))
            return true;
    return false;
}
