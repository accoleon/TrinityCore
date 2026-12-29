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
#include "BotAI.h"
#include "BotAIInternal.h"
#include "BotCarryOrders.h"
#include "BotConsumables.h"
#include "BotEncounterBoss.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPositionOrders.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotResourceBoard.h"
#include "BotTimeline.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotEncounter.h"
#include "BotSoakPlanner.h"
#include "BotWakeGate.h"
#include "CombatManager.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceBotInfo.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <mutex>
#include <shared_mutex>
#include <tuple>

namespace
{
    using BotBurstPlan::Action;
    using BotBurstPlan::Cover;
    using BotBurstPlan::Kind;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    constexpr BotBurstPlan::Config CONFIG;
    // A member that comes late to the window's fight still presses what is back soon after its next moment.
    constexpr BotBurstPlan::Config LATE_CONFIG{ .LateSec = 15.0 };
    // The puller walks on while the last creatures of a fight die, so a fight ahead may begin this much sooner than its projection, which ends the
    // fight now first: a cooldown for a larger gather is kept by that.
    constexpr BotBurstPlan::Config SOONER_CONFIG{ .LateSec = -10.0 };
    // The same for a boss ahead, whose fight before him ends with the party's cooldowns: his opening is kept by a projection this much shorter.
    constexpr double BOSS_SOONER_SEC = 15.0;
    // The guard plan's group cooldown for a fight ahead: the projection of the fight now, which ends first, runs up to this much long, and every
    // use the plan's log makes is a step of it, so an earlier use the next step may miss is one the log does not make either.
    constexpr BotBurstPlan::Config PARTY_CONFIG{ .LateSec = -35.0 };
    // A closed record stays this long.
    constexpr uint32 KEEP_MS = 120000;
    constexpr double POTION_SEC = 300.0;
    constexpr float RANGED_REACH_YD = 40.0f;
    constexpr double CARRY_DRAW_SEC = 25.0;
    constexpr uint32 STAND_FRESH_MS = 2000;
    // A creature this close to the tank is gathered: the stand's own measure (`BotPullApproachOrders::Collapse`).
    constexpr float PACK_YD = 8.0f;
    // This many creatures at the tank are a pack: area strikes on it are worth more than a lone creature, and the fight waits for no patrol.
    constexpr std::size_t PACK_STANDS_MIN = 3;
    // A guard step whose spell comes back later than this goes to another member that has one now.
    constexpr uint32 HAND_OVER_MS = 2000;
    // The tank on its way to a boss is looked at within this distance of him.
    constexpr float BOSS_WAY_YD = 80.0f;
    /// How far off the boss a pack is drawn into is looked for.
    constexpr float CARRY_WAY_YD = 250.0f;
    constexpr Kind BOTH[] = { Kind::Burst, Kind::Guard };

    OrderKind KindOf(Kind kind) { return kind == Kind::Guard ? OrderKind::Guard : OrderKind::Burst; }

    // Bloodlust, Heroism, Time Warp, Fury of the Aspects and the hunter pet's Primal Rage; and the exhaustion each form leaves.
    constexpr uint32 HASTE_AURAS[] = { 2825, 32182, 80353, 390386, 264667 };
    constexpr uint32 HASTE_CASTS[] = { 2825, 32182, 80353, 390386 };
    constexpr uint32 HASTE_EXHAUSTION[] = { 57724, 57723, 80354, 390435, 264689, 95809 };

    // The two Holy Armaments share one button: Holy Bulwark and Sacred Weapon take turns on it.
    constexpr uint32 SPELL_HOLY_ARMAMENTS = 432459;
    constexpr uint32 AURA_SACRED_WEAPON_NEXT = 432478;
    constexpr uint32 AURA_SHADOW_BLADES = 121471;
    constexpr uint32 AURA_GOREMAWS_BITE = 1309274;
    constexpr uint32 AURA_SHADOW_DANCE = 185313;

    std::shared_mutex PlansLock;
    using PlanMap = std::map<std::pair<uint32, uint32>, std::shared_ptr<BotBurstPlan::Plan const>>;     // (map, route id) -> its plan
    std::array<PlanMap, BotBurstPlan::KINDS> Plans;     // by `BotBurstPlan::Kind`; guarded by PlansLock

    std::shared_ptr<BotBurstPlan::Plan const> PlanOf(Kind kind, uint32 mapId, uint32 route)
    {
        std::shared_lock<std::shared_mutex> const guard(PlansLock);
        PlanMap const& plans = Plans[std::size_t(kind)];
        auto const it = plans.find({ mapId, route });
        return it == plans.end() ? nullptr : it->second;
    }

    uint32 SpecOf(Player const* bot) { return uint32(bot->GetPrimarySpecialization()); }

    template <std::size_t N>
    bool HasAny(Player const* player, uint32 const (&auras)[N])
    {
        return std::any_of(std::begin(auras), std::end(auras), [player](uint32 aura) { return player->HasAura(aura); });
    }

    using BotGroupMembers::MembersOn;

    /// The on-use trinket `BotConsumables::UseTrinket` would take: until it is ready and how long it takes to come back; nothing without one.
    std::optional<std::pair<double, double>> TrinketOf(Player const* bot)
    {
        std::optional<std::pair<double, double>> best;
        for (uint8 const slot : { uint8(EQUIPMENT_SLOT_TRINKET1), uint8(EQUIPMENT_SLOT_TRINKET2) })
        {
            Item const* const item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!item || item->IsBroken())
                continue;
            uint32 const spell = BotConsumables::UseSpell(item->GetTemplate());
            SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
            if (!info || info->IsPassive() || info->CalcCastTime() > 0 || info->HasAura(SPELL_AURA_MECHANIC_IMMUNITY))
                continue;
            uint32 recoveryMs = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
            for (ItemEffectEntry const* const effect : item->GetTemplate()->Effects)
                if (effect && effect->SpellID == int32(spell))
                    recoveryMs = uint32(std::max({ int32(recoveryMs), effect->CoolDownMSec, effect->CategoryCoolDownMSec }));
            double const leftSec = bot->GetSpellHistory()->IsReady(info, item->GetEntry()) ? 0.0
                : std::chrono::duration<double>(bot->GetSpellHistory()->GetRemainingCooldown(info)).count();
            if (!best || leftSec < best->first)
                best = { leftSec, recoveryMs / 1000.0 };
        }
        return best;
    }

    /// How \a bot's press stands, with the time it took to come back lately in place of its nominal cooldown (talents and procs shorten it).
    BotBurstPlan::Cooldown CooldownOf(BotBurstOrders::Track const& track, Player const* bot, Action what, uint32 spell)
    {
        BotBurstPlan::Cooldown cooldown;
        cooldown.Ready = 1;
        if (what == Action::Spell)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
            if (!info)
                return cooldown;
            cooldown.NextSec = double(BotRotationDetail::ReadyInMs(bot, info)) / 1000.0;
            cooldown.Ready = cooldown.NextSec > 0.0 ? 0 : 1;
            cooldown.Sec = double(BotRotationDetail::SpellRecoveryMs(info, bot)) / 1000.0;
            if (int32 const charges = info->ChargeCategoryId ? bot->GetSpellHistory()->GetMaxCharges(info->ChargeCategoryId) : 0; charges > 1)
            {
                cooldown.Charges = uint32(charges);
                cooldown.Ready = uint32(std::max(0, bot->GetSpellHistory()->GetCharges(info->ChargeCategoryId)));
                cooldown.Sec = bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId) / 1000.0;
                cooldown.NextSec = bot->GetSpellHistory()->GetChargeRecoveryRemaining(info->ChargeCategoryId) / 1000.0;
            }
        }
        else if (what == Action::Trinket)
        {
            if (std::optional<std::pair<double, double>> const trinket = TrinketOf(bot))
            {
                cooldown.NextSec = trinket->first;
                cooldown.Ready = trinket->first > 0.0 ? 0 : 1;
                cooldown.Sec = trinket->second;
            }
        }
        else if (what == Action::DamagePotion || what == Action::HealthPotion)
            cooldown.Sec = POTION_SEC;
        if (what == Action::Spell && cooldown.Charges == 1)
            if (auto const it = track.Recoveries.find({ bot->GetGUID(), { uint8(what), spell } }); it != track.Recoveries.end() && it->second.LastSec > 0.0)
                cooldown.Sec = std::min(cooldown.Sec, std::max(it->second.LastSec, it->second.BeforeSec));
        return cooldown;
    }

    /// Keeps the time each of the plan's spells took to come back.
    void WatchRecoveries(BotBurstOrders::Track& track, std::vector<Player*> const& members, uint32 now)
    {
        for (Player const* const member : members)
        {
            uint32 const spec = SpecOf(member);
            std::set<uint32> spells;
            for (BotBurstPlan::Window const& window : track.Plan->Windows)
                for (BotBurstPlan::Step const& step : window.Steps)
                    if (step.Spec == spec && step.What == Action::Spell)
                        spells.insert(step.Spell);
            for (auto const& [of, spell] : track.Plan->OnCooldown)
                if (of == spec)
                    spells.insert(spell);
            for (uint32 const spell : spells)
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
                if (!info)
                    continue;
                BotBurstOrders::Recovery& recovery = track.Recoveries[{ member->GetGUID(), { uint8(Action::Spell), spell } }];
                if (BotRotationDetail::ReadyInMs(member, info))
                {
                    if (!recovery.SinceMs)
                        recovery.SinceMs = std::max(now, 1u);
                }
                else if (recovery.SinceMs)
                {
                    recovery.BeforeSec = recovery.LastSec;
                    recovery.LastSec = std::max(1.0, getMSTimeDiff(recovery.SinceMs, now) / 1000.0);
                    recovery.SinceMs = 0;
                }
            }
        }
    }

    /// The seconds until \a creature, drawn and \a yd short of the reach of the strikes at the tank, is in it: a hold or a cast on it ends first.
    /// Nothing for one that stands where it is.
    std::optional<double> ComesInSec(Creature* creature, float yd)
    {
        uint32 const standsMs = std::max(BotRotationDetail::HelplessMs(creature), BotRotationDetail::MeleeHoldMs(creature, true));
        if (BotAIDetail::HoldsItsGround(creature) || (!standsMs && !creature->isMoving()))
            return std::nullopt;
        return standsMs / 1000.0 + yd / std::max(1.0f, creature->GetSpeed(MOVE_RUN));
    }

    /// The pack of the party's gather: its creatures in the fight, and those of a gather under way that are not. What a creature summoned in the fight
    /// does says nothing of the pack.
    /// \a bossHeld: the pull of a boss beside the fight waits for the healer's mana.
    void ReadPack(BotBurstOrders::PartyState& party, Map* map, Group* group, BotInstanceController::Run const& run, std::set<ObjectGuid> const& fighting, bool stands, bool bossHeld,
        uint32 now)
    {
        if (party.PackChainMs != run.Chain.ChainStartMs)
        {
            party.PackChainMs = run.Chain.ChainStartMs;
            party.PackStandMs = 0;
            party.PackStoodMs = 0;
            party.PackCame.clear();
            party.Pack = {};
        }
        if (!stands)
            party.PackStandMs = 0;
        else if (!party.PackStandMs)
            party.PackStandMs = std::max(now, 1u);
        if (!party.PackStoodMs)
            party.PackStoodMs = party.PackStandMs;
        uint32 most = party.Pack.Most, cameMs = 0;
        party.CarriedBoss = 0;
        party.CarriedInSec = -1.0;
        party.Pack = {};
        party.AtPack.clear();
        Player const* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
        double health = 0.0;
        std::vector<BotBurstPlan::Struck> strikes;
        for (ObjectGuid const& guid : fighting)
        {
            Creature* const creature = map->GetCreature(guid);
            if (!creature || !creature->IsAlive() || !BotWakeGate::FightsParty(creature, group)
                || (!creature->GetSpawnId() && std::find(run.Pack.begin(), run.Pack.end(), guid) == run.Pack.end()))
                continue;
            ++party.Pack.Fighting;
            uint32 const at = party.PackCame.try_emplace(guid, std::max(now, 1u)).first->second;
            if (!cameMs || getMSTimeDiff(at, now) > getMSTimeDiff(cameMs, now))
                cameMs = at;
            if (BotDungeonDetail::IsEncounterBoss(creature))
                ++party.Pack.Bosses;
            else if (uint32 const into = BotCarryOrders::IntoOf(run, creature))
                party.CarriedBoss = into;
            if (!tank || !tank->IsAlive())
                continue;
            BotThreatPicture::Foe const* const foe = [&]()
            {
                auto const at = std::ranges::find(run.Threat.Foes, guid, &BotThreatPicture::Foe::Guid);
                return at == run.Threat.Foes.end() ? nullptr : &*at;
            }();
            double const lifeSec = foe && foe->LossPerSec > 0.0f ? double(creature->GetHealth()) / foe->LossPerSec : 0.0;
            if (float const yd = tank->GetExactDist2d(creature) - creature->GetCombatReach(); yd > PACK_YD)
            {
                if (std::optional<double> const inSec = ComesInSec(creature, yd - PACK_YD))
                    strikes.push_back({ *inSec, lifeSec });
                continue;
            }
            strikes.push_back({ 0.0, lifeSec });
            party.AtPack.insert(guid);
            party.Pack.Boss |= BotDungeonDetail::IsEncounterBoss(creature);
            health += double(creature->GetHealthPct()) / 100.0;
        }
        if (run.Chain.ChainGathering)
            for (ObjectGuid const& guid : run.Pack)
                if (Creature const* const creature = map->GetCreature(guid); creature && creature->IsAlive() && !BotWakeGate::FightsParty(creature, group))
                {
                    ++party.Pack.Undrawn;
                    // The tank fetches it: there and back.
                    if (tank && tank->IsAlive())
                        strikes.push_back({ 2.0 * tank->GetExactDist2d(creature) / std::max(1.0f, tank->GetSpeed(MOVE_RUN)), 0.0 });
                }
        if (!party.Pack.Undrawn && BotBurstPlan::Follows(cameMs, party.PackStoodMs, CONFIG))
        {
            most = 0;
            party.PackStoodMs = std::max(now, 1u);
        }
        Creature const* const boss = party.CarriedBoss && tank && tank->IsAlive() ? tank->FindNearestCreature(party.CarriedBoss, CARRY_WAY_YD) : nullptr;
        double const attackableInSec = boss ? InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss) / 1000.0 : 0.0;
        // A boss who sleeps comes as he wakes, however long the pack has stood.
        if (party.CarriedBoss && (party.Bosses.count(party.CarriedBoss) || run.Walk.GuideKilled.count(party.CarriedBoss)
            || (attackableInSec <= 0.0 && !(boss && boss->IsImmuneToPC()) && party.PackStandMs && getMSTimeDiff(party.PackStandMs, now) >= CONFIG.CarryKeepMs)))
            party.CarriedBoss = 0;
        if (party.CarriedBoss && boss)
            party.CarriedInSec = BotBurstPlan::CarriedInSec(tank->GetExactDist2d(boss) / std::max(1.0f, tank->GetSpeed(MOVE_RUN)), attackableInSec,
                bossHeld || boss->IsImmuneToPC());
        party.Pack.Stands = stands;
        party.Pack.StoodMs = party.PackStandMs ? getMSTimeDiff(party.PackStandMs, now) : 0;
        party.Pack.At = uint32(party.AtPack.size());
        party.Pack.WaitSec = BotBurstPlan::BurstWaitSec(strikes, CONFIG);
        party.Pack.Most = std::max(most, party.Pack.Fighting + party.Pack.Undrawn);
        party.Pack.Health = party.AtPack.empty() ? 0.0 : health / double(party.AtPack.size());
    }

    /// Whether the larger part of the gather that holds the route pull \a number, by its health, stands undrawn with that pull in it: a few creatures of the
    /// gather that found the party before the draw are no stand of it, and the burst waits for the rest.
    bool AheadOfFight(Map* map, Group const* group, BotInstanceController::Run const& run, uint32 number)
    {
        std::vector<BotDungeonRoute::Pull> const& pulls = run.PullRoute.Route->Pulls;
        auto const pull = std::ranges::find(pulls, number, &BotDungeonRoute::Pull::Number);
        if (pull == pulls.end())
            return false;
        auto const gatherOf = [&](uint64 spawn) { return BotPullChainOrders::PullChainOf(run.MapId, run.PullRoute.RouteId, spawn); };
        std::set<uint32> gathers;
        for (uint64 const spawn : pull->Spawns)
            if (uint32 const gather = gatherOf(spawn))
                gathers.insert(gather);
        uint64 fights = 0, undrawn = 0;
        bool ahead = false;
        for (BotDungeonRoute::Pull const& other : pulls)
            for (uint64 const spawn : other.Spawns)
            {
                if (!gathers.count(gatherOf(spawn)))
                    continue;
                auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
                for (auto it = range.first; it != range.second; ++it)
                {
                    if (!it->second->IsAlive())
                        continue;
                    bool const fighting = BotWakeGate::FightsParty(it->second, group);
                    (fighting ? fights : undrawn) += it->second->GetHealth();
                    ahead = ahead || (!fighting && other.Number == number);
                }
            }
        return ahead && undrawn > fights;
    }

    /// The stands and bosses of the party's fight now: what of the route stands (`BotBurstPlan::StandingPulls`), from the chained gather's stand
    /// and the lust lane's reading of what fights the party (`BotLustPlan::ScheduleState`).
    void ReadFight(BotInstanceController& controller, BotBurstOrders::PartyState& party, Map* map, Group* group,
        BotInstanceController::Run const& run, uint32 now)
    {
        std::map<ObjectGuid, BotLustPlan::ScheduleState> const& schedules = controller.ResourceBoard().Lust.Schedules;
        auto const schedule = schedules.find(group->GetGUID());
        bool const fresh = schedule != schedules.end() && schedule->second.FightMs && getMSTimeDiff(schedule->second.FightMs, now) < CONFIG.GapMs;
        std::set<uint32> pulls, bosses;
        BotDungeonRoute::Route const& route = *run.PullRoute.Route;
        if (fresh)
            for (ObjectGuid const& guid : schedule->second.Fighting)
            {
                Creature const* const creature = map->GetCreature(guid);
                if (!creature || !creature->IsAlive() || !BotWakeGate::FightsParty(creature, group))
                    continue;
                party.FightMs = std::max(now, 1u);
                if (BotDungeonDetail::IsEncounterBoss(creature))
                    bosses.insert(creature->GetEntry());
                if (BotDungeonRoute::Pull const* const pull = route.PullOfSpawn(creature->GetSpawnId()))
                    pulls.insert(pull->Number);
            }
        if (!party.FightMs || getMSTimeDiff(party.FightMs, now) >= CONFIG.GapMs)
        {
            party.Stands.clear();
            party.Parts.clear();
            party.Fighting.clear();
            party.Gathering.clear();
            party.Bosses.clear();
            party.Pack = {};
            party.CarriedBoss = 0;
            party.CarriedInSec = -1.0;
            party.PackStandMs = 0;
            party.PackStoodMs = 0;
            party.PackCame.clear();
            party.AtPack.clear();
            return;
        }
        for (uint32 const boss : bosses)
            party.Bosses.try_emplace(boss, now);
        party.Fighting = pulls;
        BotRoutePhase::PartyState const* const phase = BotRoutePhase::Of(controller, group->GetGUID());
        bool const marked = phase && phase->Gathers();
        BotBurstPlan::Standing standing;
        standing.Held = marked ? phase->Stands() : run.Chain.StandAtMs != 0;
        standing.Stands = marked ? phase->Stands() : fresh && schedule->second.Stands && !(run.Chain.ChainGathering && !run.Chain.StandAtMs && !run.Pull.WalkCollapseMs);
        standing.RestMs = fresh && schedule->second.BurstRestMs ? std::max(1u, getMSTimeDiff(schedule->second.BurstRestMs, now)) : 0;
        standing.RestMaxMs = uint32(BotLustSchedule::Config().BurstRestMaxSec * 1000.0);
        auto const prep = controller.PrepState().Parties.find(group->GetGUID());
        bool const bossHeld = prep != controller.PrepState().Parties.end() && prep->second.OverlapWhy.ends_with(":boss_healer");
        ReadPack(party, map, group, run, fresh ? schedule->second.Fighting : std::set<ObjectGuid>(), standing.Held || standing.Stands, bossHeld, now);
        std::set<uint32> gathers;
        for (BotDungeonRoute::Pull const& pull : route.Pulls)
            if (pulls.count(pull.Number))
                for (uint64 const spawn : pull.Spawns)
                    if (uint32 const gather = BotPullChainOrders::PullChainOf(run.MapId, run.PullRoute.RouteId, spawn))
                        gathers.insert(gather);
        for (BotDungeonRoute::Pull const& pull : route.Pulls)
            if (std::any_of(pull.Spawns.begin(), pull.Spawns.end(), [&](uint64 spawn)
                { return gathers.count(BotPullChainOrders::PullChainOf(run.MapId, run.PullRoute.RouteId, spawn)) != 0; }))
                standing.Gather.insert(pull.Number);
        party.Gathering = standing.Gather;
        party.Gathering.insert(pulls.begin(), pulls.end());
        standing.Fighting = std::move(pulls);
        if (marked)
        {
            // The guide marks the gather the party is at: its route pulls stand with it, those away or dead as a part of it, and no other gather does.
            if (phase->Stands() && !party.Fighting.empty())
                for (uint32 const pull : phase->Now().Pulls)
                    (party.Fighting.count(pull) ? party.Stands : party.Parts).try_emplace(pull, phase->StandMs);
            return;
        }
        // The stand's moment is when the tank took it, unless the party waited there for more of the gather.
        uint32 const sinceMs = run.Chain.StandAtMs && getMSTimeDiff(run.Chain.StandAtMs, now) < STAND_FRESH_MS ? run.Chain.StandAtMs : now;
        for (uint32 const pull : BotBurstPlan::StandingPulls(standing))
            if (standing.Fighting.count(pull))
                party.Stands.try_emplace(pull, sinceMs);
            else if (!AheadOfFight(map, group, run, pull))
                party.Parts.try_emplace(pull, sinceMs);
    }

    /// The projected time of each window's anchor, from the lust lane's reading of the fights ahead.
    void ReadAhead(BotInstanceController& controller, BotBurstOrders::PartyState& party, ObjectGuid group, BotInstanceController::Run const& run)
    {
        auto const it = controller.ResourceBoard().Lust.Schedules.find(group);
        if (it == controller.ResourceBoard().Lust.Schedules.end() || !it->second.AheadMs || it->second.AheadMs == party.ProjectedMs)
            return;
        party.ProjectedMs = it->second.AheadMs;
        for (BotBurstOrders::Track& track : party.Tracks)
        {
            track.AnchorInSec.clear();
            track.Larger.clear();
        }
        auto const capacity = controller.GatherCapacity().Parties.find(group);
        bool const passes = capacity != controller.GatherCapacity().Parties.end() && capacity->second.Open.Open && !capacity->second.Open.Forced
            && capacity->second.Open.ProjChance <= BotGatherProjection::OVERLAP_MAX_DEATH_CHANCE;
        // The walk with a pack to its boss, which the reading of the fights leaves out.
        auto const drawsInto = [&](uint32 boss)
        {
            auto const ready = run.Carry.Ready.find(boss);
            return (ready == run.Carry.Ready.end() || ready->second.IsEmpty()) && std::any_of(run.PullRoute.Route->Pulls.begin(), run.PullRoute.Route->Pulls.end(),
                [&](BotDungeonRoute::Pull const& pull) { return BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel) == boss; });
        };
        for (BotBurstOrders::Track& track : party.Tracks)
            for (std::size_t i = 0; track.Plan && i < track.Plan->Windows.size(); ++i)
        {
            BotBurstPlan::Window const& window = track.Plan->Windows[i];
            for (BotLustSchedule::Fight const& fight : it->second.Ahead)
            {
                bool const boss = window.At == BotBurstPlan::Anchor::Boss;
                if (fight.Boss != boss || (boss ? fight.Pull != window.AnchorId : fight.Pull > window.AnchorId))
                    continue;
                // The last gather that begins at or before the route pull holds it.
                track.AnchorInSec[uint32(i)] = fight.InSec + (boss && drawsInto(fight.Pull) ? CARRY_DRAW_SEC : 0.0);
                if (std::size_t const fighting = it->second.Fighting.size(); !boss && fight.Creatures > fighting && BotBurstPlan::SafeWithout(fighting, fight.Creatures, passes))
                    track.Larger.insert(uint32(i));
                else
                    track.Larger.erase(uint32(i));
            }
        }
    }

    /// The seconds until the anchor of \a window happens; negative: not known, or behind the party.
    double AnchorsInSec(BotBurstOrders::PartyState const& party, BotBurstOrders::Track const& track, std::size_t window, uint32 now)
    {
        auto const it = track.AnchorInSec.find(uint32(window));
        double const inSec = it == track.AnchorInSec.end() ? -1.0
            : std::max(0.0, it->second - getMSTimeDiff(party.ProjectedMs, now) / 1000.0);
        BotBurstPlan::Window const& of = track.Plan->Windows[window];
        double const carriedInSec = of.At == BotBurstPlan::Anchor::Boss && of.AnchorId == party.CarriedBoss ? party.CarriedInSec : -1.0;
        return BotBurstPlan::BossInSec(inSec, carriedInSec);
    }

    double StartsInSec(BotBurstOrders::PartyState const& party, BotBurstOrders::Track const& track, std::size_t window, uint32 now)
    {
        return BotBurstPlan::StartsInSec(track.Plan->Windows[window], track.Progress[window], AnchorsInSec(party, track, window, now), now);
    }

    /// Whether \a member is a damage dealer.
    bool Deals(Player const* member) { return !sBotRotationMgr->IsPartyHealer(member) && !sBotLfgMgr->IsPartyTank(member); }

    /// Whether \a member's \a step of a stand's window waits for the pack: a damage dealer's does. The raid haste has the lust lane's rule, and the steps of the
    /// tank and the healer carry the party while the pack closes on the tank.
    bool WaitsForPack(Player const* member, Action what) { return what != Action::RaidHaste && Deals(member); }

    Cover CoverOf(BotBurstPlan::Step const& step, Player* member);

    /// The creatures a \a window ahead opens on by the lust lane's reading of the fights: a boss and the pack carried into him, or the gather at whose
    /// stand the raid haste goes out. A later window of a boss counts him alone.
    uint32 OpensOn(BotInstanceController& controller, ObjectGuid group, BotBurstPlan::Window const& window)
    {
        auto const it = controller.ResourceBoard().Lust.Schedules.find(group);
        if (!(window.OpensBoss() || window.OpensOnHaste()) || it == controller.ResourceBoard().Lust.Schedules.end())
            return 1;
        bool const boss = window.At == BotBurstPlan::Anchor::Boss;
        uint32 creatures = 1;
        // The last gather that begins at or before the route pull holds it.
        for (BotLustSchedule::Fight const& fight : it->second.Ahead)
            if (fight.Boss == boss && (boss ? fight.Pull == window.AnchorId : fight.Pull <= window.AnchorId))
                creatures = std::max(1u, fight.Creatures);
        return creatures;
    }

    /// Whether \a bot fights the boss \a window counts from and the encounter's plan deals the party's cooldowns over that boss's raid damage
    /// (`bot_encounter_raid_cooldown`): the moment a log pressed one in its own, shorter or longer fight says nothing here.
    bool DealtByEncounter(Player const* bot, BotBurstPlan::Window const& window)
    {
        Creature* fought = nullptr;
        BotEncounter::Policy const* const policy = window.At == BotBurstPlan::Anchor::Boss ? BotEncounter::ActivePolicy(bot, &fought) : nullptr;
        return policy && !policy->RaidCooldowns.empty() && fought && fought->GetEntry() == window.AnchorId;
    }

    /// The ms until the next window's step that names the press for \a bot, when a use now would leave it without it there; nothing when it is free.
    std::optional<uint32> KeptForWindow(BotInstanceController& controller, BotBurstOrders::PartyState const& party, BotBurstOrders::Track const& track, Player const* bot, Action what,
        uint32 spell, uint32 now, BotBurstPlan::Config const& config = CONFIG, bool used = false)
    {
        uint32 const spec = SpecOf(bot);
        for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
        {
            BotBurstPlan::Window const& window = track.Plan->Windows[i];
            BotBurstPlan::Progress const& progress = track.Progress[i];
            if (progress.At != BotBurstPlan::Phase::Ahead && progress.At != BotBurstPlan::Phase::Anchored)
                continue;
            // A stand no fight ahead leads to, and whose gather is neither drawn nor fought now, lies behind the party.
            if (progress.At == BotBurstPlan::Phase::Ahead && !progress.Again && party.ProjectedMs && !track.AnchorInSec.count(uint32(i))
                && !(window.At == BotBurstPlan::Anchor::Stand && party.Gathering.count(window.AnchorId)))
                continue;
            for (BotBurstPlan::Step const& step : window.Steps)
                if (step.Spec == spec && step.What == what && (what != Action::Spell || step.Spell == spell) && !(progress.Stood && !WaitsForPack(bot, what)))
                {
                    if (what == Action::Spell && track.Plan == party.Of(Kind::Guard).Plan && CoverOf(step, const_cast<Player*>(bot)) == Cover::Party
                        && DealtByEncounter(bot, window))
                        break;
                    double const startsInSec = StartsInSec(party, track, i, now);
                    double soonestSec = startsInSec;
                    if (&config == &CONFIG && track.Plan == party.Of(Kind::Burst).Plan && what == Action::Spell && window.OpensBoss() && window.AnchorId != party.CarriedBoss
                        && progress.At == BotBurstPlan::Phase::Ahead && !progress.Again && Deals(bot))
                        soonestSec = std::max(0.0, startsInSec - BOSS_SOONER_SEC);
                    BotBurstPlan::Cooldown const current = CooldownOf(track, bot, what, spell);
                    BotBurstPlan::Cooldown const cooldown = used ? BotBurstPlan::BeforeUse(current) : current;
                    bool const sooner = &config == &CONFIG && what == Action::Spell && progress.At == BotBurstPlan::Phase::Ahead && !progress.Again && track.Larger.count(uint32(i));
                    // The stand of a larger gather, or of the one being drawn, takes every charge.
                    bool const whole = window.At == BotBurstPlan::Anchor::Stand && (sooner || (party.Pack.Fighting && !party.Pack.Stands && (party.Pack.Undrawn || party.Gathering.count(window.AnchorId))));
                    bool const forParty = &config == &CONFIG && what == Action::Spell && track.Plan == party.Of(Kind::Guard).Plan
                        && progress.At == BotBurstPlan::Phase::Ahead && !progress.Again && CoverOf(step, const_cast<Player*>(bot)) == Cover::Party;
                    if (!BotBurstPlan::Keeps(step, soonestSec, cooldown, forParty ? PARTY_CONFIG : sooner ? SOONER_CONFIG : config, whole))
                        break;      // back in time for this window: a later one may still need it
                    if (track.Plan == party.Of(Kind::Burst).Plan && what == Action::Spell && Deals(bot))
                        if (double const inSec = soonestSec + double(step.OffsetMs) / 1000.0; BotBurstPlan::GoesBeforeBoss(window, inSec, cooldown)
                            && BotBurstPlan::Outweighs(party.Pack.Fighting, OpensOn(controller, bot->GetGroup()->GetGUID(), window), inSec, cooldown.Sec))
                            return std::nullopt;
                    return uint32(startsInSec * 1000.0) + step.OffsetMs;
                }
        }
        return std::nullopt;
    }

    bool PlansPress(BotBurstPlan::Plan const& plan, uint32 spec, Action what, uint32 spell)
    {
        for (BotBurstPlan::Window const& window : plan.Windows)
            for (BotBurstPlan::Step const& step : window.Steps)
                if (step.Spec == spec && step.What == what && (what != Action::Spell || step.Spell == spell))
                    return true;
        return false;
    }

    /// The party \a group on \a controller while it follows a plan of \a kind, null without one.
    BotBurstOrders::PartyState* PartyOf(BotInstanceController& controller, ObjectGuid group, Kind kind)
    {
        auto const it = controller.ResourceBoard().Burst.Parties.find(group);
        if (it == controller.ResourceBoard().Burst.Parties.end())
            return nullptr;
        BotBurstOrders::Track const& track = it->second.Of(kind);
        return track.Plan && !track.Progress.empty() ? &it->second : nullptr;
    }

    BotControllerRef ControllerOf(Player const* bot)
    {
        return bot->GetGroup() && bot->GetMap() && bot->GetMap()->IsDungeon() && !bot->GetMap()->IsRaid() ? BotControllerRef::OfObject(bot) : BotControllerRef();
    }

    /// Whether \a bot would press \a what (\a spell) without the cooldown it goes with.
    bool WithoutPartner(Player const* bot, Action what, uint32 spell)
    {
        std::optional<BotBurstPlan::Partner> const partner = BotBurstPlan::PartnerOf(SpecOf(bot), what, spell);
        if (!partner || !bot->HasSpell(partner->Spell))
            return false;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(partner->Spell, DIFFICULTY_NONE);
        return info && BotBurstPlan::WaitsForPartner(*partner, bot->HasAura(partner->Spell), BotRotationDetail::ReadyInMs(bot, info));
    }

    void WindowRow(Kind kind, BotBurstOrders::PartyState const& party, BotBurstOrders::Track const& track, std::size_t index, Player const* tank, ObjectGuid group, char const* result, uint32 now)
    {
        BotBurstPlan::Window const& window = track.Plan->Windows[index];
        BotBurstPlan::Progress const& progress = track.Progress[index];
        BotEvent("Group", "controller", kind == Kind::Guard ? "guard_window" : "burst_window").Bot(tank).By("framework").UInt("party", group.GetCounter()).Str("result", result)
            .UInt("window", window.Number).Str("anchor", BotBurstPlan::AnchorName(window.At)).UInt("anchor_id", window.AnchorId)
            .Real("anchor_s", window.AnchorMs / 1000.0).Real("lead_s", window.LeadMs / 1000.0).UInt("opening", progress.Openings).Bool("early", progress.Early)
            .Str("pack", BotBurstPlan::PackName(BotBurstPlan::Gathers(party.Pack, CONFIG))).Bool("stands", party.Pack.Stands).UInt("at_tank", party.Pack.At)
            .UInt("fighting", party.Pack.Fighting).UInt("undrawn", party.Pack.Undrawn).UInt("most", party.Pack.Most).Real("pack_hp", party.Pack.Health).UInt("stood_ms", party.Pack.StoodMs).Real("wait_s", party.Pack.WaitSec).Bool("boss", party.Pack.Boss)
            .Int("late_ms", progress.StartMs ? BotOrder::Diff(now, progress.StartMs) : 0).Emit();
    }

    /// The member that carries out \a step: the one of its specialization, for the raid haste else anyone who has one.
    Player* ExecutorOf(BotBurstPlan::Step const& step, std::vector<Player*> const& members, std::set<ObjectGuid> const& taken)
    {
        for (Player* const member : members)
            if (SpecOf(member) == step.Spec && !taken.count(member->GetGUID()) && sBotMgr->IsBotLoggedIn(member->GetGUID()))
                return member;
        if (step.What == Action::RaidHaste)
            for (Player* const member : members)
                if (std::any_of(std::begin(HASTE_CASTS), std::end(HASTE_CASTS), [member](uint32 spell) { return member->HasSpell(spell); }))
                    return member;
        return nullptr;
    }

    /// Whom \a step, a guard step of \a member, covers.
    Cover CoverOf(BotBurstPlan::Step const& step, Player* member)
    {
        if (step.TargetSpec)
            return Cover::Member;
        std::vector<std::tuple<uint32, uint32, uint32>> spells;
        if (step.What == Action::Spell)
            sBotRotationMgr->RaidCooldownsOf(member, spells);
        return std::any_of(spells.begin(), spells.end(), [&](auto const& one) { return std::get<0>(one) == step.Spell; }) ? Cover::Party : Cover::Self;
    }

    void IssueStep(BotOrder::Board& board, Kind kind, BotBurstPlan::Window const& window, BotBurstPlan::Step const& step, Player* member,
        std::vector<Player*> const& members, ObjectGuid group, uint32 startMs, bool again, uint32 now, std::optional<uint32> packOffsetMs = std::nullopt)
    {
        Order order;
        order.Kind = KindOf(kind);
        if (kind == Kind::Guard)
        {
            order.Burst.For = uint8(CoverOf(step, member));
            if (Cover(order.Burst.For) == Cover::Party && DealtByEncounter(member, window))
                return;
            if (step.TargetSpec)
            {
                auto const target = std::find_if(members.begin(), members.end(), [&](Player const* one) { return one != member && SpecOf(one) == step.TargetSpec; });
                if (target == members.end())
                    return;
                order.Target = (*target)->GetGUID();
            }
        }
        order.Bot = member->GetGUID();
        order.BotName = member->GetName();
        order.Party = group;
        order.Spell = step.What == Action::Spell ? step.Spell : 0;
        order.IssuedMs = now;
        order.Burst.Window = window.Number;
        order.Burst.Step = step.Number;
        order.Burst.Action = uint8(step.What);
        order.Burst.OffsetMs = step.OffsetMs;
        order.Burst.StartMs = startMs;
        order.Burst.FireAtMs = startMs + step.OffsetMs;
        // A step before the gathered pack goes out with it.
        if (kind == Kind::Burst && BotOrder::After(now, order.Burst.FireAtMs))
            order.Burst.FireAtMs = now;
        order.Burst.PlannedMs = order.Burst.FireAtMs;
        if (uint32 const atMs = startMs + packOffsetMs.value_or(step.OffsetMs); BotOrder::After(order.Burst.FireAtMs, atMs))
            order.Burst.FireAtMs = BotOrder::After(now, atMs) ? now : atMs;
        order.Burst.DeadlineMs = BotBurstPlan::DeadlineOf(Action(order.Burst.Action), order.Burst.PlannedMs, 0, CONFIG);
        order.Burst.Again = again;
        board.Issue(std::move(order), now);
    }

    void Close(BotOrder::Board& board, uint64 id, OrderState state, Reason why, uint32 now)
    {
        if (Order* const order = board.Find(id))
            board.SetState(*order, state, why, now);
    }

    /// Ends the unfired orders of \a group \a pick is true for.
    template <typename Pick>
    void CancelOrders(BotOrder::Board& board, Kind kind, ObjectGuid group, Pick pick, uint32 now)
    {
        std::vector<uint64> ids;
        for (Order const& order : board.Of(KindOf(kind)))
            if (order.Party == group && BotOrder::IsUnfired(order.State) && pick(order))
                ids.push_back(order.Id);
        for (uint64 const id : ids)
            Close(board, id, OrderState::Cancelled, Reason::WindowClosed, now);
    }

    /// What keeps \a member from the order's press for good, or None: the spell or item it does not have, a cooldown that outlasts the tries.
    Reason Impossible(BotBurstOrders::Track const& track, Player const* member, Order const& order, uint32 now)
    {
        Action const what = Action(order.Burst.Action);
        double const leftSec = std::max<int64>(0, BotOrder::Diff(order.Burst.DeadlineMs, now)) / 1000.0;
        if (what == Action::Spell)
        {
            if (!member->HasSpell(order.Spell))
                return Reason::NotKnown;
            BotBurstPlan::Cooldown const cooldown = CooldownOf(track, member, what, order.Spell);
            return !cooldown.Ready && cooldown.NextSec > leftSec ? Reason::Cooldown : Reason::None;
        }
        if (what == Action::Trinket)
        {
            std::optional<std::pair<double, double>> const trinket = TrinketOf(member);
            return !trinket ? Reason::NotKnown : trinket->first > leftSec ? Reason::Cooldown : Reason::None;
        }
        if (what == Action::RaidHaste && HasAny(member, HASTE_EXHAUSTION))
            return Reason::Sated;
        return Reason::None;
    }

    /// Whether an enemy the party fights is in the reach of \a member's strikes.
    bool InReach(BotInstanceController& controller, Map* map, Player* member, ObjectGuid group)
    {
        auto const schedule = controller.ResourceBoard().Lust.Schedules.find(group);
        if (schedule == controller.ResourceBoard().Lust.Schedules.end())
            return false;
        bool const ranged = BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Ranged;
        return std::any_of(schedule->second.Fighting.begin(), schedule->second.Fighting.end(), [&](ObjectGuid const& guid)
        {
            Creature const* const creature = map->GetCreature(guid);
            return creature && creature->IsAlive() && (ranged ? member->IsWithinDistInMap(creature, RANGED_REACH_YD) : member->IsWithinMeleeRange(creature));
        });
    }

    bool AtStand(BotBurstPlan::Plan const& plan, uint32 window)
    {
        return std::any_of(plan.Windows.begin(), plan.Windows.end(), [window](BotBurstPlan::Window const& one)
            { return one.Number == window && one.At == BotBurstPlan::Anchor::Stand; });
    }

    /// Whether \a member's strikes reach what its step of \a window is for: a damage dealer's at a stand the pack at the tank, any other an enemy in the fight.
    bool Reaches(BotInstanceController& controller, BotBurstOrders::PartyState const& party, Map* map, Player* member, ObjectGuid group, uint32 window)
    {
        if (!Deals(member) || !AtStand(*party.Of(Kind::Burst).Plan, window))
            return InReach(controller, map, member, group);
        bool const ranged = BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Ranged;
        return std::any_of(party.AtPack.begin(), party.AtPack.end(), [&](ObjectGuid const& guid)
        {
            Creature const* const creature = map->GetCreature(guid);
            return creature && creature->IsAlive() && (ranged ? member->IsWithinDistInMap(creature, RANGED_REACH_YD) : member->IsWithinMeleeRange(creature));
        });
    }

    /// Why \a member's order ran out.
    Reason RanOut(BotInstanceController& controller, BotBurstOrders::PartyState const& party, Map* map, Player* member, Order const& order)
    {
        if (!member->IsAlive())
            return Reason::Dead;
        if (member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        if (order.Kind == OrderKind::Guard)
            return Reason::Deadline;
        if (!Reaches(controller, party, map, member, order.Party, order.Burst.Window))
            return Reason::Range;
        return order.Burst.Held == "combo_points" ? Reason::Resource : Action(order.Burst.Action) == Action::DamagePotion ? Reason::Cooldown : Reason::Deadline;
    }

    /// Gives each guard step whose member is dead, or without its spell for a while, to another member with one of the same kind.
    void HandOver(BotInstanceController& controller, BotOrder::Board& board, BotBurstOrders::PartyState const& party, Map* map, std::vector<Player*> const& members, ObjectGuid group, uint32 now)
    {
        BotBurstOrders::Track const& track = party.Of(Kind::Guard);
        std::vector<Order> given;
        for (Order const& order : board.Of(OrderKind::Guard))
        {
            Cover const cover = Cover(order.Burst.For);
            if (order.Party != group || cover == Cover::Self || !BotOrder::IsUnfired(order.State) || BotOrder::After(order.Burst.FireAtMs, now))
                continue;
            Player const* const member = ObjectAccessor::GetPlayer(map, order.Bot);
            Reason why = Reason::None;
            if (!member)
                why = Reason::TargetGone;
            else if (!member->IsAlive())
                why = Reason::Dead;
            else if (!member->HasSpell(order.Spell))
                why = Reason::NotKnown;
            else if (BotBurstPlan::Cooldown const cooldown = CooldownOf(track, member, Action::Spell, order.Spell); !cooldown.Ready && cooldown.NextSec * 1000.0 > HAND_OVER_MS)
                why = Reason::Cooldown;
            if (why == Reason::None)
                continue;
            std::vector<BotBurstPlan::StandIn> others;
            std::vector<uint32> spells;
            std::vector<Player*> owners;
            for (Player* const one : members)
            {
                std::vector<std::tuple<uint32, uint32, uint32>> own;
                if (cover == Cover::Member)
                    sBotRotationMgr->ExternalsOf(one, own);
                else
                    sBotRotationMgr->RaidCooldownsOf(one, own);
                for (auto const& [spell, recoveryMs, readyInMs] : own)
                {
                    BotBurstPlan::StandIn other;
                    other.Able = one->IsAlive() && one->GetGUID() != order.Bot && one->GetGUID() != order.Target && sBotMgr->IsBotLoggedIn(one->GetGUID())
                        && std::none_of(given.begin(), given.end(), [&](Order const& taken) { return taken.Bot == one->GetGUID() && taken.Spell == spell; });
                    for (Order const& has : board.Of(OrderKind::Guard))
                        if (has.Bot == one->GetGUID() && has.Spell == spell && BotOrder::IsUnfired(has.State))
                            other.Able = false;
                    other.ReadyInMs = readyInMs;
                    other.RecoveryMs = recoveryMs;
                    other.Kept = KeptForWindow(controller, party, track, one, Action::Spell, spell, now).has_value();
                    others.push_back(other);
                    spells.push_back(spell);
                    owners.push_back(one);
                }
            }
            std::optional<std::size_t> const best = BotBurstPlan::StandInOf(cover, others, HAND_OVER_MS);
            if (!best)
                continue;
            Order next = order;
            next.Id = 0;
            next.Bot = owners[*best]->GetGUID();
            next.BotName = owners[*best]->GetName();
            next.Spell = spells[*best];
            next.State = OrderState::Issued;
            next.Why = why;
            next.IssuedMs = now;
            next.Replaces = order.Id;
            next.Attempt = uint8(order.Attempt + 1);
            next.Burst.Held.clear();
            given.push_back(std::move(next));
        }
        for (Order& order : given)
        {
            Close(board, order.Replaces, OrderState::Refused, std::exchange(order.Why, Reason::None), now);
            board.Issue(std::move(order), now);
        }
    }

    void Sweep(BotInstanceController& controller, BotOrder::Board& board, Kind kind, BotBurstOrders::PartyState const& party, BotBurstOrders::Track& track, Map* map, ObjectGuid group, uint32 now)
    {
        struct Result { uint64 Id; OrderState State; Reason Why; };
        std::vector<Result> results;
        std::map<ObjectGuid, std::pair<bool, uint32>> before;       // the member's spells before: one still open, else when the last one closed
        std::vector<std::pair<uint64, uint32>> deadlines;
        std::vector<Order const*> orders;
        for (Order const& order : board.Of(KindOf(kind)))
            if (order.Party == group)
                orders.push_back(&order);
        std::stable_sort(orders.begin(), orders.end(), [](Order const* a, Order const* b) { return BotOrder::After(b->Burst.FireAtMs, a->Burst.FireAtMs); });
        for (Order const* const order : orders)
        {
            // A guard step waits for no other: each is off its own cooldown and answers its own blow.
            bool waits = false;
            uint32 freeMs = 0;
            if (kind == Kind::Burst)
                std::tie(waits, freeMs) = before[order->Bot];
            bool const unfired = BotOrder::IsUnfired(order->State);
            bool stays = unfired;
            if (unfired)
            {
                Player* const member = ObjectAccessor::GetPlayer(map, order->Bot);
                Action const what = Action(order->Burst.Action);
                uint32 const deadline = BotBurstPlan::DeadlineOf(what, order->Burst.PlannedMs, freeMs, CONFIG);
                if (deadline != order->Burst.DeadlineMs)
                    deadlines.emplace_back(order->Id, deadline);
                std::optional<Result> result;
                if (!member)
                    result = Result{ order->Id, OrderState::Cancelled, Reason::TargetGone };
                else if (what == Action::RaidHaste && HasAny(member, HASTE_AURAS))
                    result = Result{ order->Id, OrderState::Fired, Reason::None };
                else if (Reason const never = Impossible(track, member, *order, now); never != Reason::None && !BotOrder::After(order->Burst.FireAtMs, now))
                    result = Result{ order->Id, OrderState::Refused, never };
                else if ((!waits || what == Action::RaidHaste) && BotOrder::After(now, deadline))
                    result = Result{ order->Id, OrderState::Expired, RanOut(controller, party, map, member, *order) };
                if (result)
                {
                    if (kind == Kind::Burst && result->State == OrderState::Expired && (result->Why == Reason::Dead || result->Why == Reason::Range))
                        track.Missed[{ order->Bot, { order->Burst.Window, order->Burst.Step } }] = result->Why == Reason::Range;
                    results.push_back(*result);
                    stays = false;
                }
            }
            if (Action(order->Burst.Action) == Action::Spell)
            {
                before[order->Bot] = { waits || stays, stays ? 0 : unfired ? now : order->StateMs };
            }
        }
        for (auto const& [id, deadline] : deadlines)
            if (Order* const order = board.Find(id))
                order->Burst.DeadlineMs = deadline;
        for (Result const& result : results)
        {
            if (result.State == OrderState::Fired)
                if (Order* const order = board.Find(result.Id))
                    order->Burst.FiredMs = now;
            Close(board, result.Id, result.State, result.Why, now);
        }
        board.EraseIf([&](Order const& order)
        {
            return order.Kind == KindOf(kind) && order.Party == group && !BotOrder::IsUnfired(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
        });
    }

    /// The orders of the steps members lost: of a member on its way, as it reaches the fight while the window is open; of a dead one, at a
    /// stand no window opens at (\a stand). What a window ahead needs stays with it.
    void OrderMissed(BotInstanceController& controller, BotOrder::Board& board, BotBurstOrders::PartyState& party, Map* map,
        std::vector<Player*> const& members, ObjectGuid group, bool stand, uint32 now)
    {
        BotBurstOrders::Track& track = party.Of(Kind::Burst);
        std::erase_if(track.Missed, [&](auto const& missed)
        {
            auto const& [bot, place] = missed.first;
            bool const away = missed.second;
            std::size_t index = 0;
            while (index < track.Plan->Windows.size() && track.Plan->Windows[index].Number != place.first)
                ++index;
            Player* const member = ObjectAccessor::GetPlayer(map, bot);
            if (!member || index == track.Plan->Windows.size() || (away && track.Progress[index].At != BotBurstPlan::Phase::Open))
                return true;
            if (away ? !member->IsAlive() || !Reaches(controller, party, map, member, group, place.first) : !stand)
                return false;
            BotBurstPlan::Window const& window = track.Plan->Windows[index];
            auto const step = std::find_if(window.Steps.begin(), window.Steps.end(), [&](auto const& one) { return one.Spec == SpecOf(member) && one.Number == place.second; });
            if (step != window.Steps.end() && member->IsAlive()
                && !KeptForWindow(controller, party, track, member, step->What, step->Spell, now, away ? LATE_CONFIG : CONFIG))
                IssueStep(board, Kind::Burst, window, *step, member, members, group, now - step->OffsetMs, true, now);
            return true;
        });
    }

    /// When \a tank, on its way to the boss \a entry, strikes its first blow; nothing while it does not walk to him.
    std::optional<uint32> BlowMs(Player const* tank, uint32 entry, uint32 now)
    {
        Creature* const boss = tank->isMoving() && tank->IsAlive() ? tank->FindNearestCreature(entry, BOSS_WAY_YD) : nullptr;
        if (!boss || boss->IsInCombat() || !tank->HasInArc(float(M_PI) / 2.0f, boss))
            return std::nullopt;
        float const yd = std::max(0.0f, tank->GetExactDist2d(boss) - boss->GetCombatReach() - tank->GetCombatReach());
        return now + uint32(yd / std::max(1.0f, tank->GetSpeed(tank->IsWalking() ? MOVE_WALK : MOVE_RUN)) * 1000.0f);
    }

    /// The projected time of the anchor of each of \a track's windows that start before it.
    std::map<std::size_t, uint32> Coming(BotInstanceController& controller, BotBurstOrders::Track const& track, BotInstanceController::Run const& run,
        Player* tank, uint32 now)
    {
        std::map<std::size_t, uint32> coming;
        // The route pulls of the gather the tank draws now.
        std::set<uint32> gather;
        if (run.Chain.ChainId && run.Chain.ChainGathering && !run.Chain.StandAtMs)
            for (BotDungeonRoute::Pull const& pull : run.PullRoute.Route->Pulls)
                if (std::any_of(pull.Spawns.begin(), pull.Spawns.end(), [&](uint64 spawn)
                    { return BotPullChainOrders::PullChainOf(run.MapId, run.PullRoute.RouteId, spawn) == run.Chain.ChainId; }))
                    gather.insert(pull.Number);
        std::map<uint32, std::optional<uint32>> bosses;
        std::optional<uint32> standMs;
        BotRoutePhase::PartyState const* const phase = BotRoutePhase::Of(controller, run.Group);
        for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
        {
            BotBurstPlan::Window const& window = track.Plan->Windows[i];
            BotBurstPlan::Progress const& progress = track.Progress[i];
            if (window.AnchorMs >= 0 || (progress.At != BotBurstPlan::Phase::Ahead && !(progress.At == BotBurstPlan::Phase::Open && progress.Early)))
                continue;
            if (window.At == BotBurstPlan::Anchor::Boss)
            {
                if (run.Walk.GuideKilled.count(window.AnchorId))
                    continue;
                auto const [boss, added] = bosses.try_emplace(window.AnchorId);
                std::optional<uint32>& blowMs = boss->second;
                if (added)
                    blowMs = BlowMs(tank, window.AnchorId, now);
                if (blowMs)
                    coming[i] = *blowMs;
            }
            else if (gather.count(window.AnchorId))
            {
                // The window's route pull is the one the log fights at that moment of the draw: before the tank goes for it the window lies ahead.
                if (phase && !phase->Drawn.count(window.AnchorId))
                    continue;
                if (!standMs)
                    standMs = now + uint32(std::max(0.0f, BotPullApproachOrders::PullerStandSec(tank, run)) * 1000.0f);
                coming[i] = *standMs;
            }
        }
        return coming;
    }

    void PlanTrack(BotInstanceController& controller, Kind kind, BotBurstOrders::PartyState& party, Map* map, std::vector<Player*> const& members,
        Player* tank, BotInstanceController::Run const& run, BotBurstPlan::Facts facts, uint32 now)
    {
        ObjectGuid const guid = run.Group;
        BotBurstOrders::Track& track = party.Of(kind);
        BotBurstPlan::Plan const& plan = *track.Plan;
        BotOrder::Board& board = controller.OrderBoard();
        facts.WaitsForPack = kind == Kind::Burst;
        if (kind == Kind::Guard && !facts.Wiped)
            facts.Coming = Coming(controller, track, run, tank, now);
        bool opened = false;
        for (BotBurstPlan::Change const& change : BotBurstPlan::Advance(plan, track.Progress, facts, CONFIG))
        {
            BotBurstPlan::Window const& window = plan.Windows[change.Window];
            BotBurstPlan::Progress const& progress = track.Progress[change.Window];
            if (change.What == BotBurstPlan::Event::Moved || change.What == BotBurstPlan::Event::Reached)
            {
                std::vector<uint64> ids;
                for (Order const& order : board.Of(KindOf(kind)))
                    if (order.Party == guid && order.Burst.Window == window.Number && BotOrder::IsUnfired(order.State))
                        ids.push_back(order.Id);
                for (uint64 const id : ids)
                {
                    Order* const order = board.Find(id);
                    order->Burst.StartMs = progress.StartMs;
                    order->Burst.FireAtMs = progress.StartMs + order->Burst.OffsetMs;
                    order->Burst.PlannedMs = order->Burst.FireAtMs;
                    order->Burst.DeadlineMs = BotBurstPlan::DeadlineOf(Action(order->Burst.Action), order->Burst.PlannedMs, 0, CONFIG);
                }
                if (change.What == BotBurstPlan::Event::Moved)
                    continue;
            }
            WindowRow(kind, party, track, change.Window, tank, guid, BotBurstPlan::EventName(change.What), now);
            if (change.What == BotBurstPlan::Event::Reached)
                continue;
            bool const stood = change.What == BotBurstPlan::Event::Stood;
            if (change.What != BotBurstPlan::Event::Opened && !stood)
            {
                CancelOrders(board, kind, guid, [&](Order const& order) { return order.Burst.Window == window.Number; }, now);
                continue;
            }
            // Before the pack is gathered what does not wait for it goes out, and with it the rest.
            bool const waits = facts.WaitsForPack && window.At == BotBurstPlan::Anchor::Stand;
            auto const goesNow = [&](BotBurstPlan::Step const& step, Player const* member)
                { return !waits || stood != WaitsForPack(member, step.What); };
            opened = opened || !stood;
            std::erase_if(track.Missed, [&](auto const& missed)
            {
                Player const* const member = ObjectAccessor::GetPlayer(map, missed.first.first);
                auto const of = std::find_if(plan.Windows.begin(), plan.Windows.end(), [&](auto const& one) { return one.Number == missed.first.second.first; });
                if (!missed.second || !member || of == plan.Windows.end())
                    return true;
                auto const lost = std::find_if(of->Steps.begin(), of->Steps.end(), [&](auto const& one) { return one.Spec == SpecOf(member) && one.Number == missed.first.second.second; });
                return lost == of->Steps.end() || std::any_of(window.Steps.begin(), window.Steps.end(), [&](BotBurstPlan::Step const& step)
                    { return step.Spec == lost->Spec && step.What == lost->What && step.Spell == lost->Spell; });
            });
            // What the window before still has out goes on by its own times, except a press this one names again.
            if (kind == Kind::Burst)
                CancelOrders(board, kind, guid, [&](Order const& order)
                {
                    Player const* const member = ObjectAccessor::GetPlayer(map, order.Bot);
                    return !member || std::any_of(window.Steps.begin(), window.Steps.end(), [&](BotBurstPlan::Step const& step)
                        { return goesNow(step, member) && step.Spec == SpecOf(member) && step.What == Action(order.Burst.Action) && step.Spell == order.Spell; });
                }, now);
            std::map<std::pair<uint32, uint32>, std::set<ObjectGuid>> taken;
            // The damage dealers' cooldowns begin with the gathered pack, each member's by its own first. A boss's first window has waited for the
            // pack carried to him before it opened, so the logged members' wait for theirs is not waited again.
            std::map<uint32, std::map<uint32, uint32>> moments;
            if (facts.WaitsForPack && window.OpensOnPack() && !stood)
                for (Player const* const member : members)
                    if (Deals(member))
                        moments.try_emplace(SpecOf(member), BotBurstPlan::PackMoments(window, SpecOf(member), uint32(std::max<int64>(0, BotOrder::Diff(now, change.StartMs))), CONFIG));
            for (std::size_t copy = 0; copy < members.size(); ++copy)
                for (BotBurstPlan::Step const& step : window.Steps)
                {
                    std::set<ObjectGuid>& by = taken[{ step.Spec, step.Number }];
                    if (step.What == Action::RaidHaste && !by.empty())
                        continue;
                    if (Player* const member = ExecutorOf(step, members, by); member && goesNow(step, member))
                    {
                        by.insert(member->GetGUID());
                        std::optional<uint32> packOffsetMs;
                        if (auto const own = moments.find(step.Spec); own != moments.end() && Deals(member))
                            if (auto const at = own->second.find(step.Number); at != own->second.end())
                                packOffsetMs = at->second;
                        IssueStep(board, kind, window, step, member, members, guid, change.StartMs, progress.Openings > 1, now, packOffsetMs);
                    }
                }
        }
        if (kind == Kind::Guard)
            HandOver(controller, board, party, map, members, guid, now);
        else
        {
            bool stand = false;
            if (opened)
                track.MissedStandMs = now;
            else if (!party.Stands.empty() && facts.Gathered)
            {
                uint32 const standMs = std::max_element(party.Stands.begin(), party.Stands.end(), [](auto const& a, auto const& b) { return BotOrder::After(b.second, a.second); })->second;
                stand = !track.MissedStandMs || BotOrder::After(standMs, track.MissedStandMs);
                if (stand)
                    track.MissedStandMs = standMs;
            }
            OrderMissed(controller, board, party, map, members, guid, stand, now);
        }
        Sweep(controller, board, kind, party, track, map, guid, now);
    }

    void PlanParty(BotInstanceController& controller, Map* map, Group* group, BotInstanceController::Run const& run, uint32 now)
    {
        ObjectGuid const guid = group->GetGUID();
        std::map<ObjectGuid, BotBurstOrders::PartyState>& parties = controller.ResourceBoard().Burst.Parties;
        std::array<std::shared_ptr<BotBurstPlan::Plan const>, BotBurstPlan::KINDS> plans;
        if (run.PullRoute.Route && run.PullRoute.KeyLevel)
            for (Kind const kind : BOTH)
                plans[std::size_t(kind)] = PlanOf(kind, run.MapId, run.PullRoute.RouteId);
        if (std::none_of(plans.begin(), plans.end(), [](auto const& plan) { return plan != nullptr; }))
        {
            parties.erase(guid);
            return;
        }
        BotBurstOrders::PartyState& party = parties[guid];
        if (party.MapId != run.MapId || party.RouteId != run.PullRoute.RouteId
            || std::any_of(std::begin(BOTH), std::end(BOTH), [&](Kind kind) { return party.Of(kind).Plan != plans[std::size_t(kind)]; }))
        {
            party = BotBurstOrders::PartyState();
            party.MapId = run.MapId;
            party.RouteId = run.PullRoute.RouteId;
            for (Kind const kind : BOTH)
                party.Of(kind).Plan = plans[std::size_t(kind)];
        }

        std::vector<Player*> const members = MembersOn(group, map);
        Player* tank = ObjectAccessor::GetPlayer(map, run.Tank);
        if (members.empty())
            return;
        if (!tank)
            tank = members.front();
        for (BotBurstOrders::Track& track : party.Tracks)
            if (track.Plan)
            {
                track.Progress.resize(track.Plan->Windows.size());
                WatchRecoveries(track, members, now);
            }
        ReadFight(controller, party, map, group, run, now);
        ReadAhead(controller, party, guid, run);

        BotBurstPlan::Facts facts;
        facts.NowMs = now;
        facts.Fighting = party.FightMs && getMSTimeDiff(party.FightMs, now) < CONFIG.GapMs;
        facts.Stands = party.Stands;
        facts.Parts = party.Parts;
        facts.Bosses = party.Bosses;
        facts.Killed = run.Walk.GuideKilled;
        bool const wiped = run.Wipe || std::none_of(members.begin(), members.end(), [](Player const* member) { return member->IsAlive(); });
        facts.Wiped = wiped && !party.Wiped;
        party.Wiped = wiped;
        if (wiped)
        {
            party.FightMs = 0;
            party.Stands.clear();
            party.Parts.clear();
            party.Fighting.clear();
            party.Gathering.clear();
            party.Bosses.clear();
            party.Pack = {};
            party.PackStandMs = 0;
            party.PackStoodMs = 0;
            party.PackCame.clear();
            party.AtPack.clear();
            if (!facts.Wiped)
                return;
        }
        facts.Gathered = BotBurstPlan::Gathers(party.Pack, CONFIG) == BotBurstPlan::PackIs::Gathered;
        facts.Remains = BotBurstPlan::Remains(party.Pack, CONFIG);
        facts.BossPackAway = BotBurstPlan::BossPackAway(party.Pack, CONFIG);
        for (Kind const kind : BOTH)
            if (party.Of(kind).Plan)
                PlanTrack(controller, kind, party, map, members, tank, run, facts, now);
    }

    /// Whether \a spell is a heal to full, or a healer's heal that is back within a minute: it goes to the member that needs it when it does, never
    /// by the second of a logged run.
    bool HealsByNeed(uint32 spec, uint32 spell)
    {
        ChrSpecializationEntry const* const entry = sChrSpecializationStore.LookupEntry(spec);
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (info && info->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH))
            return true;
        if (!entry || entry->GetRole() != ChrSpecializationRole::Healer || !info || !BotRotationDetail::IsDirectHealingSpell(info))
            return false;
        SpellCategoryEntry const* const charges = info->ChargeCategoryId ? sSpellCategoryStore.LookupEntry(info->ChargeCategoryId) : nullptr;
        return std::max({ info->RecoveryTime, info->CategoryRecoveryTime, uint32(charges ? charges->ChargeRecoveryTime : 0) }) <= 60000;
    }

    /// Whether \a step of a stand's window waits for the pack, by its specialization (`WaitsForPack` of the member that presses it).
    bool StepWaitsForPack(BotBurstPlan::Step const& step)
    {
        ChrSpecializationEntry const* const entry = sChrSpecializationStore.LookupEntry(step.Spec);
        return step.What != Action::RaidHaste && entry && entry->GetRole() == ChrSpecializationRole::Dps;
    }

    /// Whether a Shadow Priest's rotation presses \a step: Power Infusion on itself, the trinket and the potion all go with its Voidform.
    bool GoesWithVoidform(BotBurstPlan::Step const& step)
    {
        constexpr uint32 SPELL_POWER_INFUSION = 10060;
        return step.Spec == uint32(ChrSpecialization::PriestShadow)
            && (step.What == Action::Trinket || step.What == Action::DamagePotion || (step.What == Action::Spell && step.Spell == SPELL_POWER_INFUSION));
    }

    /// The rows of one plan table. The two share every column but the anchor's offset (seconds, or milliseconds that may be negative) and the
    /// guard's target.
    std::map<std::pair<uint32, uint32>, BotBurstPlan::Plan> ReadPlans(Kind kind, uint32& rows)
    {
        std::map<std::pair<uint32, uint32>, BotBurstPlan::Plan> fresh;
        bool const guard = kind == Kind::Guard;
        PreparedQueryResult const result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(guard ? CHAR_SEL_BOT_DUNGEON_GUARD : CHAR_SEL_BOT_DUNGEON_BURST));
        if (!result)
            return fresh;
        do
        {
            Field* const fields = result->Fetch();
            BotBurstPlan::Plan& plan = fresh[{ fields[0].GetUInt32(), fields[1].GetUInt32() }];
            uint32 const number = fields[2].GetUInt32();
            if (plan.Windows.empty() || plan.Windows.back().Number != number)
            {
                BotBurstPlan::Window window;
                window.Number = number;
                window.At = BotBurstPlan::Anchor(fields[3].GetUInt8());
                window.AnchorId = fields[4].GetUInt32();
                window.AnchorMs = guard ? fields[5].GetInt32() : int32(fields[5].GetUInt32() * 1000);
                plan.Windows.push_back(std::move(window));
            }
            BotBurstPlan::Step step;
            step.Spec = fields[6].GetUInt32();
            step.Number = fields[7].GetUInt32();
            uint8 const action = fields[8].GetUInt8();
            step.What = !guard ? Action(std::min<uint8>(action, uint8(Action::RaidHaste)))
                : action == 1 ? Action::HealthPotion : action == 2 ? Action::Healthstone : Action::Spell;
            step.Spell = fields[9].GetUInt32();
            step.OffsetMs = fields[10].GetUInt32();
            step.TargetSpec = guard ? fields[11].GetUInt32() : 0;
            if (guard && step.What == Action::Spell && HealsByNeed(step.Spec, step.Spell))
                continue;
            if (BotBurstPlan::GoesOnCooldown(step.Spec, step.What, step.Spell) || GoesWithVoidform(step))
            {
                if (step.What == Action::Spell)
                    plan.OnCooldown.emplace(step.Spec, step.Spell);
                continue;
            }
            plan.Windows.back().Steps.push_back(step);
            ++rows;
        } while (result->NextRow());
        return fresh;
    }

    Action ActionOf(Order const& order) { return Action(order.Burst.Action); }
}

void BotBurstOrders::Load(bool reload)
{
    for (Kind const kind : BOTH)
    {
        uint32 rows = 0;
        PlanMap plans;
        std::size_t windows = 0;
        for (auto& [key, plan] : ReadPlans(kind, rows))
        {
            windows += plan.Windows.size();
            if (kind == Kind::Burst)
            {
                BotBurstPlan::LayOpenings(plan, StepWaitsForPack, CONFIG);
                BotBurstPlan::SetLeads(plan, StepWaitsForPack, CONFIG);
            }
            plans.emplace(key, std::make_shared<BotBurstPlan::Plan const>(std::move(plan)));
        }
        std::size_t const routes = plans.size();
        {
            std::unique_lock<std::shared_mutex> const guard(PlansLock);
            Plans[std::size_t(kind)].swap(plans);
        }
        BotEvent("Debug", "startup", kind == Kind::Guard ? "guard_plans" : "burst_plans").Str("phase", reload ? "reload" : "startup").UInt("steps", rows)
            .UInt("windows", windows).UInt("routes", routes).By(reload ? "gm" : "framework").Emit();
    }
}

void BotBurstOrders::Plan(BotInstanceController& controller, Map* map)
{
    if (!map->IsDungeon() || map->IsRaid())
        return;
    uint32 const now = getMSTime();
    for (ObjectGuid const& guid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(guid);
        BotInstanceController::Run const* const run = controller.FindRun(guid);
        if (group && run && run->MapId == map->GetId() && !run->Ending)
            PlanParty(controller, map, group, *run, now);
    }
}

std::optional<bool> BotBurstOrders::HasteDue(BotInstanceController& controller, ObjectGuid group)
{
    PartyState const* const party = PartyOf(controller, group, Kind::Burst);
    if (!party || !party->Of(Kind::Burst).Plan->HasAction(Action::RaidHaste))
        return std::nullopt;
    uint32 const now = getMSTime();
    for (Order const& order : controller.OrderBoard().Of(OrderKind::Burst))
        if (order.Party == group && ActionOf(order) == Action::RaidHaste && BotOrder::IsUnfired(order.State) && !BotOrder::After(order.Burst.FireAtMs, now))
            return true;
    return false;
}

namespace
{
    /// The ms until \a bot's next planned press of \a what in its plan of \a kind while a use now would not be back for it, or that press is
    /// its order's to make; nothing when the press is free. \a named: whether the plan names it for the bot's specialization at all.
    /// \a used: the press was just made, and the question is whether it was kept until then.
    std::optional<uint32> KeptMs(BotInstanceController& controller, Player const* bot, Kind kind, Action what, uint32 spell, bool& named, bool used = false)
    {
        named = false;
        if (!bot->GetGroup())
            return std::nullopt;
        BotBurstOrders::PartyState const* const party = PartyOf(controller, bot->GetGroup()->GetGUID(), kind);
        if (!party)
            return std::nullopt;
        BotBurstOrders::Track const& track = party->Of(kind);
        uint32 const now = getMSTime();
        for (Order const& order : controller.OrderBoard().Of(KindOf(kind)))
            if (order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && ActionOf(order) == what && (what != Action::Spell || order.Spell == spell))
            {
                named = true;
                int64 const inMs = BotOrder::Diff(order.Burst.FireAtMs, now);
                BotBurstPlan::Cooldown const cooldown = CooldownOf(track, bot, what, spell);
                if (inMs <= int64(CONFIG.EarlyMs) || !BotBurstPlan::BackAfterUse(used ? BotBurstPlan::BeforeUse(cooldown) : cooldown, inMs / 1000.0, CONFIG))
                    return uint32(std::max<int64>(0, inMs));
                return std::nullopt;
            }
        named = PlansPress(*track.Plan, SpecOf(bot), what, spell);
        return named ? KeptForWindow(controller, *party, track, bot, what, spell, now, CONFIG, used) : std::nullopt;
    }
}

std::optional<uint32> BotBurstOrders::GuardKeptMs(BotInstanceController& controller, Player const* bot, Action what, uint32 spell)
{
    bool named = false;
    return KeptMs(controller, bot, Kind::Guard, what, spell, named);
}

std::optional<uint32> BotBurstOrders::GuardKeptMs(Player const* bot, Action what, uint32 spell)
{
    BotControllerRef const controller = ControllerOf(bot);
    return controller ? GuardKeptMs(*controller, bot, what, spell) : std::nullopt;
}

bool BotBurstOrders::KeptForSoak(Player const* bot, uint32 spell)
{
    if (std::find(std::begin(BotSoakPlan::SideShells), std::end(BotSoakPlan::SideShells), spell) == std::end(BotSoakPlan::SideShells) || !bot->GetGroup())
        return false;
    // A boss whose circles one member takes while another one asks for the whole party.
    auto const sideCircles = [&](uint32 boss)
    {
        for (BotEncounter::Policy const& policy : BotEncounter::Policies())
        {
            if (policy.MapId != bot->GetMapId() || std::find(policy.BossEntries.begin(), policy.BossEntries.end(), boss) == policy.BossEntries.end())
                continue;
            auto const asks = [&](auto const& soakers) { return std::any_of(policy.Soaks.begin(), policy.Soaks.end(), soakers); };
            if (asks([](BotEncounter::SoakRule const& rule) { return rule.Soakers == 1; })
                && asks([](BotEncounter::SoakRule const& rule) { return rule.Soakers >= MAX_GROUP_SIZE; }))
                return true;
        }
        return false;
    };
    Creature* fought = nullptr;
    if (BotEncounter::ActivePolicy(bot, &fought) && fought && sideCircles(fought->GetEntry()))
        return true;
    BotControllerRef const controller = ControllerOf(bot);
    PartyState const* const party = controller ? PartyOf(*controller, bot->GetGroup()->GetGUID(), Kind::Guard) : nullptr;
    if (!party)
        return false;
    Track const& track = party->Of(Kind::Guard);
    uint32 const now = getMSTime();
    double const recoverySec = CooldownOf(track, bot, Action::Spell, spell).Sec;
    for (auto const& [index, anchorInSec] : track.AnchorInSec)
    {
        BotBurstPlan::Window const& window = track.Plan->Windows[index];
        if (window.At != BotBurstPlan::Anchor::Boss || track.Progress[index].At != BotBurstPlan::Phase::Ahead || !sideCircles(window.AnchorId))
            continue;
        if (BotBurstPlan::KeptForCircle(false, std::max(0.0, anchorInSec - getMSTimeDiff(party->ProjectedMs, now) / 1000.0), recoverySec))
            return true;
    }
    return false;
}

bool BotBurstOrders::BossNear(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = ControllerOf(bot);
    PartyState const* const party = controller ? PartyOf(*controller, bot->GetGroup()->GetGUID(), Kind::Burst) : nullptr;
    SpellInfo const* const info = party ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
    InstanceScript const* const instance = info ? bot->GetInstanceScript() : nullptr;
    if (!instance || instance->IsEncounterInProgress())
        return false;
    Track const& track = party->Of(Kind::Burst);
    uint32 const now = getMSTime();
    double const recoverySec = CooldownOf(track, bot, Action::Spell, spell).Sec;
    for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
    {
        BotBurstPlan::Window const& window = track.Plan->Windows[i];
        BotBurstPlan::Progress const& progress = track.Progress[i];
        if (!(window.At == BotBurstPlan::Anchor::Boss || window.OpensOnHaste()) || progress.At != BotBurstPlan::Phase::Ahead || progress.Again)
            continue;
        double const inSec = AnchorsInSec(*party, track, i, now);
        if (BotBurstPlan::KeptForBoss(inSec, recoverySec))
            return true;
        // A damage dealer's cooldown waits longer while that opening is worth more than a use on what fights now.
        if (inSec >= 0.0 && inSec < recoverySec && (window.OpensBoss() || window.OpensOnHaste()) && Deals(bot)
            && !BotBurstPlan::Outweighs(party->Pack.Fighting, OpensOn(*controller, bot->GetGroup()->GetGUID(), window), inSec, recoverySec))
            return true;
    }
    return false;
}

std::optional<bool> BotBurstOrders::GuardNames(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = ControllerOf(bot);
    PartyState const* const party = controller ? PartyOf(*controller, bot->GetGroup()->GetGUID(), Kind::Guard) : nullptr;
    if (!party)
        return std::nullopt;
    std::vector<BotBurstPlan::Window> const& windows = party->Of(Kind::Guard).Plan->Windows;
    uint32 const spec = SpecOf(bot);
    if (std::none_of(windows.begin(), windows.end(), [&](BotBurstPlan::Window const& window)
        { return std::any_of(window.Steps.begin(), window.Steps.end(), [&](BotBurstPlan::Step const& step) { return step.Spec == spec; }); }))
        return std::nullopt;
    return PlansPress(*party->Of(Kind::Guard).Plan, spec, Action::Spell, spell);
}

std::vector<uint32> BotBurstOrders::PartyCoversIn(BotInstanceController& controller, Map* map, ObjectGuid group)
{
    std::vector<uint32> covers;
    PartyState const* const party = PartyOf(controller, group, Kind::Guard);
    Group* const members = party ? sGroupMgr->GetGroupByGUID(group) : nullptr;
    if (!members)
        return covers;
    uint32 const now = getMSTime();
    for (Order const& order : controller.OrderBoard().Of(OrderKind::Guard))
        if (order.Party == group && BotOrder::IsUnfired(order.State) && Cover(order.Burst.For) == Cover::Party)
            covers.push_back(uint32(std::max<int64>(0, BotOrder::Diff(order.Burst.FireAtMs, now))));
    Track const& track = party->Of(Kind::Guard);
    std::vector<Player*> const on = MembersOn(members, map);
    for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
    {
        BotBurstPlan::Phase const at = track.Progress[i].At;
        if (at != BotBurstPlan::Phase::Anchored && !(at == BotBurstPlan::Phase::Ahead && track.AnchorInSec.count(uint32(i))))
            continue;
        double const inSec = StartsInSec(*party, track, i, now);
        for (BotBurstPlan::Step const& step : track.Plan->Windows[i].Steps)
            for (Player* const member : on)
                if (step.What == Action::Spell && SpecOf(member) == step.Spec && member->IsAlive() && member->HasSpell(step.Spell)
                    && CoverOf(step, member) == Cover::Party && CooldownOf(track, member, Action::Spell, step.Spell).NextSec <= inSec + step.OffsetMs / 1000.0)
                {
                    covers.push_back(uint32(std::max(0.0, inSec) * 1000.0) + step.OffsetMs);
                    break;
                }
    }
    return covers;
}

uint32 BotBurstOrders::PlannedId(Player const* bot, uint32 spell, uint32 cast)
{
    if (cast == spell || !bot->GetGroup())
        return spell;
    BotControllerRef const controller = ControllerOf(bot);
    PartyState const* const party = controller ? PartyOf(*controller, bot->GetGroup()->GetGUID(), Kind::Burst) : nullptr;
    if (!party)
        return spell;
    BotBurstPlan::Plan const& plan = *party->Of(Kind::Burst).Plan;
    uint32 const spec = SpecOf(bot);
    return !PlansPress(plan, spec, Action::Spell, spell) && PlansPress(plan, spec, Action::Spell, cast) ? cast : spell;
}

namespace
{
    /// The windows ahead of \a bot's party that name a damage potion for the bot's specialization.
    uint32 PotionWindowsAhead(BotInstanceController& controller, Player const* bot)
    {
        BotBurstOrders::PartyState const* const party = PartyOf(controller, bot->GetGroup()->GetGUID(), Kind::Burst);
        if (!party)
            return 0;
        BotBurstOrders::Track const& track = party->Of(Kind::Burst);
        uint32 const spec = SpecOf(bot);
        uint32 ahead = 0;
        for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
        {
            std::vector<BotBurstPlan::Step> const& steps = track.Plan->Windows[i].Steps;
            if (track.Progress[i].At == BotBurstPlan::Phase::Ahead && !track.Progress[i].Again && track.AnchorInSec.count(uint32(i))
                && std::any_of(steps.begin(), steps.end(), [&](BotBurstPlan::Step const& step) { return step.Spec == spec && step.What == Action::DamagePotion; }))
                ++ahead;
        }
        return ahead;
    }
}

namespace
{
    /// Whether the trinket of \a bot that shields every member is kept for the creatures an enemy it fights summons next, which strike the whole party
    /// (`InstanceBotInfo::GetComingBurners`): used now it is not back by then. From `SHIELD_BEFORE_SUMMON_MS` before the summon it is free, so that its
    /// channel ends before their first strike.
    bool ShieldKeptForSummon(Player const* bot, uint32 spell)
    {
        constexpr uint32 SHIELD_BEFORE_SUMMON_MS = 3000;
        InstanceBotInfo const& info = InstanceBotInfo::Of(bot->GetInstanceScript());
        std::optional<uint32> inMs;
        for (auto const& [guid, reference] : bot->GetCombatManager().GetPvECombatRefs())
            if (Creature const* const creature = reference->GetOther(bot)->ToCreature(); creature && creature->IsAlive())
                if (BotComingBurners coming; info.GetComingBurners(creature, coming))
                    inMs = std::min(inMs.value_or(coming.inMs), coming.inMs);
        if (!inMs || *inMs <= SHIELD_BEFORE_SUMMON_MS)
            return false;
        std::optional<BotConsumables::PartyShield> const shield = BotConsumables::PartyShieldTrinket(bot);
        return shield && shield->Spell == spell && shield->RecoveryMs > *inMs - SHIELD_BEFORE_SUMMON_MS;
    }

    /// Whether the trinket of \a bot that shields every member (`BotConsumables::PartyShieldTrinket`) is kept for a boss's window that names a trinket for
    /// its specialization: used now it is not back by then. The fight now may end sooner than projected.
    bool ShieldKeptForBoss(BotInstanceController& controller, Player const* bot, uint32 spell)
    {
        BotBurstOrders::PartyState const* const party = PartyOf(controller, bot->GetGroup()->GetGUID(), Kind::Burst);
        std::optional<BotConsumables::PartyShield> const shield = party ? BotConsumables::PartyShieldTrinket(bot) : std::nullopt;
        if (!shield || shield->Spell != spell)
            return false;
        BotBurstOrders::Track const& track = party->Of(Kind::Burst);
        BotBurstPlan::Cooldown cooldown;
        cooldown.Ready = shield->ReadyInMs ? 0 : 1;
        cooldown.NextSec = shield->ReadyInMs / 1000.0;
        cooldown.Sec = shield->RecoveryMs / 1000.0;
        uint32 const now = getMSTime(), spec = SpecOf(bot);
        for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
        {
            BotBurstPlan::Window const& window = track.Plan->Windows[i];
            BotBurstPlan::Progress const& progress = track.Progress[i];
            bool const ahead = progress.At == BotBurstPlan::Phase::Ahead;
            if (window.At != BotBurstPlan::Anchor::Boss || (!ahead && progress.At != BotBurstPlan::Phase::Anchored)
                || (ahead && !progress.Again && !track.AnchorInSec.count(uint32(i))))
                continue;
            for (BotBurstPlan::Step const& step : window.Steps)
            {
                if (step.Spec != spec || step.What != Action::Trinket)
                    continue;
                double const startsInSec = StartsInSec(*party, track, i, now);
                // This close before its moment the use is the step's own.
                if (startsInSec * 1000.0 + step.OffsetMs <= CONFIG.EarlyMs)
                    return false;
                if (BotBurstPlan::Keeps(step, startsInSec, cooldown, ahead ? PARTY_CONFIG : CONFIG, false))
                    return true;
            }
        }
        return false;
    }
}

std::optional<bool> BotBurstOrders::Holds(Player const* bot, Action what, uint32 spell)
{
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller)
        return std::nullopt;
    if (what == Action::Trinket && spell)
        return sBotRotationMgr->IsPartyHealer(bot) && (ShieldKeptForSummon(bot, spell) || ShieldKeptForBoss(*controller, bot, spell));
    bool named = false;
    std::optional<uint32> const keptMs = KeptMs(*controller, bot, Kind::Burst, what, spell, named);
    bool const kept = keptMs.has_value();
    if (!named)
        return std::nullopt;
    // What keeps a member alive is not kept: Holy Bulwark while the button of both armaments gives it, a healer's trinket.
    if ((what == Action::Spell && spell == SPELL_HOLY_ARMAMENTS && !bot->HasAura(AURA_SACRED_WEAPON_NEXT))
        || (what == Action::Trinket && sBotRotationMgr->IsPartyHealer(bot)))
        return false;
    if (kept && BotBurstPlan::BurstBegun(what, spell, bot->HasAura(AURA_SHADOW_BLADES), bot->HasAura(AURA_GOREMAWS_BITE), bot->HasAura(AURA_SHADOW_DANCE),
        *keptMs, CONFIG.EarlyMs))
        return false;
    if (!kept && what == Action::DamagePotion)
        return BotBurstPlan::KeepsPotions(BotConsumables::Count(bot, BotConsumables::Category::DamagePotion), PotionWindowsAhead(*controller, bot));
    return kept;
}

std::optional<uint32> BotBurstOrders::PressInMs(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = bot->GetGroup() ? ControllerOf(bot) : BotControllerRef();
    PartyState const* const party = controller ? PartyOf(*controller, bot->GetGroup()->GetGUID(), Kind::Burst) : nullptr;
    if (!party)
        return std::nullopt;
    uint32 const now = getMSTime();
    std::optional<uint32> soonest;
    auto const take = [&soonest](int64 inMs)
    {
        uint32 const ms = uint32(std::max<int64>(0, inMs));
        soonest = soonest ? std::min(*soonest, ms) : ms;
    };
    for (Order const& order : controller->OrderBoard().Of(KindOf(Kind::Burst)))
        if (order.Bot == bot->GetGUID() && order.Spell == spell && BotOrder::IsUnfired(order.State))
            take(BotOrder::Diff(order.Burst.FireAtMs, now));
    Track const& track = party->Of(Kind::Burst);
    uint32 const spec = SpecOf(bot);
    for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
    {
        BotBurstPlan::Phase const at = track.Progress[i].At;
        if (at != BotBurstPlan::Phase::Anchored && !(at == BotBurstPlan::Phase::Ahead && !track.Progress[i].Again && track.AnchorInSec.count(uint32(i))))
            continue;
        for (BotBurstPlan::Step const& step : track.Plan->Windows[i].Steps)
            if (step.Spec == spec && step.What == Action::Spell && step.Spell == spell)
                take(int64(StartsInSec(*party, track, i, now) * 1000.0) + int64(step.OffsetMs));
    }
    return soonest;
}

bool BotBurstOrders::StaysAtPack(Player const* bot, Unit const* caster)
{
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller || !Deals(bot))
        return false;
    PartyState const* const party = PartyOf(*controller, bot->GetGroup()->GetGUID(), Kind::Burst);
    if (!party || !party->Pack.Stands || party->AtPack.empty())
        return false;
    uint32 const now = getMSTime();
    std::optional<int64> dueInMs;
    for (Order const& order : controller->OrderBoard().Of(KindOf(Kind::Burst)))
        if (order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && AtStand(*party->Of(Kind::Burst).Plan, order.Burst.Window))
            if (int64 const inMs = BotOrder::Diff(order.Burst.FireAtMs, now); !dueInMs || inMs < *dueInMs)
                dueInMs = inMs;
    return BotBurstPlan::StaysForBurst(dueInMs, party->AtPack.count(caster->GetGUID()) != 0);
}

uint32 BotBurstOrders::LeftShort(Player const* bot, SpellInfo const* cast)
{
    constexpr uint32 SECRET_TECHNIQUE = 280719;
    constexpr uint32 ANCIENT_ARTS_READY = 1269163;
    struct Near { uint32 Spell; uint32 InMs; };
    std::vector<Near> steps;
    {
        BotControllerRef const controller = ControllerOf(bot);
        if (!controller)
            return 0;
        uint32 const now = getMSTime();
        for (Kind const kind : BOTH)
            for (Order const& order : controller->OrderBoard().Of(KindOf(kind)))
            {
                if (order.Bot != bot->GetGUID() || !order.Spell || !BotOrder::IsUnfired(order.State))
                    continue;
                if (order.Spell == cast->Id)
                    return 0;
                // A step that is due while its spell still cools down is near when the spell is back.
                SpellInfo const* const step = sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE);
                if (int64 const inMs = std::max<int64>(BotOrder::Diff(order.Burst.FireAtMs, now), step ? BotRotationDetail::ReadyInMs(bot, step) : 0);
                    inMs <= int64(CONFIG.PrepareMs)
                    || (order.Spell == SECRET_TECHNIQUE && inMs <= int64(CONFIG.AncientMs) && bot->HasAura(ANCIENT_ARTS_READY)))
                    steps.push_back({ order.Spell, uint32(std::max<int64>(0, inMs)) });
            }
    }
    if (steps.empty())
        return 0;
    std::vector<SpellPowerCost> const spends = cast->CalcPowerCost(bot, cast->GetSchoolMask());
    for (Near const& step : steps)
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(step.Spell, DIFFICULTY_NONE))
            for (SpellPowerCost const& cost : info->CalcPowerCost(bot, info->GetSchoolMask()))
                for (SpellPowerCost const& spend : spends)
                {
                    if (spend.Power != cost.Power || cost.Amount <= 0)
                        continue;
                    // A finisher takes all combo points there are.
                    if (cost.Power == POWER_COMBO_POINTS ? spend.Amount > 0
                        : !BotDefensivePlan::LeavesCost(bot->GetPower(cost.Power), spend.Amount, cost.Amount, bot->GetPowerRegen(cost.Power), step.InMs))
                        return step.Spell;
                }
    return 0;
}

std::vector<BotBurstOrders::Press> BotBurstOrders::DueOf(Player const* bot, Kind kind)
{
    std::vector<Press> due;
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller)
        return due;
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller->OrderBoard();
    std::vector<BotBurstPlan::Pending> pending;
    std::vector<uint64> issued;
    for (Order const& order : board.Of(KindOf(kind)))
    {
        if (order.Bot != bot->GetGUID() || !BotOrder::IsUnfired(order.State))
            continue;
        if (order.State == OrderState::Issued)
            issued.push_back(order.Id);
        if (ActionOf(order) != Action::RaidHaste)
        {
            SpellInfo const* const info = order.Spell ? sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE) : nullptr;
            pending.push_back({ order.Id, ActionOf(order), order.Spell, order.Burst.FireAtMs, order.Burst.DeadlineMs,
                info ? BotRotationDetail::ReadyInMs(bot, info) : 0, kind == Kind::Burst && WithoutPartner(bot, ActionOf(order), order.Spell) });
        }
    }
    std::stable_sort(pending.begin(), pending.end(), [](BotBurstPlan::Pending const& a, BotBurstPlan::Pending const& b) { return BotOrder::After(b.FireAtMs, a.FireAtMs); });
    for (uint64 const id : issued)
        board.Ack(id, Reason::None, now);
    if (!issued.empty())
        BotOrder::EmitChanges(board, bot->GetMap());
    PartyState const* const party = PartyOf(*controller, bot->GetGroup()->GetGUID(), kind);
    std::vector<BotBurstPlan::Pending const*> steps;
    if (kind == Kind::Burst)
        steps = BotBurstPlan::Due(pending, now, CONFIG);
    else
        for (BotBurstPlan::Pending const& step : pending)
            if (!BotOrder::After(step.FireAtMs, now) && step.ReadyInMs <= CONFIG.SoonMs)
            {
                // A zone waits until it is laid where the tank fights.
                bool const zone = step.What == Action::Spell
                    && std::find(BotPositionOrders::ZONE_SPELLS.begin(), BotPositionOrders::ZONE_SPELLS.end(), step.Spell) != BotPositionOrders::ZONE_SPELLS.end();
                if (!zone || BotPositionOrders::ZoneServes(bot->GetGroup(), *bot))
                    steps.push_back(&step);
            }
    for (BotBurstPlan::Pending const* const step : steps)
    {
        Order const* const order = board.Find(step->Id);
        bool const reaches = kind == Kind::Burst && party && Reaches(*controller, *party, bot->GetMap(), const_cast<Player*>(bot), bot->GetGroup()->GetGUID(), order->Burst.Window);
        due.push_back({ step->Id, step->What, step->Spell, uint32(std::max<int64>(0, BotOrder::Diff(now, step->FireAtMs))), reaches, order->Target, Cover(order->Burst.For),
            party && !AtStand(*party->Of(kind).Plan, order->Burst.Window) });
    }
    return due;
}

bool BotBurstOrders::OrderedBy(Player const* bot, Action what, uint32 byMs)
{
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller)
        return false;
    auto const& orders = controller->OrderBoard().Of(KindOf(Kind::Burst));
    return std::any_of(orders.begin(), orders.end(), [&](Order const& order)
        { return order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && ActionOf(order) == what && !BotOrder::After(order.Burst.FireAtMs, byMs); });
}

bool BotBurstOrders::PackFirst(BotInstanceController& controller, ObjectGuid group)
{
    PartyState const* const party = PartyOf(controller, group, Kind::Burst);
    if (!party)
        return false;
    Track const& track = party->Of(Kind::Burst);
    uint32 const now = getMSTime();
    for (std::size_t i = 0; i < track.Plan->Windows.size(); ++i)
        if (BotBurstPlan::PackFirst(track.Plan->Windows[i], track.Progress[i], now, CONFIG))
            return true;
    return false;
}

BotTankAt::Carried BotBurstOrders::CarriedPack(BotInstanceController& controller, ObjectGuid group)
{
    PartyState const* const party = PartyOf(controller, group, Kind::Burst);
    if (!party || party->Pack.Fighting <= party->Pack.Bosses)
        return BotTankAt::Carried::None;
    BotBurstPlan::Pack pack = party->Pack;
    pack.Stands = true;
    return BotBurstPlan::Gathers(pack, CONFIG) == BotBurstPlan::PackIs::Away ? BotTankAt::Carried::Away : BotTankAt::Carried::There;
}

bool BotBurstOrders::PackStands(BotInstanceController& controller, ObjectGuid group)
{
    PartyState const* const party = PartyOf(controller, group, Kind::Burst);
    return party && party->Pack.Stands && party->AtPack.size() >= PACK_STANDS_MIN;
}

void BotBurstOrders::NoteHeld(Player const* bot, uint64 id, std::string held)
{
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller)
        return;
    if (Order* const order = controller->OrderBoard().Find(id))
        order->Burst.Held = std::move(held);
}

void BotBurstOrders::NotePress(Player const* bot, Action what, uint32 spell, bool own)
{
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller)
        return;
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller->OrderBoard();
    bool fired = false;
    for (Kind const kind : BOTH)
    {
        uint64 id = 0;
        for (Order const& order : board.Of(KindOf(kind)))
            if (!id && order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && ActionOf(order) == what && (what != Action::Spell || order.Spell == spell)
                && !BotOrder::After(order.Burst.FireAtMs, now + CONFIG.EarlyMs))
                id = order.Id;
        Order* const order = id ? board.Find(id) : nullptr;
        if (!order)
            continue;
        order->Burst.FiredMs = now;
        order->Burst.Own = own;
        if (!order->Spell)
            order->Spell = spell;
        board.SetState(*order, OrderState::Fired, Reason::None, now);
        fired = true;
    }
    if (fired)
        BotOrder::EmitChanges(board, bot->GetMap());
    // A spell the guard plan had kept went out for a life: what the plan goes on without.
    else if (own && std::none_of(board.Of(OrderKind::Guard).begin(), board.Of(OrderKind::Guard).end(), [&](Order const& order)
        { return order.Bot == bot->GetGUID() && order.State == OrderState::Fired && order.Spell == spell && BotOrder::Diff(now, order.Burst.FiredMs) < 1500; }))
    {
        bool named = false;
        if (std::optional<uint32> const keptMs = KeptMs(*controller, bot, Kind::Guard, what, spell, named, true);
            keptMs && sBotTimeline->Throttle(Trinity::StringFormat("guard:{}:{}", bot->GetGUID().GetCounter(), spell), now, 2000))
            BotEvent("Group", "controller", "guard_spent").Bot(bot).By("framework").Str("action", BotBurstPlan::ActionName(what)).UInt("spell", spell)
                .UInt("planned_in_ms", *keptMs).Real("hp_pct", bot->GetHealthPct()).Emit();
    }
}
