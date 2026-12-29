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

#include "BotBurstOrders.h"
#include "BotGroupMembers.h"
#include "BotCooldownBoard.h"
#include "BotPerf.h"
#include "BotPullPlanBoard.h"
#include "BotResourceBoard.h"
#include "BotRotationMgr.h"
#include "BotAfterTankOrders.h"
#include "BotConfig.h"
#include "BotConsumables.h"
#include "BotRoutePhase.h"
#include "BotAI.h"
#include "BotEventLog.h"
#include "BotExternalPlanner.h"
#include "BotGatherCapacity.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotHealProjectMath.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotLustOrders.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPullApproachOrders.h"
#include "BotTakenDamage.h"
#include "BotTankRelief.h"
#include "BotPullPlan.h"
#include "BotQuestMgr.h"
#include "BotResourcePlanner.h"
#include "BotShelterPlan.h"
#include "BotTankOrders.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "Map.h"
#include "PathGenerator.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "ChallengeModeRun.h"
#include "Creature.h"
#include "CombatManager.h"
#include "BotDefensiveAura.h"
#include "BotDefensiveOrders.h"
#include "BotRotationMgrInternal.h"
#include <algorithm>
#include <set>

using namespace BotRotationDetail;

namespace
{
    /// The reach a lasting ground hazard is searched round a raiser.
    constexpr float BOT_BATTLE_RES_HAZARD_SEARCH_YD = 15.0f;
    /// A defensive that leaves its member less than this of its health only eases a hit: the hit may be a fifth harder than foreseen.
    constexpr float BOT_DEFENSIVE_SURE_PCT = 20.0f;
    /// A tank above this health leaves a declared hit of this much of its maximum health to the short mitigation its rotation casts for it.
    constexpr float BOT_DEFENSIVE_ANSWERED_HEALTH_PCT = 40.0f;
    /// A prison that lands within this is one to press a defensive ahead of.
    constexpr uint32 BOT_DEFENSIVE_PRISON_AHEAD_MS = 2000;
    constexpr float BOT_DEFENSIVE_ANSWERED_HIT_PCT = 90.0f;
    /// The value rule reads what lands on each member of a party; a raid's windows are the whole-fight plans'.
    constexpr uint32 BOT_WORTH_PARTY_MEMBERS = 5;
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

    /// Whether \a raiser stands in a lasting hazard: a harmful liquid, or a ground effect (an area trigger, a persistent area, a
    /// creature's harmful aura or reach) it is inside. The member it raises stands up where it stands (`Player::SetResurrectRequestData`),
    /// so what lies round the corpse does not matter. A cast in progress, a front arc, a moving wave and an announced impact pass; the
    /// member raised there would not die again at once from them.
    /// \a spell receives the hazard's spell (the liquid's spell for a liquid), \a entry the creature of a reach.
    bool RaiserInHazard(Player* raiser, uint32& spell, uint32& entry)
    {
        spell = 0;
        entry = 0;
        BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(raiser, raiser->GetPositionX(), raiser->GetPositionY(), raiser->GetPositionZ());
        if (liquid.Contact && liquid.Harmful)
        {
            spell = liquid.SpellId;
            return true;
        }
        for (BotHazard::Hazard const& hazard : BotHazard::Collect(raiser, BOT_BATTLE_RES_HAZARD_SEARCH_YD))
        {
            if (hazard.Frontal || hazard.Moving || hazard.LandsAtMs || hazard.TriggerSpellId || !hazard.Inside)
                continue;
            if (BotHazard::GetHazardDistance(raiser, hazard) <= hazard.Radius)
            {
                spell = hazard.AuraTriggerSpellId ? hazard.AuraTriggerSpellId : hazard.SpellId;
                entry = hazard.ReachEntry;
                return true;
            }
        }
        return false;
    }

    /// One area cast of the pull plan due within the timeline's horizon, with its learned damage on one member before that
    /// member's passing reductions.
    struct PlannedAreaHit
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 LandMs = 0;              // game time
        float Damage = 0.0f;
        BotTakenDamage::HitKind Kind;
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
        // The boss's factor serves its minions' casts too: the keystone scales their damage alike.
        Creature const* const boss = map->GetCreature(pull.Boss);
        double const damageFactor = boss ? ChallengeModeRun::GetDamageFactor(boss) : 1.0;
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
            if (!sBotHealPredict->LearnedCast(casterEntry, entry.Spell, uint8(difficulty), damageFactor, damage, hits, durationMs, casts))
                if (!sBotHealPredict->Learned(casterEntry, entry.Spell, uint8(difficulty), damageFactor, damage, hitCount))
                    continue;
            if (damage <= 0.0f)
                continue;
            out.push_back({ pull.Boss, entry.Spell, gameNow + uint32(inMs), damage, LearnedCastKind(casterEntry, entry.Spell, difficulty) });
        }
        return out;
    }

    uint32 RemainingMs(Player const* player, SpellInfo const* info) { return BotRotationDetail::ReadyInMs(player, info); }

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

    using BotGroupMembers::MembersOn;
}

void BotRotationMgr::PlanResourceOrders(BotInstanceController& controller, Map* map)
{
    BotRoutePhase::Plan(controller, map);
    BotAfterTankOrders::Plan(controller, map);
    PlanLooseStops(controller, map);
    PlanTankRelief(controller, map);
    PlanBattleResOrders(controller, map);
    PlanDefensiveOrders(controller, map);
    BotBurstOrders::Plan(controller, map);
    PlanBlowOrders(controller, map);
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
    // A keystone run's charges are the whole dungeon's: a member that dies in a trash fight is raised in it, as
    // retail groups do; the plan's order is tank, healer, damage dealer.
    bool const keystone = script && script->IsKeystoneCombatResurrection();
    snapshot.Encounter = encounter;
    snapshot.Charges = script ? script->GetCombatResurrectionCharges() : 0;

    std::map<ObjectGuid, std::pair<uint32, uint32>> raiserHazards;     // by party: the spell and the creature entry a raiser stands in
    std::map<ObjectGuid, BotBattleResRules::Death> deaths;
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
                entry.Needed = window;
                BotBattleResRules::Death death;
                death.Who = entry.Role == BotOrder::MemberRole::Tank ? BotBattleResRules::Role::Tank
                    : entry.Role == BotOrder::MemberRole::Healer ? BotBattleResRules::Role::Healer : BotBattleResRules::Role::Damage;
                death.Encounter = encounter;
                death.NextChargeMs = script ? script->GetCombatResurrectionNextCharge() : 0;
                death.DeadMs = uint32(std::max<int64>(0, BotOrder::Diff(now, entry.DiedMs)));
                death.Members = uint32(members.size());
                for (Player const* const other : members)
                {
                    BotOrder::MemberRole const role = RoleOf(other);
                    if (!other->IsAlive())
                    {
                        death.KeyMemberDead = death.KeyMemberDead || (other != member && role != BotOrder::MemberRole::Damage);
                        continue;
                    }
                    ++death.Living;
                    death.TankLives = death.TankLives || role == BotOrder::MemberRole::Tank;
                    death.KeyMemberLow = death.KeyMemberLow || (role != BotOrder::MemberRole::Damage && other->GetHealthPct() < BotBattleResRules::KEY_LOW_PCT);
                }
                if (auto const back = lane.Own().RunBackSec.find(entry.Guid); back != lane.Own().RunBackSec.end())
                    death.RunBackSec = back->second;
                death.FightLeftSec = BotAfterTankOrders::FightLeftSec(controller, groupGuid);
                deaths[entry.Guid] = death;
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
                agent.KeepsForm = KeepsFormFromRaising(member);
                // With the caster's modifiers: Bear Form makes Rebirth instant.
                int32 castMs = int32(info->CalcCastTime());
                member->ModSpellCastTime(info, castMs);
                agent.CastMs = uint32(std::max<int32>(0, castMs));
                Spell const* const casting = member->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                agent.Casting = casting && casting->m_spellInfo && casting->m_spellInfo->Id == spells.BattleRes;
                uint32 hazardSpell = 0;
                uint32 hazardEntry = 0;
                agent.InHazard = window && RaiserInHazard(member, hazardSpell, hazardEntry);
                if (agent.InHazard)
                    raiserHazards[groupGuid] = { hazardSpell, hazardEntry };
                float const range = ResurrectRange(member, true);
                for (Player* const corpse : dead)
                    if (member->IsWithinDistInMap(corpse, range) && member->IsWithinLOSInMap(corpse) && !InterferenceRefuses(member, corpse))
                        agent.InReach.push_back(corpse->GetGUID());
                snapshot.Agents.push_back(std::move(agent));
            }
        }
    }

    uint32 const inFlight = lane.InFlight(snapshot);
    for (BotBattleResPlan::Dead& dead : snapshot.Dead)
    {
        BotBattleResRules::Death& death = deaths[dead.Guid];
        // A charge without a raiser whose spell is ready raises nobody: the last ready spell is kept as the last charge is.
        uint32 const raisers = uint32(std::ranges::count_if(snapshot.Agents,
            [&](BotBattleResPlan::Agent const& agent) { return agent.Party == dead.Party && !agent.ReadyInMs; }));
        death.Charges = std::min(snapshot.Charges > inFlight ? snapshot.Charges - inFlight : 0, raisers);
        dead.Call = BotBattleResRules::CallOf(death);
        lane.Own().Calls[dead.Guid] = dead.Call;
    }
    lane.Sweep(snapshot, config);
    std::vector<BotBattleResPlan::Held> held;
    std::vector<BotBattleResPlan::Order> orders = BotBattleResPlan::PlanBattleRes(snapshot, lane, config, held);
    lane.Commit(snapshot, std::move(orders));
    PlanRaiseWalks(controller, map, snapshot, held, deaths);

    // One row per member and reason a need was held for, while the member stays dead.
    for (BotBattleResPlan::Held const& hold : held)
    {
        std::pair<ObjectGuid, uint32> const key{ hold.Target, uint32(hold.Why) | uint32(hold.Call) << 8 };
        std::vector<std::pair<ObjectGuid, uint32>>& logged = lane.Own().HeldLogged;
        if (std::find(logged.begin(), logged.end(), key) != logged.end())
            continue;
        logged.push_back(key);
        BotEvent event("Group", "controller", "battle_res_hold");
        if (Player const* const player = ObjectAccessor::GetPlayer(map, hold.Target))
            event.Bot(player);
        event.By("framework").Str("target", hold.Name).UInt("party", hold.Party.GetCounter())
            .Str("target_role", BotOrder::MemberRoleName(hold.Role)).Str("reason", hold.Why == BotOrder::Reason::None ? BotBattleResRules::CallName(hold.Call) : BotOrder::ReasonName(hold.Why))
            .UInt("next_charge_ms", deaths[hold.Target].NextChargeMs).Real("run_back_s", deaths[hold.Target].RunBackSec)
            .Real("fight_left_s", deaths[hold.Target].FightLeftSec).UInt("living", deaths[hold.Target].Living).Bool("tank_lives", deaths[hold.Target].TankLives)
            .UInt("charges", snapshot.Charges).UInt("in_flight", lane.InFlight(snapshot))
            .Int("dead_for_ms", BotOrder::Diff(now, hold.DiedMs)).UInt("dead", uint32(snapshot.Dead.size()))
            .UInt("hazard_spell", raiserHazards[hold.Party].first).UInt("hazard_entry", raiserHazards[hold.Party].second).Emit();
    }
}

namespace
{
    /// Moves the mark of \a raiser's walk (\a own) to the nearest place round it that no hazard covers, with a walk there that enters none,
    /// from which its spell still reaches \a corpse: the hazard escape turns a raiser back from any other. The mark stays without such a place.
    void MarkOutOfHazards(Player* raiser, Player const* corpse, float reachYd, BotBattleResPlan::Approach& own)
    {
        std::vector<BotHazard::EscapeShape> shapes;
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(raiser, BotHazard::SEARCH_RANGE))
            if (hazard.Source)
                shapes.push_back(BotHazard::ShapeOf(raiser, hazard));
        auto const open = [&](float x, float y, float z, float& yd)
        {
            if (!BotShelterPlan::Clear(shapes, { x, y }, BotShelterPlan::SPOT_CLEARANCE_YD))
                return false;
            PathGenerator path(raiser);
            if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT)))
                return false;
            std::vector<BotShelterPlan::Point> points;
            yd = 0.0f;
            Movement::PointsArray const& walked = path.GetPath();
            for (std::size_t i = 0; i < walked.size(); ++i)
            {
                points.emplace_back(walked[i].x, walked[i].y);
                yd += i ? (walked[i] - walked[i - 1]).length() : 0.0f;
            }
            return BotShelterPlan::WalkClear(shapes, points);
        };
        float yd = 0.0f;
        if (shapes.empty() || open(own.X, own.Y, own.Z, yd))
            return;
        constexpr uint32 DIRECTIONS = 12;
        for (float const ringYd : { 4.0f, 8.0f, 12.0f })
        {
            float bestYd = BotBattleResRules::WALK_MAX_YD;
            Position best;
            for (uint32 i = 0; i < DIRECTIONS; ++i)
            {
                float const angle = float(i) * 2.0f * float(M_PI) / float(DIRECTIONS);
                float const x = own.X + ringYd * std::cos(angle);
                float const y = own.Y + ringYd * std::sin(angle);
                float const z = raiser->GetMap()->GetHeight(raiser->GetPhaseShift(), x, y, own.Z + 5.0f, true, 20.0f);
                if (z <= INVALID_HEIGHT || corpse->GetExactDist(x, y, z) > reachYd || !corpse->IsWithinLOS(x, y, z + raiser->GetCollisionHeight())
                    || !open(x, y, z, yd) || yd >= bestYd)
                    continue;
                bestYd = yd;
                best.Relocate(x, y, z);
            }
            if (bestYd >= BotBattleResRules::WALK_MAX_YD)
                continue;
            own.X = best.GetPositionX();
            own.Y = best.GetPositionY();
            own.Z = best.GetPositionZ();
            own.Yd = bestYd;
            return;
        }
    }
}

void BotRotationMgr::PlanRaiseWalks(BotInstanceController& controller, Map* map, BotBattleResPlan::Snapshot const& snapshot,
    std::vector<BotBattleResPlan::Held> const& held, std::map<ObjectGuid, BotBattleResRules::Death> const& deaths)
{
    using BotBattleResPlan::Approach;
    constexpr uint32 LOOK_MS = 1000;
    constexpr float REACH_SLACK_YD = 2.0f;
    std::map<ObjectGuid, Approach>& approaches = controller.BattleResLane().Own().Approaches;
    uint32 const now = snapshot.NowMs;
    std::erase_if(approaches, [&](auto const& entry)
    {
        return std::none_of(held.begin(), held.end(), [&](BotBattleResPlan::Held const& hold)
            {
                // A raiser stunned or asked for something else on its way goes on with the same walk.
                return (hold.Why == BotOrder::Reason::Range || hold.Why == BotOrder::Reason::Stunned || hold.Why == BotOrder::Reason::Busy)
                    && hold.Target == entry.second.Target && hold.DiedMs == entry.second.DiedMs;
            });
    });
    for (BotBattleResPlan::Held const& hold : held)
    {
        if (hold.Why != BotOrder::Reason::Range)
            continue;
        Player* const corpse = ObjectAccessor::GetPlayer(map, hold.Target);
        Group* const group = sGroupMgr->GetGroupByGUID(hold.Party);
        auto const death = deaths.find(hold.Target);
        if (!corpse || !group || death == deaths.end())
            continue;
        Player const* tank = nullptr;
        float lowestPct = 100.0f;
        for (Player const* const member : MembersOn(group, map))
            if (member->IsAlive())
            {
                lowestPct = std::min(lowestPct, member->GetHealthPct());
                if (RoleOf(member) == BotOrder::MemberRole::Tank)
                    tank = member;
            }
        // The one that walks already goes on; else the raiser asked first of those that can.
        std::vector<BotBattleResPlan::Agent const*> agents;
        for (BotBattleResPlan::Agent const& agent : snapshot.Agents)
            if (agent.Party == hold.Party && agent.CanAct && agent.Spell && !agent.ReadyInMs
                && !BotOrder::BusyForOtherKind(controller.OrderBoard(), agent.Bot, BotOrder::OrderKind::BattleRes))
                agents.push_back(&agent);
        auto const walks = [&](BotBattleResPlan::Agent const* agent)
        {
            auto const own = approaches.find(agent->Bot);
            return own != approaches.end() && own->second.Walks && own->second.Target == hold.Target;
        };
        auto const ruleRole = [](BotOrder::MemberRole role)
        {
            return role == BotOrder::MemberRole::Tank ? BotBattleResRules::Role::Tank : role == BotOrder::MemberRole::Healer
                ? BotBattleResRules::Role::Healer : BotBattleResRules::Role::Damage;
        };
        std::stable_sort(agents.begin(), agents.end(), [&](BotBattleResPlan::Agent const* a, BotBattleResPlan::Agent const* b)
        {
            if (walks(a) != walks(b))
                return walks(a);
            return BotBattleResRules::RaiserRank(ruleRole(a->Role), a->CastMs) < BotBattleResRules::RaiserRank(ruleRole(b->Role), b->CastMs);
        });
        for (BotBattleResPlan::Agent const* const agent : agents)
        {
            Player* const raiser = ObjectAccessor::GetPlayer(map, agent->Bot);
            if (!raiser)
                continue;
            Approach& own = approaches[agent->Bot];
            if (own.Target != hold.Target)
            {
                if (own.Walks)
                    continue;
                own = Approach();
                own.Target = hold.Target;
                own.DiedMs = hold.DiedMs;
            }
            bool const underWay = own.Walks;
            if (!underWay && own.GivenUpMs && BotOrder::Diff(now, own.GivenUpMs) < int64(BotBattleResRules::WALK_AGAIN_MS))
                continue;
            if (!own.LookedMs || BotOrder::Diff(now, own.LookedMs) >= int64(LOOK_MS))
            {
                own.LookedMs = now;
                own.Yd = BotBattleResRules::WALK_MAX_YD + 1.0f;
                float const reachYd = ResurrectRange(raiser, true) - REACH_SLACK_YD;
                PathGenerator path(raiser);
                if (raiser->GetExactDist2d(corpse) <= reachYd + BotBattleResRules::WALK_MAX_YD
                    && path.CalculatePath(corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ(), false)
                    && !(path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT)))
                {
                    constexpr float STEP_YD = 3.0f;
                    float walked = 0.0f;
                    bool found = false;
                    Movement::PointsArray const& points = path.GetPath();
                    for (std::size_t i = 1; i < points.size() && !found && walked <= BotBattleResRules::WALK_MAX_YD; ++i)
                    {
                        G3D::Vector3 const leg = points[i] - points[i - 1];
                        uint32 const steps = std::max<uint32>(1, uint32(leg.length() / STEP_YD));
                        for (uint32 k = 1; k <= steps && !found; ++k)
                        {
                            G3D::Vector3 const at = points[i - 1] + leg * (float(k) / float(steps));
                            if (corpse->GetExactDist(at.x, at.y, at.z) > reachYd || !corpse->IsWithinLOS(at.x, at.y, at.z + raiser->GetCollisionHeight()))
                                continue;
                            found = true;
                            own.X = at.x;
                            own.Y = at.y;
                            own.Z = at.z;
                            own.Yd = walked + leg.length() * float(k) / float(steps);
                        }
                        walked += leg.length();
                    }
                    if (found)
                        MarkOutOfHazards(raiser, corpse, reachYd, own);
                }
            }
            BotBattleResRules::Walk walk;
            walk.Raiser = ruleRole(agent->Role);
            walk.Attacked = std::any_of(raiser->getAttackers().begin(), raiser->getAttackers().end(), [](Unit const* unit) { return unit->IsAlive(); });
            walk.UnderWay = underWay;
            walk.Yd = own.Yd;
            walk.TankYd = tank ? tank->GetExactDist2d(own.X, own.Y) : 0.0f;
            walk.LowestPct = lowestPct;
            walk.FightLeftSec = death->second.FightLeftSec;
            bool const spent = underWay && BotOrder::Diff(now, own.SinceMs) >= int64(BotBattleResRules::WALK_MAX_MS);
            bool const goes = !spent && BotBattleResRules::WalksToCorpse(walk);
            if (goes != underWay)
            {
                BotEvent("Group", "controller", "battle_res_walk").Bot(raiser).By("framework").Str("result", goes ? "begin" : spent ? "given_up" : "turned_back")
                    .Str("target", hold.Name).Real("yd", walk.Yd).Real("tank_yd", walk.TankYd).Real("lowest_pct", walk.LowestPct)
                    .Real("fight_left_s", walk.FightLeftSec).Bool("attacked", walk.Attacked).Real("x", own.X).Real("y", own.Y).Real("z", own.Z).Emit();
                (goes ? own.SinceMs : own.GivenUpMs) = now;
            }
            own.Walks = goes;
            if (goes)
                break;
        }
    }
}

std::vector<BotDefensivePlan::Defensive> BotRotationDetail::OwnDefensivesOf(Player const* member, std::vector<uint32> const& spells, uint32 nowMs)
{
    std::vector<BotDefensivePlan::Defensive> out;
    for (uint32 spell : spells)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !member->HasSpell(spell))
            continue;
        // The button of a spell another of the list replaces casts that one.
        if (SpellInfo const* const cast = CastOf(member, info); cast != info && std::find(spells.begin(), spells.end(), cast->Id) != spells.end())
            continue;
        // Earth Elemental is called at a boss only.
        if (InstanceScript const* const instance = spell == EARTH_ELEMENTAL && member->GetInstanceId() ? const_cast<Player*>(member)->GetInstanceScript() : nullptr;
            instance && !instance->IsEncounterInProgress())
            continue;
        BotDefensivePlan::Defensive defensive;
        defensive.Spell = spell;
        defensive.ReadyInMs = RemainingMs(member, info);
        // An aura that forbids it (Forbearance) keeps it from the member as its cooldown does.
        defensive.ReadyInMs = std::max(defensive.ReadyInMs, BarredMs(member, info));
        // The spell a talent put in its place protects with its own aura.
        uint32 const castSpell = CastOf(member, info)->Id;
        SpellInfo const* const auraInfo = sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(castSpell), DIFFICULTY_NONE);
        defensive.DurationMs = StandsMs(auraInfo ? auraInfo : info, member);
        defensive.RecoveryMs = SpellRecoveryMs(info, member);
        defensive.AgainInMs = defensive.RecoveryMs;
        if (uint32 const category = info->ChargeCategoryId)
            if (SpellHistory const* const history = member->GetSpellHistory(); history->GetMaxCharges(category) > 1)
            {
                defensive.Charges = uint32(history->GetMaxCharges(category));
                if (history->GetCharges(category) > 0)
                    defensive.AgainInMs = history->GetCharges(category) > 1 ? 0 : uint32(std::max<int32>(0, history->GetChargeRecoveryRemaining(category)));
            }
        // A guard plan that names Earth Elemental calls it at its own moments: no other order counts on it.
        if (spell == EARTH_ELEMENTAL && BotBurstOrders::GuardNames(member, spell).value_or(false))
            defensive.ReadyInMs = std::max(defensive.ReadyInMs, defensive.RecoveryMs);
        defensive.Share = DefensiveShare(castSpell);
        if (BotDefensiveAura::HealthAura const health = BotDefensiveAura::HealthOf(spell); health.Aura && member->HasSpell(health.Talent))
            if (SpellInfo const* const more = sSpellMgr->GetSpellInfo(health.Aura, DIFFICULTY_NONE))
                for (SpellEffectInfo const& effect : more->GetEffects())
                    if (effect.IsAura(SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT) && effect.CalcValue() > 0)
                    {
                        // A hit takes the smaller share of the larger maximum.
                        defensive.Share = float(effect.CalcValue()) / float(100 + effect.CalcValue());
                        defensive.MoreHealth = true;
                    }
        defensive.SpellHits = AnswersSpellHits(auraInfo ? auraInfo : info);
        for (uint32 const standing : { spell, castSpell })
            if (Aura const* const aura = member->GetAura(BotDefensiveAura::Of(standing), member->GetGUID()))
                defensive.StandsUntilMs = nowMs + uint32(aura->GetDuration() > 0 ? aura->GetDuration() : 10000);
        out.push_back(defensive);
    }
    return out;
}

std::string BotRotationMgr::DefensivesReadyJson(Player* member) const
{
    BotRotationDsl::Program const* const program = member ? RotationProgramOf(member) : nullptr;
    if (!program)
        return "null";
    std::vector<uint32> spells = SelfDeadlySpellsOf(*program);
    for (uint32 const spell : TankHitSpellsOf(*program))
        spells.push_back(spell);
    uint32 const now = GameTime::GetGameTimeMS();
    std::string own, externals;
    for (BotDefensivePlan::Defensive const& defensive : OwnDefensivesOf(member, spells, now))
        own += Trinity::StringFormat("{}[{},{},{}]", own.empty() ? "" : ",", defensive.Spell, defensive.ReadyInMs,
            defensive.StandsUntilMs ? std::max<int64>(0, BotOrder::Diff(defensive.StandsUntilMs, now)) : 0);
    if (Group const* const group = member->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const caster = reference.GetSource();
            if (!caster || !caster->IsAlive() || !caster->IsInWorld() || caster->GetMap() != member->GetMap())
                continue;
            std::vector<std::tuple<uint32, uint32, uint32>> ready;
            ExternalsOf(caster, ready);
            for (auto const& [spell, recoveryMs, readyInMs] : ready)
                externals += Trinity::StringFormat("{}[{},{},{}]", externals.empty() ? "" : ",", caster->GetGUID().GetCounter(), spell, readyInMs);
        }
    return Trinity::StringFormat("{{\"own\":[{}],\"externals\":[{}]}}", own, externals);
}

void BotRotationMgr::PlanDefensiveOrders(BotInstanceController& controller, Map* map)
{
    BotPerf::Scope const perf(BotPerf::Id::ControllerPlanDefensive);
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
            if (std::none_of(members.begin(), members.end(), [](Player const* member) { return member->IsAlive() && (member->IsInCombat() || BleedsOut(member)); }))
                continue;
            snapshot.Parties.push_back(groupGuid);

            BotCooldownBoard::FightState const& fight = controller.CooldownBoard().OfParty(groupGuid).Fight;
            std::vector<BotCooldownBoard::UpcomingSpan> const& spans = fight.UpcomingSpans;
            std::vector<BotCooldownBoard::ThrowWindow> const& throws = fight.ThrowWindows;
            std::vector<BotCooldownBoard::ThrowWindow> const windows = fight.FightWindows();
            std::vector<BotCooldownBoard::UpcomingSpan> const& turns = fight.RaidTurns;
            float const healPerSec = fight.HealPerMemberSec;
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
                    member.Defensives = OwnDefensivesOf(player, spells, now);
                    // One kept for the guard plan's next use answers no other hit, unless the member dies without it.
                    // What the value rule keeps for a better stretch still answers a hit that is projected to kill, what it keeps for the plan does not.
                    std::erase_if(member.Defensives, [&](BotDefensivePlan::Defensive const& own)
                    {
                        return !own.StandsUntilMs && (BotDefensiveOrders::Decides(player, own.Spell) ? BotDefensiveOrders::KeptForPlan(player, own.Spell) : GuardSpellHeld(player, own.Spell, player));
                    });
                    uint32 coverSpell = 0;
                    member.CoveredUntilMs = ExternalAuraEndMs(player, now, &coverSpell);
                    uint32 const coverEndMs = member.CoveredUntilMs;
                    if (controller.ExternalLane().OpenOrderOn(member.Guid, now, externalConfig.OutcomeMs))
                        member.CoveredUntilMs = std::max(member.CoveredUntilMs, now + BOT_DEFENSIVE_EXTERNAL_ORDER_COVER_MS);

                    // The raid damage windows and the bursts of throws at random members its whole-fight plan gives a defensive.
                    if (!sBotLfgMgr->IsPartyTank(player))
                        member.Fight = FightPlanOf(player, windows, turns, member.Defensives, now);
                    for (BotDefensivePlan::FightUse const& use : member.Fight)
                        for (BotCooldownBoard::ThrowWindow const& window : throws)
                            if (window.Burst.StartMs == use.StartMs && BotOrder::Diff(use.StartMs, now) <= int64(sBotTimeline->HorizonMs()))
                                member.Hits.push_back({ window.Caster, window.Spell, use.StartMs, 0.0f, use.Spell });

                    // The impact it takes in a dead tank's place, with the defensive it was chosen for.
                    if (std::optional<BotOrder::Order> const soak = BotTankOrders::OpenOf(controller, member.Guid, BotOrder::TankRole::Soak); soak && soak->Tank.Wall)
                        if (int64 const inMs = BotOrder::Diff(soak->Tank.LandMs, getMSTime()); inMs > 0)
                            member.Hits.push_back({ soak->Target, soak->Spell, now + uint32(inMs), 0.0f, soak->Tank.Wall });

                    // A declared heavy hit on the tank that its rotation's short mitigation answers asks for no wall, unless the tank is low.
                    auto const answered = [&](uint32 spell, uint32 landMs)
                    {
                        if (member.HealthPct <= BOT_DEFENSIVE_ANSWERED_HEALTH_PCT
                            || std::none_of(fight.TankHits.begin(), fight.TankHits.end(), [&](BotDefensivePlan::TankHit const& hit)
                                { return hit.Member == member.Guid && hit.Spell == spell && hit.Damage * 100.0f >= BOT_DEFENSIVE_ANSWERED_HIT_PCT * float(player->GetMaxHealth()); }))
                            return false;
                        return BotDefensivePlan::AnsweredByShort(OwnDefensivesOf(player, TankHitSpellsOf(*program), now), landMs, now, config.LeadMs);
                    };

                    // The tank of a pack that the relief sees fall: its next own defensive is ordered at once, one a need.
                    if (sBotLfgMgr->IsPartyTank(player) && BotPullApproachOrders::ReliefDue(player))
                        if (BotTankOrders::ReliefState const& relief = controller.TankState().Relief[member.Guid]; getMSTimeDiff(relief.NeedMs, getMSTime()) < BotTankRelief::ANSWERS_MS)
                            member.Hits.push_back({ member.Guid, 0, now + BotTankRelief::ANSWERS_MS - getMSTimeDiff(relief.NeedMs, getMSTime()), 0.0f, 0 });

                    // A prison lands on it: in there it casts no defensive, so what the jailer strikes it with next is answered before.
                    if (int32 const prisonMs = BotPullApproachOrders::NextPrisonMs(player); prisonMs >= 0)
                        member.PrisonMs = now + std::max(prisonMs, 1);
                    if (std::optional<BotPullApproachOrders::PrisonStrike> const strike = sBotLfgMgr->IsPartyTank(player) ? BotPullApproachOrders::StrikeInPrison(player) : std::nullopt;
                        strike && strike->PrisonMs <= BOT_DEFENSIVE_PRISON_AHEAD_MS)
                        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(strike->Spell, map->GetDifficultyID()))
                        {
                            bool learned = false;
                            float const max = float(std::max<uint64>(1, player->GetMaxHealth()));
                            float const left = float(player->GetHealth()) - EstimateHitDamage(strike->Jailer, info, player, nullptr, learned, strike->StrikeMs);
                            if (left < max * float(sBotTimeline->DeadlyFloorPct()) / 100.0f)
                                member.Hits.push_back({ strike->Jailer->GetGUID(), strike->Spell, now + strike->StrikeMs, left * 100.0f / max });
                        }

                    // The predicted hit: the timeline ability that takes the member's projection below the floor once the
                    // claimed externals are walked in, at its first landing on the member. A cast the member still has the time to walk out of is none.
                    BotTimeline::ListPtr list;
                    BotTimeline::View const view = TimelineViewOf(player, nullptr, &list);
                    if (list && view.Present && view.DeadlyStaying && view.StayingByAbility && view.StayingDriver >= 0)
                    {
                        BotTimeline::Entry const& driver = list->Entries[uint32(view.StayingDriver)];
                        // What each defensive that is ready changes about it: one that takes nothing off the hit is no answer to it.
                        for (BotDefensivePlan::Defensive& own : member.Defensives)
                        {
                            BotTimeline::View after;
                            if (own.ReadyInMs || own.StandsUntilMs
                                || !ProtectionEffect(player, player, CastOf(player, sSpellMgr->GetSpellInfo(own.Spell, DIFFICULTY_NONE)), 0, after))
                                continue;
                            own.WeighedCaster = driver.Caster;
                            own.WeighedSpell = driver.SpellId;
                            own.Weighed = !after.DeadlyStaying && after.StayingLowestPct >= BOT_DEFENSIVE_SURE_PCT ? BotDefensivePlan::Effect::Answers
                                : after.StayingLowestPct > view.StayingLowestPct + 0.5f ? BotDefensivePlan::Effect::Eases : BotDefensivePlan::Effect::Nothing;
                        }
                        for (BotTimeline::Member const& projected : list->Members)
                        {
                            if (projected.Guid != member.Guid)
                                continue;
                            for (BotTimeline::PathEvent const& event : projected.Events)
                                if (event.Kind == 0 && event.Entry == view.StayingDriver)
                                {
                                    uint32 const landMs = list->BuiltMs + event.Ms;
                                    if (BotOrder::After(landMs, now) && !answered(driver.SpellId, landMs))
                                        member.Hits.push_back({ driver.Caster, driver.SpellId, landMs, view.StayingLowestPct, 0, coverEndMs && ViewUnderCover(player, coverSpell, coverEndMs).DeadlyStaying });
                                    break;
                                }
                            break;
                        }
                    }
                    // A hit already aimed at the member lands for certain: as it is to be answered it is weighed at its hardest roll.
                    for (BotDefensivePlan::DeclaredHit const& hit : sBotLfgMgr->IsPartyTank(player) ? std::vector<BotDefensivePlan::DeclaredHit>() : DeclaredRandomHits(player))
                    {
                        if (!hit.Own || hit.InMs > config.LeadMs + 500)
                            continue;
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(hit.Spell, map->GetDifficultyID());
                        float const leftPct = member.HealthPct - hit.Pct + StandingAbsorb(player, info ? info->GetSchoolMask() : uint32(SPELL_SCHOOL_MASK_ALL)) * 100.0f
                            / float(std::max<uint64>(1, player->GetMaxHealth()));
                        if (leftPct > 0.0f)
                            continue;
                        auto const known = std::find_if(member.Hits.begin(), member.Hits.end(), [&](BotDefensivePlan::Hit const& other)
                            { return other.Caster == hit.Caster && other.Spell == hit.Spell && std::abs(BotOrder::Diff(other.LandMs, now + hit.InMs)) <= int64(config.SameHitMs); });
                        if (known == member.Hits.end())
                            member.Hits.push_back({ hit.Caster, hit.Spell, now + hit.InMs, leftPct });
                        else
                            known->ProjectedPct = std::min(known->ProjectedPct, leftPct);
                    }
                    // The pull plan's area casts: one whose learned damage takes the member below the timeline's floor.
                    float const maxHealth = float(std::max<uint64>(1, player->GetMaxHealth()));
                    float const floor = maxHealth * float(sBotTimeline->DeadlyFloorPct()) / 100.0f;
                    for (PlannedAreaHit const& hit : planned)
                    {
                        Creature const* const boss = map->GetCreature(hit.Caster);
                        float const damage = boss ? hit.Damage * BotTakenDamage::CurveOf(player, boss, hit.Kind, hit.LandMs - now, hit.LandMs - now).At(hit.LandMs - now) : hit.Damage;
                        if (float(player->GetHealth()) - damage < floor)
                            member.Hits.push_back({ hit.Caster, hit.Spell, hit.LandMs, (float(player->GetHealth()) - damage) * 100.0f / maxHealth });
                    }
                    // The party's raid damage windows: one whose whole damage (its hit and what follows it) takes the member below
                    // the floor, at its first hit.
                    bool const party = group->GetMembersCount() <= BOT_WORTH_PARTY_MEMBERS;
                    BotRotationMgr::AuraLoss const auras = party && !spans.empty() ? sBotRotationMgr->AuraLossOf(player) : BotRotationMgr::AuraLoss();
                    for (BotCooldownBoard::UpcomingSpan const& span : spans)
                    {
                        int64 const inMs = BotOrder::Diff(span.LandMs, now);
                        if (inMs <= 0 || inMs > int64(sBotTimeline->HorizonMs()))
                            continue;
                        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(span.HitSpell, map->GetDifficultyID());
                        float const damage = SpanDamageOn(player, span, now);
                        float after = BotHealProjectMath::AfterWindow(float(player->GetHealth()), maxHealth, healPerSec, uint32(inMs),
                            StandingAbsorb(player, hit ? hit->GetSchoolMask() : uint32(SPELL_SCHOOL_MASK_ALL)), damage, span.HitsMs);
                        // The healer of a party heals through the ticks that follow a strike, and what already ticks on the member goes on beside them.
                        if (party && span.HitsMs > BotHealProjectMath::HITS_TOGETHER_MS)
                            after += BotHealProjectMath::HealOverWindow(maxHealth, span.HitsMs, damage) - std::max(0.0f, player->GetHealthPct() - auras.LowestPct) * maxHealth / 100.0f;
                        if (after >= floor)
                            continue;
                        auto const use = std::find_if(member.Fight.begin(), member.Fight.end(), [&](BotDefensivePlan::FightUse const& use) { return use.StartMs == span.LandMs; });
                        // The plan keeps the defensives for a window that comes on a hurt member.
                        if (use == member.Fight.end() && SparedBy(player, span, now))
                            continue;
                        member.Hits.push_back({ span.Caster, span.Spell, span.LandMs, after * 100.0f / maxHealth, use != member.Fight.end() ? use->Spell : 0, false,
                            use != member.Fight.end() ? use->LeadMs : 0 });
                    }
                }
                if (group->GetMembersCount() <= BOT_WORTH_PARTY_MEMBERS)
                    BotDefensiveOrders::PlanMember(controller, player, member, BotAfterTankOrders::FightLeftSec(controller, groupGuid), now);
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
        Player* const player = ObjectAccessor::GetPlayer(map, need.Member);
        if (player)
            event.Bot(player);
        event.By("framework").Str("member", need.Name).UInt("party", need.Party.GetCounter())
            .UInt("caster_guid", need.Caster.GetCounter()).UInt("driver_spell", need.Spell)
            .Real("projected_pct", need.ProjectedPct).Real("lowest_pct", need.LowestPct).Bool("died", need.Died)
            .Bool("covered", need.CoveredUntilMs && !BotOrder::After(need.LandMs, need.CoveredUntilMs))
            .Bool("own_standing", need.OwnStanding).Bool("no_defensive", need.NoDefensive).Str("none_why", need.NoDefensive ? need.NoneWhy : "").UInt("orders", need.Orders)
            .UInt("order_id", need.Order).Str("order_state", order ? BotOrder::StateName(order->State) : "")
            .Str("order_reason", order ? BotOrder::ReasonName(order->Why) : "").UInt("spell", order ? order->Spell : 0)
            .Int("fired_lead_ms", order && order->Defense.FiredMs ? BotOrder::Diff(order->Defense.LandMs, order->Defense.FiredMs) : 0)
            .Int("predicted_for_ms", BotOrder::Diff(need.LandMs, need.FirstMs))
            .Int("last_seen_before_land_ms", BotOrder::Diff(need.LandMs, need.LastMs))
            .Int("ready_after_land_ms", BotOrder::Diff(now, need.LandMs)).Json("ready", sBotEventLog->Enabled() ? DefensivesReadyJson(player) : "null").Emit();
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
        else if (!bot->IsWithinDistInMap(target, ResurrectRange(bot, true)) || !bot->IsWithinLOSInMap(target) || InterferenceRefuses(bot, target))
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

void BotRotationMgr::RefuseBattleResOrder(Player* bot, bool lineOfSight)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    if (BotOrder::Order const* const order = controller->BattleResLane().AcceptedOrderOf(bot->GetGUID()))
    {
        controller->OrderBoard().Ack(order->Id, lineOfSight ? BotOrder::Reason::LineOfSight : BotOrder::Reason::Range, GameTime::GetGameTimeMS());
        BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
    }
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

namespace
{
    /// The living members this near a corpse stand in what strikes there.
    constexpr float STRIKE_WITNESS_YD = 25.0f;
    /// A living member this near the corpse knows the strikes and the ground that reach it.
    constexpr float STRIKE_SEEN_YD = 35.0f;

    /// What lies over the corpse of \a dead, and its spell in \a spell: the hazards the nearest living member knows, and the circles members carry.
    BotBattleResRules::Over OverCorpse(Player* dead, uint32& spell)
    {
        using BotBattleResRules::Over;
        Player* witness = nullptr;
        for (Player* const member : MembersOn(dead->GetGroup(), dead->GetMap()))
        {
            if (!member->IsAlive())
                continue;
            for (BotHazard::CarriedArea const& carried : BotHazard::CarriedAurasOf(member))
                if (member->GetExactDist2d(dead) <= carried.Radius + dead->GetCombatReach())
                {
                    spell = carried.Row->AreaSpellId;
                    return Over::Strike;
                }
            if (member->GetExactDist2d(dead) <= STRIKE_SEEN_YD && (!witness || member->GetExactDist2d(dead) < witness->GetExactDist2d(dead)))
                witness = member;
        }
        Over over = Over::Nothing;
        if (!witness)
            return over;
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(witness, STRIKE_SEEN_YD))
        {
            BotHazard::EscapeQuery query;
            query.Shapes.push_back(BotHazard::ShapeOf(dead, hazard));
            if (BotHazard::IsEscapeSpotSafe(query, dead->GetPositionX(), dead->GetPositionY()))
                continue;
            bool const strikes = query.Shapes.front().StrikesInSec >= 0.0f || hazard.LandsAtMs;
            if (over == Over::Nothing || strikes)
                spell = hazard.SpellId;
            over = strikes ? Over::Strike : Over::Ground;
            if (strikes)
                break;
        }
        return over;
    }
}

bool BotRotationMgr::HoldsResurrection(Player* dead) const
{
    Group* const group = dead->GetGroup();
    if (!group || !dead->GetMap() || !dead->GetMap()->IsDungeon())
        return false;
    bool tankLives = false;
    for (Player const* const member : MembersOn(group, dead->GetMap()))
        tankLives = tankLives || (member->IsAlive() && RoleOf(member) == BotOrder::MemberRole::Tank);
    uint32 loose = 0;
    if (!tankLives)
        for (Unit const* const unit : BotAI::PartyFightEnemies(dead))
            if (Creature const* const creature = unit->ToCreature(); creature && !creature->IsSessile()
                && creature->GetExactDist2d(dead) <= BotBattleResRules::CORPSE_CLEAR_YD)
                ++loose;
    BotBattleResRules::Role const role = RoleOf(dead) == BotOrder::MemberRole::Tank ? BotBattleResRules::Role::Tank : BotBattleResRules::Role::Damage;
    uint32 const now = GameTime::GetGameTimeMS();
    BotControllerRef const controller = BotControllerRef::OfObject(dead);
    if (!controller)
        return false;
    std::map<ObjectGuid, uint32>& since = controller->BattleResLane().Own().RequestedMs;
    uint32 const first = since.try_emplace(dead->GetGUID(), now).first->second;
    // What the living members near it lose a second: strikes on the whole party take the one that stands up as well. The tank's loss is its own swings.
    float lossPctPerSec = 0.0f;
    for (Player const* const member : MembersOn(group, dead->GetMap()))
        if (member->IsAlive() && RoleOf(member) != BotOrder::MemberRole::Tank && member->GetExactDist2d(dead) <= STRIKE_WITNESS_YD)
        {
            BotHealPredict::Window const window = sBotHealPredict->Read(member->GetGUID());
            if (window.Hits > 1)
                lossPctPerSec = std::max(lossPctPerSec, float(double(window.Damage) * 100.0 / member->GetMaxHealth() * 1000.0
                    / std::max<uint32>(window.CoveredMs, 1000)));
        }
    bool const outlives = BotBattleResRules::OutlivesStrikes(float(dead->GetResurrectRequestHealth()) * 100.0f / float(std::max<uint64>(1, dead->GetMaxHealth())), lossPctPerSec);
    uint32 overSpell = 0;
    BotBattleResRules::Over const over = OverCorpse(dead, overSpell);
    if (!BotBattleResRules::Accepts(role, loose, tankLives, uint32(std::max<int64>(0, BotOrder::Diff(now, first))), outlives, over))
        return true;
    since.erase(dead->GetGUID());
    if (first != now)
        BotEvent("Combat", "death", "resurrection_waited").Bot(dead).Int("ms", BotOrder::Diff(now, first)).UInt("loose", loose)
            .Bool("tank_lives", tankLives).UInt("over", uint32(over)).UInt("over_spell", overSpell).Emit();
    return false;
}

namespace
{
    /// Ends a defensive of \a bot that takes its strikes off it as well (Dispersion 47585) once it lives without it: a creature that burns the party lives,
    /// each second of it costs every member, and the strikes and blows of the next seconds leave the bot its spare health.
    void EndStrikelessForm(Player* bot)
    {
        constexpr float SPARE_PCT = 20.0f;
        // The first blow it was pressed for has landed by then.
        constexpr int32 LEAST_MS = 1500;
        Aura* form = nullptr;
        for (AuraEffect const* const effect : bot->GetAuraEffectsByType(SPELL_AURA_MOD_PACIFY_SILENCE))
            if (Aura* const aura = effect->GetBase(); effect->GetCasterGUID() == bot->GetGUID() && aura->GetMaxDuration() > 0 && effect->GetSpellInfo()->RecoveryTime
                && aura->GetMaxDuration() - aura->GetDuration() >= LEAST_MS)
                form = aura;
        if (!form)
            return;
        double burnPct = 0.0;
        bool burns = false;
        for (Creature const* const burner : BotAI::BurnersOf(bot, SIZE_OF_GRIDS))
            if (std::optional<BotAI::BurnStrike> const strike = BotAI::BurnStrikeOf(burner))
            {
                burns = true;
                burnPct += 100.0 * double(strike->OnOthers) / double(std::max<uint64>(bot->GetMaxHealth(), 1));
            }
        float const lossPct = float(burnPct) + BotDefensiveOrders::NearLossPct(bot);
        if (!burns || bot->GetHealthPct() - lossPct < SPARE_PCT)
            return;
        BotEvent("Combat", "rotation", "defensive_ended").Bot(bot).UInt("spell", form->GetId()).Int("left_ms", form->GetDuration()).Real("hp_pct", bot->GetHealthPct())
            .Real("loss_pct", lossPct).Emit();
        bot->RemoveOwnedAura(form, AURA_REMOVE_BY_CANCEL);
    }
}

void BotRotationMgr::RunDefensiveOrders(Player* bot)
{
    uint32 const now = GameTime::GetGameTimeMS();
    EndStrikelessForm(bot);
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
    // Its rotation starts nothing that would still hold it at the last moment the first of them can go out.
    Mine const* next = nullptr;
    for (Mine const& order : mine)
        if (order.State == BotOrder::OrderState::Accepted && (!next || BotOrder::After(next->DeadlineMs, order.DeadlineMs)))
            next = &order;
    BotAI::KeepFreeForDefensive(bot, next ? next->Spell : 0, next ? next->DeadlineMs : 0);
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
        else if (!BotDefensivePlan::ReadyByFire(RemainingMs(bot, info), order.FireAtMs, now))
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
    if (!due)
        return;
    auto const held = [&](char const* why, uint32 result)
    {
        if (StateFor(bot).RefusalLogged.Due((due->Id << 8) | 65u))
            BotEvent("Combat", "rotation", "defensive_order").Bot(bot).Str("what", "held").Str("why", why).UInt("spell", due->Spell).UInt("order_id", due->Id)
                .UInt("result", result).Int("land_in_ms", BotOrder::Diff(due->DeadlineMs, now)).UInt("cast_left_ms", CastLeftMs(bot)).Emit();
    };
    if (!CanAct(bot))
        return held("cannot_act", 0);

    // The hit is due: the defensive is cast now (it is off the global cooldown for most specs; one on it waits a tick).
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(due->Spell, DIFFICULTY_NONE);
    // The button casts the spell a talent put in its place (Ice Cold for Ice Block).
    SpellInfo const* const cast = info ? CastOf(bot, info) : nullptr;
    if (!cast || BotAI::GlobalCooldownBars(bot, cast))
        return held("global_cooldown", 0);
    SpellCastResult result;
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        result = CastOrdered(bot, bot, cast, "defensive_order");
        // A cast of its own that outlasts the wait for the hit is broken for it.
        if (result == SPELL_FAILED_SPELL_IN_PROGRESS)
        {
            uint32 const castLeftMs = CastLeftMs(bot);
            if (castLeftMs && BotDefensivePlan::BreaksOwnCast(castLeftMs, due->DeadlineMs, now, BotDefensivePlan::Config().MinLeadMs))
            {
                bot->InterruptNonMeleeSpells(false);
                result = CastOrdered(bot, bot, cast, "defensive_order");
            }
        }
    }
    if (result == SPELL_CAST_OK)
    {
        BotEvent("Combat", "rotation", "defensive_order").Bot(bot).UInt("spell", due->Spell).UInt("cast", cast->Id).UInt("order_id", due->Id)
            .Int("land_in_ms", BotOrder::Diff(due->DeadlineMs, now)).Int("late_ms", BotOrder::Diff(now, due->FireAtMs)).Real("hp_pct", bot->GetHealthPct()).Emit();
        OnTimelineDefensiveCast(bot, info);
        BotAI::KeepFreeForDefensive(bot, 0, 0);
    }
    else
        held(result == SPELL_FAILED_SPELL_IN_PROGRESS ? "casting" : "refused", uint32(result));
}

void BotRotationMgr::RunHealthReturn(Player* bot)
{
    auto const [spell, landMs] = BotDefensiveOrders::KeptCastOf(bot);
    SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
    if (!info || !bot->IsAlive() || !CanAct(bot) || BotAI::GlobalCooldownBars(bot, info))
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    if (landMs && !BotOrder::After(landMs, now))
        return;
    float const healthPct = bot->GetHealthPct();
    // The way back leads to the place of the first press: into what lies there by now only when it gives more than that takes.
    if (!landMs)
        if (std::optional<Position> const at = BotDefensiveOrders::KeptPlaceOf(bot))
            if (BotDefensiveValue::Ground const ground = BotAI::GroundAt(bot, at->GetPositionX(), at->GetPositionY()); !BotDefensiveValue::ReturnsTo(healthPct, ground))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(spell) << 8) | 66u))
                    BotEvent("Combat", "rotation", "health_return").Bot(bot).Str("what", "waits").Str("why", ground == BotDefensiveValue::Ground::Strike ? "strike_at_place" : "area_at_place")
                        .UInt("spell", spell).Real("hp_pct", healthPct).Real("place_yd", bot->GetExactDist2d(*at)).Emit();
                return;
            }
    SpellCastResult result;
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        result = CastOrdered(bot, bot, info, "health_return");
        if (result == SPELL_FAILED_SPELL_IN_PROGRESS)
        {
            uint32 const castLeftMs = CastLeftMs(bot);
            if (!landMs || BotDefensivePlan::BreaksOwnCast(castLeftMs, landMs, now, BotDefensivePlan::Config().MinLeadMs))
            {
                bot->InterruptNonMeleeSpells(false);
                result = CastOrdered(bot, bot, info, "health_return");
            }
        }
    }
    if (result == SPELL_CAST_OK)
    {
        BotDefensiveOrders::NoteKept(bot);
        // A step of the burst plan that names it has nothing left to press.
        if (landMs)
            BotBurstOrders::NotePress(bot, BotBurstPlan::Action::Spell, spell, true);
        BotEvent("Combat", "rotation", "health_return").Bot(bot).Str("what", landMs ? "kept" : "taken_back").UInt("spell", spell)
            .Int("land_in_ms", landMs ? BotOrder::Diff(landMs, now) : 0).Real("hp_pct", healthPct).Real("hp_after_pct", bot->GetHealthPct()).Emit();
    }
    else if (StateFor(bot).RefusalLogged.Due((uint64(spell) << 8) | 67u))
        BotEvent("Combat", "rotation", "health_return").Bot(bot).Str("what", "refused").UInt("spell", spell).UInt("result", uint32(result)).Emit();
}

void BotRotationMgr::AnswerThrows(Player* bot)
{
    constexpr uint32 LookMs = 2000;
    constexpr uint32 PartyMembers = 5;
    Group const* const group = bot->GetGroup();
    if (!group || group->GetMembersCount() > PartyMembers || !bot->IsAlive() || !bot->IsInCombat() || !CanAct(bot) || sBotLfgMgr->IsPartyTank(bot))
        return;
    float const healthPct = bot->GetHealthPct();
    std::vector<BotDefensivePlan::ThrowRisk> risks = ThrowRisksOf(bot, LookMs);
    std::erase_if(risks, [&](BotDefensivePlan::ThrowRisk const& risk)
    {
        return !risk.Kills(healthPct) || (!risk.Thrown && risk.LaunchMs > BotDefensivePlan::THROW_ANSWER_MS);
    });
    if (risks.empty())
        return;
    BotRotationDsl::Program const* const program = RotationProgramOf(bot);
    if (!program)
        return;

    uint32 const now = GameTime::GetGameTimeMS();
    uint32 castLeftMs = 0;
    for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        if (Spell const* const current = bot->GetCurrentSpell(slot))
            castLeftMs = std::max(castLeftMs, uint32(std::max<int32>(0, current->GetTimer())));
    std::vector<BotDefensivePlan::Defensive> defensives = OwnDefensivesOf(bot, SelfDeadlySpellsOf(*program), now);
    std::erase_if(defensives, [&](BotDefensivePlan::Defensive const& defensive)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(defensive.Spell, DIFFICULTY_NONE);
        return !info || BotAI::GlobalCooldownBars(bot, CastOf(bot, info));
    });

    for (BotDefensivePlan::ThrowRisk const& risk : risks)
    {
        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(risk.Spell, bot->GetMap()->GetDifficultyID());
        std::vector<BotDefensivePlan::Defensive> able = defensives;
        if (hit && hit->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES))
            std::erase_if(able, [](BotDefensivePlan::Defensive const& defensive) { return defensive.Share >= 1.0f; });
        if (hit && hit->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL)
            std::erase_if(able, [](BotDefensivePlan::Defensive const& defensive) { return ProtectsFromMagicOnly(defensive.Spell); });
        // One the guard plan keeps is spent when no free one saves the bot.
        std::vector<BotDefensivePlan::Defensive> free = able;
        std::erase_if(free, [&](BotDefensivePlan::Defensive const& defensive)
        {
            return BotBurstOrders::GuardKeptMs(bot, BotBurstPlan::Action::Spell, defensive.Spell).has_value() || BotBurstOrders::KeptForSoak(bot, defensive.Spell);
        });
        BotDefensivePlan::ThrowAnswer answer = BotDefensivePlan::AnswerThrow(risk, healthPct, free);
        if (!answer.Spell && free.size() < able.size())
            answer = BotDefensivePlan::AnswerThrow(risk, healthPct, able);
        // Its own cast goes on when it ends in time; what breaks it is a use that has to come before.
        uint32 const dueMs = now + (risk.Thrown ? risk.LandMs : risk.LaunchMs);
        bool const breaks = castLeftMs && BotDefensivePlan::BreaksOwnCast(castLeftMs, dueMs, now, BotDefensivePlan::Config().MinLeadMs);
        char const* done = nullptr;
        uint32 spell = answer.Spell;
        if (answer.Spell)
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            SpellInfo const* const button = sSpellMgr->GetSpellInfo(answer.Spell, DIFFICULTY_NONE);
            SpellInfo const* const cast = CastOf(bot, button);
            SpellCastResult result = CastOrdered(bot, bot, cast, "throw_answer");
            if (result == SPELL_FAILED_SPELL_IN_PROGRESS && breaks)
            {
                bot->InterruptNonMeleeSpells(false);
                result = CastOrdered(bot, bot, cast, "throw_answer");
            }
            if (result == SPELL_CAST_OK)
            {
                done = "defensive";
                OnTimelineDefensiveCast(bot, sSpellMgr->GetSpellInfo(answer.Spell, DIFFICULTY_NONE));
            }
        }
        else if (answer.Potion && (!castLeftMs || breaks))
            for (BotConsumables::Category const category : { BotConsumables::Category::Healthstone, BotConsumables::Category::HealPotion })
            {
                uint32 item = 0;
                if (!done && BotConsumables::Use(bot, category, true, item, spell) == BotConsumables::UseResult::Used)
                {
                    sBotQuestMgr->NoteConsumable(bot, category, spell);
                    done = BotConsumables::Name(category);
                }
            }
        if (done || sBotTimeline->Throttle(Trinity::StringFormat("throw:{}", bot->GetGUID().GetCounter()), now, 1000))
            BotEvent("Combat", "rotation", "throw_answer").Bot(bot).Str("what", done ? done : "none").UInt("spell", done ? spell : 0)
                .UInt("driver_spell", risk.Spell).Bool("thrown", risk.Thrown).UInt("launch_in_ms", risk.LaunchMs).UInt("land_in_ms", risk.LandMs)
                .Real("hit_pct", risk.Pct).Real("absorb_pct", risk.AbsorbPct).Real("hp_pct", healthPct).UInt("cast_left_ms", castLeftMs).Emit();
        if (done)
            return;
    }
}

bool BotRotationMgr::DefensiveOrderHolds(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    return controller && controller->DefensiveLane().Holds(bot->GetGUID(), GameTime::GetGameTimeMS());
}

namespace
{
    /// The defensive with a cost that \a bot meets a heavy hit aimed at it with, and how long until it is pressed; 0 when there is none.
    std::pair<uint32, uint32> MarkedDefensiveOf(Player* bot)
    {
        constexpr uint32 MARK_MS = 5000, PRESS_MS = 1500;
        constexpr float MARK_PCT = 40.0f;
        BotRotationDsl::Program const* const program = bot->IsInCombat() ? RotationProgramOf(bot) : nullptr;
        if (!program)
            return { };
        for (uint32 const spell : SelfDeadlySpellsOf(*program))
        {
            SpellInfo const* const info = bot->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
            if (!info || bot->HasAura(BotDefensiveAura::Of(spell)))
                continue;
            // Mana for one is always left.
            if (std::ranges::none_of(info->CalcPowerCost(bot, info->GetSchoolMask()), [](SpellPowerCost const& cost) { return cost.Amount > 0 && cost.Power != POWER_MANA; }))
                continue;
            uint32 landsMs = 0;
            for (BotDefensivePlan::DeclaredHit const& hit : sBotRotationMgr->DeclaredRandomHits(bot))
                if (hit.Own && hit.Pct >= MARK_PCT && hit.InMs <= MARK_MS && (!landsMs || hit.InMs < landsMs))
                    landsMs = std::max<uint32>(1, hit.InMs);
            uint32 const pressMs = landsMs > PRESS_MS ? landsMs - PRESS_MS : 0;
            return landsMs && RemainingMs(bot, info) <= pressMs ? std::pair(spell, pressMs) : std::pair<uint32, uint32>();
        }
        return { };
    }
}

uint32 BotRotationMgr::DefensiveLeftShort(Player* bot, SpellInfo const* cast) const
{
    uint32 spell = 0;
    uint32 inMs = 0;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (BotOrder::Order const* const order = controller ? controller->DefensiveLane().AcceptedOrderOf(bot->GetGUID()) : nullptr)
        {
            spell = order->Spell;
            inMs = uint32(std::max<int64>(0, BotOrder::Diff(order->Defense.FireAtMs, GameTime::GetGameTimeMS())));
        }
    }
    // A hit already aimed at the bot is met without an order too, once the first of its own defensives that costs something is ready.
    if (!spell)
        std::tie(spell, inMs) = MarkedDefensiveOf(bot);
    if (!spell || spell == cast->Id)
        return 0;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    if (!info)
        return 0;
    std::vector<SpellPowerCost> const spends = cast->CalcPowerCost(bot, cast->GetSchoolMask());
    for (SpellPowerCost const& cost : info->CalcPowerCost(bot, info->GetSchoolMask()))
        for (SpellPowerCost const& spend : spends)
            if (spend.Power == cost.Power && !BotDefensivePlan::LeavesCost(bot->GetPower(cost.Power), spend.Amount, cost.Amount, bot->GetPowerRegen(cost.Power), inMs))
                return spell;
    return 0;
}

uint64 BotRotationMgr::FireDefensiveOrder(Player* bot, SpellInfo const* info)
{
    Group const* const group = bot->GetGroup();
    if (!group || !info)
        return 0;
    // A cooldown the burst plan names too is spent on the bot's life: its step has nothing left to press.
    BotBurstOrders::NotePress(bot, BotBurstPlan::Action::Spell, info->Id, true);
    BotDefensivePlan::Lane::Protection cast;
    cast.HealthPct = bot->GetHealthPct();
    cast.FloorPct = float(sBotTimeline->DeadlyFloorPct());
    if (DefensiveAnswers(bot, info->Id))
    {
        cast.WorthPct = BotDefensiveOrders::WorthOf(bot, info->Id);
        cast.Share = DefensiveShare(info->Id);
    }
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    BotDefensivePlan::Lane lane = controller->DefensiveLane();
    uint64 const id = lane.Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), info->Id, bot->HasAura(info->Id, bot->GetGUID()), GameTime::GetGameTimeMS(), cast);
    BotOrder::Order const* const open = lane.AcceptedOrderOf(bot->GetGUID());
    if (open && open->Spell != info->Id)
        BotEvent("Combat", "rotation", "defensive_order").Bot(bot).Str("what", "stays_open").UInt("spell", open->Spell).UInt("order_id", open->Id)
            .UInt("cast", info->Id).Real("worth_pct", cast.WorthPct).Real("share", cast.Share).Real("projected_pct", open->Defense.ProjectedPct).Real("hp_pct", cast.HealthPct).Emit();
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

    // A party instance outside a boss pull's plan: the party lusts in the fight its schedule (`BotLustOrders`) gives the
    // raid haste, cast by the member with a lust spell ready within the order's reach of the fight's largest creature, the
    // pull plan's moment after the answer. A keystone counts once it runs. No member may be sated.
    std::map<ObjectGuid, BotLustPlan::KeystonePull>& pulls = controller.ResourceBoard().Lust.KeystonePulls;
    std::set<ObjectGuid> trashParties;
    InstanceMap const* const instance = map->ToInstanceMap();
    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
    if (instance && !instance->IsRaid() && (!challenge || challenge->GetState() == ChallengeModeRunState::Running))
    {
        std::set<ObjectGuid> groups;
        for (MapReference const& reference : map->GetPlayers())
            if (Player const* const player = reference.GetSource())
                if (Group const* const group = player->GetGroup())
                    groups.insert(group->GetGUID());
        for (ObjectGuid const& groupGuid : groups)
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            auto const planned = controller.PullPlanBoard().Parties.find(groupGuid);
            bool const bossPull = planned != controller.PullPlanBoard().Parties.end() && planned->second.Has && planned->second.Engaged;
            // A burst plan names the haste's moment at a boss too, in place of the pull plan's entry.
            if (bossPull && !BotBurstOrders::HasteDue(controller, groupGuid))
            {
                BotLustOrders::Update(controller, map, group, true, snapshot.NowMs);
                pulls.erase(groupGuid);
                continue;
            }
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
            // A fight that outlasts its lust (or an order nobody cast) is asked again once the haste is off the party.
            if (pull.Over(snapshot.NowMs - pull.PullMs, BotPullPlan::LustWindowMs)
                && std::none_of(members.begin(), members.end(), [](Player const* member)
                    { return std::any_of(std::begin(BOT_LUST_AURAS), std::end(BOT_LUST_AURAS), [member](uint32 aura) { return member->HasAura(aura); }); }))
            {
                pull = BotLustPlan::KeystonePull();
                pull.PullMs = snapshot.NowMs;
            }
            Creature const* const victim = BotLustOrders::Update(controller, map, group, bossPull, snapshot.NowMs);
            if (pull.Victim.IsEmpty())
            {
                bool const sated = std::any_of(members.begin(), members.end(), [](Player const* member) { return member->IsAlive() && IsSated(member); });
                if (victim && !sated)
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
                        BotInstanceController::Run const* const run = controller.FindRun(groupGuid);
                        BotDungeonRoute::Route const* const route = run ? run->PullRoute.Route.get() : nullptr;
                        BotDungeonRoute::Pull const* const routed = route ? route->PullOfSpawn(victim->GetSpawnId()) : nullptr;
                        uint32 const standMs = run ? run->Chain.StandAtMs : 0;
                        BotEvent("Combat", "controller", "keystone_lust").Bot(caster).By("framework").UInt("party", groupGuid.GetCounter()).UInt("spell", casterSpell).UInt("victim_entry", pull.VictimEntry)
                            .UInt("victim_spawn", victim->GetSpawnId()).UInt("route_pull", routed ? routed->Number : 0).UInt("victim_max_hp", victim->GetMaxHealth()).UInt("from_pull_ms", pull.QualifiedMs)
                            .Str("at", BotGatherCapacity::ForcedFight(controller, groupGuid) ? "forced" : "schedule")
                            .Int("from_stand_ms", standMs ? BotOrder::Diff(snapshot.NowMs, standMs) : 0).Emit();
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
                party.EntryAtMs = pull.AtMs();
                party.EntryEndMs = pull.EndMs(BotPullPlan::LustWindowMs);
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
        // None while the party's schedule keeps the haste for a later fight.
        bool const held = !map->IsRaid() && BotLustOrders::Holds(controller, partyGuid);
        for (BotPullPlan::Entry const& entry : plan.Plan.Entries)
            if (!held && entry.Kind == BotPullPlan::EntryKind::Lust && entry.ActualMs < 0)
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
    if (!info || BotAI::GlobalCooldownBars(bot, info))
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

namespace
{
    /// The one-rule program of a burst step, parsed once and kept for the server's life.
    BotRotationDsl::Program const* BurstProgram(BotBurstPlan::Action what, uint32 spell)
    {
        static std::mutex mutex;
        static std::map<std::pair<BotBurstPlan::Action, uint32>, std::unique_ptr<BotRotationDsl::Program>> programs;
        std::lock_guard<std::mutex> lock(mutex);
        std::unique_ptr<BotRotationDsl::Program>& slot = programs[{ what, spell }];
        if (!slot)
        {
            slot = std::make_unique<BotRotationDsl::Program>();
            std::string const text = what == BotBurstPlan::Action::DamagePotion ? "when in_combat -> use_item damage_potion"
                : what == BotBurstPlan::Action::Trinket ? "when in_combat -> use_trinket"
                : BotBurstPlan::GoesToDamageDealer(spell) ? Trinity::StringFormat("when knows({0}) and ready({0}) and top_damage_ally({0}) -> cast {0} top_damage_ally({0})", spell)
                : Trinity::StringFormat("when knows({0}) and ready({0}) and affordable({0}) -> cast {0}", spell);
            std::string error;
            if (!BotRotationDsl::Parse(text, *slot, error))
            {
                TC_LOG_ERROR("misc", "BotRotationMgr: burst program '{}' does not parse: {}", text, error);
                slot = std::make_unique<BotRotationDsl::Program>();
            }
        }
        return slot->Empty() ? nullptr : slot.get();
    }
}

bool BotRotationMgr::RunBurstOrders(Player* bot)
{
    if (!bot->IsAlive() || !bot->IsInCombat())
        return false;
    std::vector<BotBurstOrders::Press> const presses = BotBurstOrders::DueOf(bot, BotBurstPlan::Kind::Burst);
    if (presses.empty())
        return false;
    // A priest that has fallen has the seconds of its spirit left: they go to heals, not to a cooldown that outlasts them.
    if (bot->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
    {
        for (BotBurstOrders::Press const& press : presses)
            BotBurstOrders::NoteHeld(bot, press.Id, "spirit_of_redemption");
        return false;
    }
    // Combo points a finisher waits for, and no longer than this: the step's worth is mostly its moment.
    constexpr uint32 POINTS_WAIT_MS = 4000;
    constexpr uint32 SPELL_EVISCERATE = 196819;
    constexpr uint32 SPELL_ANCIENT_ARTS = 1268939;
    constexpr uint32 SPELL_ANCIENT_ARTS_READY = 1269163;
    constexpr uint32 SPELL_SHADOW_TECHNIQUES = 196911;
    for (BotBurstOrders::Press const& press : presses)
    {
        if (!CanAct(bot))
        {
            BotBurstOrders::NoteHeld(bot, press.Id, "stunned");
            return false;
        }
        if (!press.InReach && !(press.What == BotBurstPlan::Action::Spell && BotBurstPlan::GoesToDamageDealer(press.Spell)))
        {
            BotBurstOrders::NoteHeld(bot, press.Id, "no_enemy_in_reach");
            return false;
        }
        if (press.What == BotBurstPlan::Action::Spell)
        {
            // One that returns health is the defensive orders' to press, and to press again.
            if (BotDefensiveAura::ReturnsHealth(press.Spell) && BotDefensiveOrders::Decides(bot, press.Spell))
            {
                BotBurstOrders::NoteHeld(bot, press.Id, "returns_health");
                continue;
            }
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(press.Spell, DIFFICULTY_NONE);
            if (!info)
                continue;
            std::vector<SpellPowerCost> const costs = info->CalcPowerCost(bot, info->GetSchoolMask());
            bool const opensFinishers = BotBurstPlan::OpensFinishers(press.Spell);
            if (press.LateMs < POINTS_WAIT_MS && bot->GetPower(POWER_COMBO_POINTS) + 1 < bot->GetMaxPower(POWER_COMBO_POINTS)
                && (opensFinishers || std::any_of(costs.begin(), costs.end(), [](SpellPowerCost const& cost) { return cost.Power == POWER_COMBO_POINTS; })))
            {
                BotBurstOrders::NoteHeld(bot, press.Id, "combo_points");
                continue;
            }
            if (opensFinishers)
                if (SpellInfo const* const finisher = sSpellMgr->GetSpellInfo(SPELL_EVISCERATE, DIFFICULTY_NONE); finisher && BotAI::GlobalCooldownBars(bot, finisher))
                {
                    BotBurstOrders::NoteHeld(bot, press.Id, "gcd");
                    continue;
                }
            // The builders of the rotation ready the finisher in the meantime.
            if (BotBurstPlan::WaitsForAncientArts(press.Spell) && bot->HasAura(SPELL_ANCIENT_ARTS) && !bot->HasAura(SPELL_ANCIENT_ARTS_READY))
            {
                int32 const stored = int32(bot->GetAuraCount(SPELL_SHADOW_TECHNIQUES));
                int32 const missing = std::max(0, bot->GetMaxPower(POWER_COMBO_POINTS) - bot->GetPower(POWER_COMBO_POINTS));
                if (!BotBurstPlan::ReadiesAncientArts(press.Spell, stored, missing) && press.LateMs < BotBurstPlan::AncientArtsWaitMs(stored, missing))
                {
                    BotBurstOrders::NoteHeld(bot, press.Id, "ancient_arts");
                    continue;
                }
            }
        }
        BotRotationDsl::Program const* const program = BurstProgram(press.What, press.Spell);
        if (!program)
            continue;
        BotRotationState& state = StateFor(bot);
        state.BurstStep = true;
        bool const pressed = RunDslRotation(bot, *program, false);
        state.BurstStep = false;
        if (pressed)
            return true;
        BotBurstOrders::NoteHeld(bot, press.Id, state.IdleWhy.empty() ? "not_ready" : state.IdleWhy);
    }
    return false;
}

bool BotRotationMgr::RunPartyShield(Player* bot)
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsAlive() || !bot->IsInCombat() || !IsPartyHealer(bot) || !CanAct(bot) || bot->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
        return false;
    // The windows are predicted again on every plan: one that moves by less than this is the same.
    constexpr int64 SAME_WINDOW_MS = 1000;
    std::optional<BotConsumables::PartyShield> const shield = BotConsumables::PartyShieldTrinket(bot);
    if (!shield || shield->ReadyInMs)
        return false;
    uint32 const now = GameTime::GetGameTimeMS();
    std::optional<uint32> landMs;
    bool planned = false;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return false;
        BotCooldownBoard::FightState const& fight = controller->CooldownBoard().OfParty(group->GetGUID()).Fight;
        for (BotCooldownBoard::UpcomingSpan const& turn : fight.RaidTurns)
            if (BotDefensivePlan::PartyShieldGoesFirst(BotCooldownPlan::Diff(turn.LandMs, now)) && (!landMs || BotCooldownPlan::After(*landMs, turn.LandMs)))
                landMs = turn.LandMs;
        if (landMs)
            planned = std::any_of(fight.PartyShields.begin(), fight.PartyShields.end(), [&](BotDefensivePlan::GuardUse const& use)
                { return use.Bot == bot->GetGUID() && use.Use.Spell == shield->Spell && std::abs(BotCooldownPlan::Diff(use.Use.StartMs, *landMs)) <= SAME_WINDOW_MS; });
    }
    if (!landMs || (!planned && !BotBurstOrders::OrderedBy(bot, BotBurstPlan::Action::Trinket, *landMs))
        || BotBurstOrders::Holds(bot, BotBurstPlan::Action::Trinket, shield->Spell).value_or(false))
        return false;
    BotRotationDsl::Program const* const program = BurstProgram(BotBurstPlan::Action::Trinket, 0);
    if (!program)
        return false;
    BotRotationState& state = StateFor(bot);
    state.BurstStep = true;
    bool const used = RunDslRotation(bot, *program, false);
    state.BurstStep = false;
    return used;
}

bool BotRotationMgr::LustOrderHolds(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    if (bot->IsInCombat() && !bot->GetMap()->IsRaid() && !BotLustOrders::Grants(*controller, group->GetGUID()))
        return true;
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
