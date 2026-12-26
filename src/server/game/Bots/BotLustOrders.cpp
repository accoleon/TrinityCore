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

#include "BotLustOrders.h"
#include "BotBurstOrders.h"
#include "BotDungeonMgr.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotGatherCapacity.h"
#include "BotGuideMgr.h"
#include "BotInstanceController.h"
#include "BotLustSchedule.h"
#include "ChallengeModeRun.h"
#include "CombatManager.h"
#include "Creature.h"
#include "Group.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <map>
#include <optional>
#include <set>

namespace
{
    // Bloodlust, Heroism, Time Warp, Fury of the Aspects; and the exhaustion each form leaves.
    constexpr uint32 LUST_CASTS[] = { 2825, 32182, 80353, 390386 };
    constexpr uint32 LUST_EXHAUSTION[] = { 57724, 57723, 80354, 390435, 264689, 95809 };

    constexpr uint32 EVAL_MS = 1000;
    // The party's pack stands: this share of the creatures fighting it and of their health is within STAND_YD of the tank, or no
    // creature joined the fight for SETTLE_MS.
    constexpr double STAND_SHARE = 0.7;
    constexpr float STAND_YD = 20.0f;
    constexpr uint32 SETTLE_MS = 8000;
    // Out of combat this long, the next fight is a new one: what the last one was held at no longer counts.
    constexpr uint32 FIGHT_GAP_MS = 6000;
    // A projected gather this late is not coming as projected.
    constexpr double GATHER_LATE_SEC = 30.0;
    bool IsGather(BotLustSchedule::Fight const& fight)
    {
        return !fight.Boss && fight.Creatures >= BotLustSchedule::Config().BurstGatherCreatures;
    }
    // The walk to a route pull and to a boss, in the schedule's yards.
    constexpr double PULL_WALK_YD = 40.0;
    constexpr double BOSS_WALK_YD = 100.0;
    // A creature whose grid is not loaded, when no creature of the route is: its health in seconds of the party's damage.
    constexpr double UNSEEN_HEALTH_SEC = 36.0;

    /// The seconds until a living member of \a members can cast the raid haste with no living member exhausted; negative
    /// when none knows one.
    double ReadyInSec(std::vector<Player*> const& members)
    {
        double cooldown = -1.0, sated = 0.0;
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            for (uint32 const aura : LUST_EXHAUSTION)
                if (Aura const* const exhausted = member->GetAura(aura))
                    sated = std::max(sated, std::max(0, exhausted->GetDuration()) / 1000.0);
            for (uint32 const spell : LUST_CASTS)
                if (member->HasSpell(spell))
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                    {
                        double const left = std::chrono::duration<double>(member->GetSpellHistory()->GetRemainingCooldown(info)).count();
                        cooldown = cooldown < 0.0 ? left : std::min(cooldown, left);
                    }
        }
        return cooldown < 0.0 ? -1.0 : std::max(cooldown, sated);
    }

    /// The cooldown \a bot has on \a info with its talents, one charge's when it has charges.
    double CooldownSec(SpellInfo const* info, Player const* bot)
    {
        int32 cooldown = int32(std::max(info->RecoveryTime, info->CategoryRecoveryTime));
        if (cooldown > 0)
            bot->ApplySpellMod(info, SpellModOp::Cooldown, cooldown);
        if (info->ChargeCategoryId)
            cooldown = std::max(cooldown, bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId));
        return std::max(cooldown, 0) / 1000.0;
    }

    /// Whether \a map's instance has the encounter of the boss \a entry behind it, whoever killed it.
    bool EncounterDone(Map* map, uint32 entry)
    {
        InstanceMap* const instance = map->ToInstanceMap();
        InstanceScript const* const script = instance ? instance->GetInstanceScript() : nullptr;
        return script && std::ranges::any_of(BotEncounter::Policies(), [&](BotEncounter::Policy const& policy)
        {
            return policy.MapId == map->GetId() && std::ranges::find(policy.BossEntries, entry) != policy.BossEntries.end() && script->IsEncounterCompleted(policy.DungeonEncounterId);
        });
    }

    /// The pulls ahead of \a run in route order: the route's pulls with a creature still ahead (`BotLustSchedule::StillAhead`, friendly as
    /// \a member sees it), and the guide's bosses not killed yet behind the pulls that lead to them. A pull carried into its boss adds to the boss.
    std::vector<BotLustSchedule::Pull> PullsAhead(BotInstanceController& controller, Map* map, Group const* group, Player const* member,
        BotInstanceController::Run const& run, double damage, std::set<uint32> const& bossesNow)
    {
        std::vector<uint32> bosses;
        if (run.Guide)
            for (BotGuideStep const& step : run.Guide->Steps)
                if (step.Action == BotGuideAction::Kill && step.NpcId && !run.Walk.GuideKilled.count(step.NpcId)
                    && !bossesNow.count(step.NpcId) && !EncounterDone(map, step.NpcId) && std::find(bosses.begin(), bosses.end(), step.NpcId) == bosses.end())
                    bosses.push_back(step.NpcId);

        std::map<uint32, double> bossHealth;
        double seen = 0.0;
        uint32 seenCount = 0;
        for (auto const& [spawn, creature] : map->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsAlive())
                continue;
            if (std::find(bosses.begin(), bosses.end(), creature->GetEntry()) != bosses.end())
                bossHealth[creature->GetEntry()] = double(creature->GetHealth());
            else if (run.PullRoute.Route && run.PullRoute.Route->Holds(spawn))
            {
                seen += double(creature->GetMaxHealth());
                ++seenCount;
            }
        }
        double const unseen = seenCount ? seen / seenCount : damage * UNSEEN_HEALTH_SEC;

        std::vector<BotLustSchedule::Pull> pulls;
        std::vector<double> carried;
        std::set<uint32> added;
        bool joins = false;
        auto const addBoss = [&](uint32 entry)
        {
            if (std::find(bosses.begin(), bosses.end(), entry) != bosses.end() && added.insert(entry).second)
            {
                BotLustSchedule::Pull boss;
                boss.Number = entry;
                boss.Boss = true;
                boss.WalkYd = BOSS_WALK_YD;
                auto const health = bossHealth.find(entry);
                boss.Health.push_back(health != bossHealth.end() ? health->second : 0.0);
                boss.Health.insert(boss.Health.end(), carried.begin(), carried.end());
                boss.Joins = joins && pulls.empty();
                pulls.push_back(std::move(boss));
            }
            carried.clear();
            joins = false;
        };

        if (BotDungeonRoute::Route const* const route = run.PullRoute.Route.get())
        {
            BotGatherCapacity::Ahead const* const forecast = BotGatherCapacity::ForcedAhead(controller, run.Group);
            uint32 section = 0;
            for (BotDungeonRoute::Pull const& routed : route->Pulls)
            {
                if (section && routed.BossEntry != section)
                    addBoss(section);
                section = routed.BossEntry;
                uint32 const into = BotDungeonRoute::CarriedInto(routed, run.PullRoute.KeyLevel);
                auto const ready = into ? run.Carry.Ready.find(into) : run.Carry.Ready.end();
                bool const brought = ready != run.Carry.Ready.end() && !ready->second.IsEmpty();
                bool const reached = routed.Place() <= run.PullRoute.LastPull;
                BotLustSchedule::Pull pull;
                pull.Number = routed.Number;
                pull.WalkYd = PULL_WALK_YD;
                for (uint64 const spawn : routed.Spawns)
                {
                    auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
                    if (range.first == range.second)
                    {
                        // Not loaded: still ahead when the run has not reached its pull, dead or despawned behind it.
                        if (!reached)
                            pull.Health.push_back(unseen);
                    }
                    else
                        for (auto it = range.first; it != range.second; ++it)
                            if (BotLustSchedule::StillAhead(it->second->IsAlive(), BotDungeonMgr::FightsParty(it->second, group),
                                it->second->IsFriendlyTo(member), reached))
                            {
                                pull.Health.push_back(double(it->second->GetHealth()));
                                pull.X = it->second->GetPositionX();
                                pull.Y = it->second->GetPositionY();
                            }
                            else if (it->second->IsAlive() && brought && BotDungeonMgr::FightsParty(it->second, group))
                            {
                                joins = true;
                                carried.push_back(double(it->second->GetHealth()));
                            }
                    pull.Named = pull.Named || BotInstanceController::KeystoneLustPull(run.MapId, run.PullRoute.RouteId, spawn) != 0;
                    if (!pull.Gather)
                        pull.Gather = sBotDungeonMgr->PullChainOf(run.MapId, run.PullRoute.RouteId, spawn);
                }
                if (pull.Health.empty())
                    continue;
                if (into)
                {
                    carried.insert(carried.end(), pull.Health.begin(), pull.Health.end());
                    continue;
                }
                pull.Forced = forecast && std::find(forecast->Pulls.begin(), forecast->Pulls.end(), routed.Number) != forecast->Pulls.end();
                pulls.push_back(std::move(pull));
            }
            if (section)
                addBoss(section);
        }
        for (uint32 const entry : bosses)
            addBoss(entry);
        return pulls;
    }
}

Creature const* BotLustOrders::Update(BotInstanceController& controller, Map* map, Group* group, bool bossPull, uint32 now)
{
    BotInstanceController::Run const* const run = controller.FindRun(group->GetGUID());
    if (!run || run->MapId != map->GetId() || map->IsRaid())
        return nullptr;
    BotLustPlan::ScheduleState& state = controller.ResourceBoard().Lust.Schedules[group->GetGUID()];

    std::vector<Player*> members;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource())
            if (member->IsInWorld() && member->GetMap() == map)
                members.push_back(member);
    Player const* const tank = ObjectAccessor::GetPlayer(map, run->Tank);

    // The part of a chained gather the party takes: what its last decision chose of it, 0 when that was the whole.
    auto const capacity = controller.GatherCapacity().Parties.find(group->GetGUID());
    if (capacity != controller.GatherCapacity().Parties.end() && capacity->second.Open.Open)
    {
        BotGatherCapacity::Decision const& open = capacity->second.Open;
        state.Taken = open.Forced || open.Chosen >= open.Ceiling ? 0 : open.Chosen;
    }

    std::set<ObjectGuid> fighting;
    std::set<uint32> bossesNow;
    std::vector<double> health;
    Creature const* victim = nullptr;
    uint32 near = 0, gather = 0;
    double nearHealth = 0.0, allHealth = 0.0;
    bool boss = false, named = false;
    for (Player* const member : members)
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
        {
            Unit* const other = reference->GetOther(member);
            Creature* const creature = other ? other->ToCreature() : nullptr;
            if (!creature || !creature->IsAlive() || creature->IsControlledByPlayer() || !fighting.insert(guid).second)
                continue;
            health.push_back(double(creature->GetHealth()));
            allHealth += health.back();
            if (!gather && creature->GetSpawnId())
                gather = sBotDungeonMgr->PullChainOf(run->MapId, run->PullRoute.RouteId, creature->GetSpawnId());
            // A boss missed here is worth one creature, and its own health counts as a boss fight still ahead.
            if (BotDungeonDetail::IsEncounterBoss(creature))
            {
                boss = true;
                bossesNow.insert(creature->GetEntry());
            }
            named = named || BotInstanceController::KeystoneLustPull(run->MapId, run->PullRoute.RouteId, creature->GetSpawnId()) != 0;
            if (tank && tank->IsWithinDistInMap(creature, STAND_YD))
            {
                ++near;
                nearHealth += health.back();
                if (!victim || creature->GetMaxHealth() > victim->GetMaxHealth())
                    victim = creature;
            }
        }
    if (fighting.empty())
        return nullptr;
    if (!state.FightMs || getMSTimeDiff(state.FightMs, now) > FIGHT_GAP_MS)
    {
        state.HeldWorth = 0.0;
        state.Hold = false;
        state.Granted = false;
        state.BurstSettles = !boss && !bossPull;
        state.BurstCloses = false;
        state.BurstStandMs = 0;
        state.BurstRestMs = 0;
        state.BurstJoinMs = 0;
        state.BurstNow = 0.0;
        state.BurstLater.clear();
        state.JoinedMs = now;
        state.Fighting.clear();
        state.Stands = false;
    }
    state.FightMs = now ? now : 1;
    for (ObjectGuid const& guid : fighting)
        if (!state.Fighting.count(guid))
            state.JoinedMs = now;
    state.Fighting = fighting;
    // On a route whose burst plan names the haste's moments, the plan answers in the schedule's place.
    std::optional<bool> const planned = BotBurstOrders::HasteDue(controller, group->GetGUID());
    if (planned)
    {
        state.Hold = !*planned;
        state.Granted = *planned;
    }
    Creature const* const plannedVictim = planned && *planned ? victim : nullptr;
    if (state.EvalMs && getMSTimeDiff(state.EvalMs, now) < EVAL_MS)
        return plannedVictim;
    state.EvalMs = now ? now : 1;

    double const readyInSec = ReadyInSec(members);
    bool const drawing = run->Chain.ChainId && run->Chain.ChainGathering && !run->Chain.StandAtMs && !run->Pull.WalkCollapseMs;
    bool const stands = bossPull || (!drawing && ((double(near) >= STAND_SHARE * double(fighting.size()) && nearHealth >= STAND_SHARE * allHealth)
        || getMSTimeDiff(state.JoinedMs, now) >= SETTLE_MS));
    if (stands && state.BurstSettles)
        state.BurstStandMs = !boss && fighting.size() >= BotLustSchedule::Config().BurstGatherCreatures ? std::max(now, 1u) : 0;
    state.BurstSettles = !stands && !boss;
    state.Stands = stands;
    state.BurstCloses = state.BurstSettles && (!drawing || run->Pull.WalkRegroup || run->Pull.WalkLegIdx + 1 >= run->Pull.WalkLegs.size());
    if (!stands)
    {
        // The haste is answered for at the stand and the pack is worth most there: the potion waits for that answer.
        state.PotionWaits = state.BurstSettles || readyInSec == 0.0;
        return plannedVictim;
    }

    BotLustSchedule::Config const config;
    BotLustSchedule::Party party;
    party.Damage = BotGatherCapacity::PartyDamage(controller, group->GetGUID(), members);
    if (capacity != controller.GatherCapacity().Parties.end())
        party.AoeExp = capacity->second.Fit.AoeExp;
    party.Taken = state.Taken;
    bool const forced = BotGatherCapacity::ForcedFight(controller, group->GetGUID());

    BotLustSchedule::Fight fight;
    fight.Boss = boss;
    fight.Creatures = uint32(health.size());
    fight.Sec = BotLustSchedule::KillSec(health, party, config);
    fight.Worth = BotLustSchedule::Worth(health, party, boss, forced, named, config);
    std::vector<BotLustSchedule::Pull> const ahead = PullsAhead(controller, map, group, members.front(), *run, party.Damage, bossesNow);
    double const leftSec = BotLustSchedule::RouteSec(ahead, party, config);
    if (state.RouteSec <= 0.0)
    {
        state.RouteSec = leftSec + fight.Sec;
        state.RouteMs = now;
    }
    party.Pace = BotLustSchedule::PaceOf(getMSTimeDiff(state.RouteMs, now) / 1000.0, state.RouteSec, leftSec, config);
    // The next stands as the party reaches them without a wipe: the pace holds the walks back a wipe cost, which say nothing
    // of the next pull.
    BotLustSchedule::Party next = party;
    next.Pace = 1.0;
    BotLustSchedule::Config const burst = BotLustSchedule::BurstConfig(config);
    state.BurstNow = BotLustSchedule::Worth(health, party, boss, forced, named, burst);
    state.BurstLater.clear();
    if (!boss)
        state.BurstLater = BotLustSchedule::Fights(ahead, next, fight.Sec, burst);
    // The tank stands with a part of its gather and goes for the rest: the cooldowns wait until all of it stands.
    BotLustSchedule::Fight const rest = boss || bossPull ? BotLustSchedule::Fight() : BotLustSchedule::RestOf(gather, health, forced, named, ahead, next, burst);
    if (!rest.Creatures || rest.Worth < config.BurstRestGrow * state.BurstNow)
        state.BurstRestMs = 0;
    else
    {
        if (!state.BurstRestMs)
            state.BurstRestMs = now ? now : 1;
        if (double(getMSTimeDiff(state.BurstRestMs, now)) < config.BurstRestMaxSec * 1000.0)
            state.BurstLater.insert(state.BurstLater.begin(), rest);
    }
    // The pack is brought to its boss: the cooldowns wait for him, no longer than his opening can take.
    if (state.BurstLater.empty() || !state.BurstLater.front().Joins)
        state.BurstJoinMs = 0;
    else
    {
        if (!state.BurstJoinMs)
            state.BurstJoinMs = now ? now : 1;
        if (double(getMSTimeDiff(state.BurstJoinMs, now)) >= config.BurstJoinMaxSec * 1000.0)
            state.BurstLater.front().Joins = false;
    }
    if (auto const gathered = std::find_if(state.BurstLater.begin(), state.BurstLater.end(), IsGather); gathered != state.BurstLater.end())
        if (auto const pull = std::find_if(ahead.begin(), ahead.end(), [&](BotLustSchedule::Pull const& one) { return one.Number == gathered->Pull; }); pull != ahead.end())
        {
            state.GatherX = pull->X;
            state.GatherY = pull->Y;
        }
    // Asked over whole gathers: one the party trims stands no later for it, and the haste is spent on it all the same.
    BotLustSchedule::Party whole = next;
    whole.Taken = 0;
    std::vector<BotLustSchedule::Fight> const wholeLater = BotLustSchedule::Fights(ahead, whole, fight.Sec, config);
    state.Ahead = wholeLater;
    state.AheadMs = now ? now : 1;
    // The named pull of the gather the party fights: once the cooldowns wait no more for the rest of it, this stand is the haste's.
    bool const restWaits = state.BurstRestMs && double(getMSTimeDiff(state.BurstRestMs, now)) < config.BurstRestMaxSec * 1000.0;
    bool const namedNow = named || (!restWaits && BotLustSchedule::NamedAhead(gather, ahead));
    bool const potionKept = BotLustSchedule::KeptForNamed(namedNow, wholeLater, config.PotionSec)
        || (!boss && BotLustSchedule::PotionKept(fight.Worth, BotLustSchedule::Fights(ahead, next, fight.Sec, config), config));
    bool const burstWaits = BotLustSchedule::BurstWaits(false, false, state.BurstNow, state.BurstLater, DEFAULT_BURST_SEC, config);
    if (uint32 const answer = (burstWaits ? 1 : 0) | (potionKept ? 2 : 0); answer != state.LoggedBurst && tank)
    {
        state.LoggedBurst = answer;
        BotLustSchedule::Fight const front = state.BurstLater.empty() ? BotLustSchedule::Fight() : state.BurstLater.front();
        BotEvent("Combat", "controller", "burst_schedule").Bot(tank).By("framework").UInt("party", group->GetGUID().GetCounter())
            .Str("result", burstWaits ? "hold" : "cast").Int("potion_kept", potionKept ? 1 : 0).UInt("creatures", fight.Creatures)
            .Int("boss", boss ? 1 : 0).Real("fight_s", fight.Sec).Real("worth", state.BurstNow).UInt("next_pull", front.Pull)
            .UInt("next_creatures", front.Creatures).Bool("rest", state.BurstRestMs != 0).Bool("joins", front.Joins).Real("next_in_s", state.BurstLater.empty() ? -1.0 : front.InSec)
            .Real("next_worth", front.Worth).Emit();
    }
    if (planned)
    {
        state.PotionWaits = potionKept;
        return plannedVictim;
    }
    if (readyInSec < 0.0)
    {
        state.Hold = false;
        state.Granted = true;
        state.PotionWaits = potionKept;
        return nullptr;
    }

    BotLustSchedule::Config const haste = BotLustSchedule::HasteConfig(config);
    fight.Worth = BotLustSchedule::Worth(health, party, boss, forced, namedNow, haste);
    std::vector<BotLustSchedule::Fight> const later = BotLustSchedule::Fights(ahead, party, fight.Sec, haste);
    BotLustSchedule::Decision const decision = BotLustSchedule::Decide(fight, later, readyInSec, haste);

    bool const ready = readyInSec <= 0.0;
    // A held fight dwindles as its creatures die and the fights ahead with it: only one that grew is a new question.
    bool const kept = BotLustSchedule::KeptForNamed(namedNow, wholeLater, config.SatedSec);
    bool const cast = decision.Cast && !kept && (state.HeldWorth <= 0.0 || fight.Worth >= state.HeldWorth * config.GrowFactor);
    // What a named pull further on keeps says nothing of this fight's own worth.
    if (ready && !kept)
        state.HeldWorth = cast ? 0.0 : std::max(state.HeldWorth, fight.Worth);
    state.Hold = ready && !cast;
    state.Granted = cast;
    state.PotionWaits = !cast && (potionKept || BotLustSchedule::PotionWaits(fight.Worth, decision.NextInSec, decision.NextWorth, config));

    uint32 const answer = (ready ? 1 : 0) | (cast ? 2 : 0) | (state.PotionWaits ? 4 : 0);
    if (answer != state.LoggedAnswer || decision.NextPull != state.LoggedNext)
    {
        state.LoggedAnswer = answer;
        state.LoggedNext = decision.NextPull;
        if (tank)
            BotEvent("Combat", "controller", "lust_schedule").Bot(tank).By("framework").UInt("party", group->GetGUID().GetCounter())
                .Str("result", cast ? "cast" : ready ? "hold" : "not_ready").Real("ready_in_s", readyInSec).UInt("creatures", fight.Creatures)
                .Int("boss", boss ? 1 : 0).Int("forced", forced ? 1 : 0).Real("fight_s", fight.Sec).Real("worth", fight.Worth)
                .Real("cast_worth", decision.CastWorth).Real("hold_worth", decision.HoldWorth).UInt("next_pull", decision.NextPull)
                .Real("next_in_s", decision.NextInSec).Real("next_worth", decision.NextWorth).Real("pace", party.Pace)
                .UInt("taken", party.Taken).Real("damage", party.Damage).Int("potion_waits", state.PotionWaits ? 1 : 0).Bool("kept_for_named", kept).Emit();
    }
    return cast && !bossPull ? victim : nullptr;
}

bool BotLustOrders::Holds(BotInstanceController& controller, ObjectGuid group)
{
    auto const it = controller.ResourceBoard().Lust.Schedules.find(group);
    return it != controller.ResourceBoard().Lust.Schedules.end() && it->second.Hold;
}

bool BotLustOrders::Grants(BotInstanceController& controller, ObjectGuid group)
{
    auto const it = controller.ResourceBoard().Lust.Schedules.find(group);
    return it == controller.ResourceBoard().Lust.Schedules.end() || it->second.Granted;
}

bool BotLustOrders::PotionWaits(Player const* bot)
{
    if (std::optional<bool> const planned = BotBurstOrders::Holds(bot, BotBurstPlan::Action::DamagePotion, 0))
        return *planned;
    Group const* const group = bot->GetGroup();
    BotControllerRef const controller = group ? BotControllerRef::OfObject(bot) : BotControllerRef();
    if (!controller)
        return false;
    auto const it = controller->ResourceBoard().Lust.Schedules.find(group->GetGUID());
    return it != controller->ResourceBoard().Lust.Schedules.end() && it->second.PotionWaits;
}

bool BotLustOrders::BurstWaits(Player const* bot, uint32 spell)
{
    if (BotRootOrders::Keeps(bot, spell))
        return true;
    if (std::optional<bool> const planned = BotBurstOrders::Holds(bot, spell ? BotBurstPlan::Action::Spell : BotBurstPlan::Action::Trinket, spell))
        return *planned;
    Group const* const group = bot->GetGroup();
    BotControllerRef const controller = group ? BotControllerRef::OfObject(bot) : BotControllerRef();
    if (!controller)
        return false;
    auto const it = controller->ResourceBoard().Lust.Schedules.find(group->GetGUID());
    if (it == controller->ResourceBoard().Lust.Schedules.end())
        return false;
    SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
    return BotLustSchedule::BurstWaits(it->second.BurstSettles, it->second.BurstCloses, it->second.BurstNow, it->second.BurstLater, info ? CooldownSec(info, bot) : DEFAULT_BURST_SEC, {});
}

bool BotLustOrders::BurstOn(BotInstanceController& controller, ObjectGuid group, uint32 now)
{
    auto const it = controller.ResourceBoard().Lust.Schedules.find(group);
    if (it == controller.ResourceBoard().Lust.Schedules.end() || !it->second.FightMs || getMSTimeDiff(it->second.FightMs, now) > FIGHT_GAP_MS)
        return false;
    BotLustPlan::ScheduleState const& state = it->second;
    BotLustSchedule::Config const config;
    if (state.BurstCloses)
        return state.Fighting.size() >= config.BurstGatherCreatures;
    return state.BurstStandMs && double(getMSTimeDiff(state.BurstStandMs, now)) < config.BurstWindowSec * 1000.0;
}

double BotLustOrders::GatherInSec(BotInstanceController& controller, ObjectGuid group, uint32 now, float& x, float& y)
{
    auto const it = controller.ResourceBoard().Lust.Schedules.find(group);
    if (it == controller.ResourceBoard().Lust.Schedules.end() || !it->second.EvalMs)
        return -1.0;
    double const sinceSec = double(getMSTimeDiff(it->second.EvalMs, now)) / 1000.0;
    for (BotLustSchedule::Fight const& fight : it->second.BurstLater)
        if (IsGather(fight))
        {
            x = it->second.GatherX;
            y = it->second.GatherY;
            return sinceSec > fight.InSec + GATHER_LATE_SEC ? -1.0 : std::max(0.0, fight.InSec - sinceSec);
        }
    return -1.0;
}
