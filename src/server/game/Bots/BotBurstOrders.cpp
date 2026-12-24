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
#include "BotAI.h"
#include "BotConsumables.h"
#include "BotDungeonMgr.h"
#include "BotDungeonMgrInternal.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "GroupMgr.h"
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

namespace
{
    using BotBurstPlan::Action;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    constexpr BotBurstPlan::Config CONFIG;
    // A member that comes late to the window's fight still presses what is back soon after its next moment.
    constexpr BotBurstPlan::Config LATE_CONFIG{ .LateSec = 15.0 };
    // A closed record stays this long.
    constexpr uint32 KEEP_MS = 120000;
    constexpr double POTION_SEC = 300.0;
    constexpr float RANGED_REACH_YD = 40.0f;
    constexpr double CARRY_DRAW_SEC = 25.0;
    constexpr uint32 STAND_FRESH_MS = 2000;

    // Bloodlust, Heroism, Time Warp, Fury of the Aspects and the hunter pet's Primal Rage; and the exhaustion each form leaves.
    constexpr uint32 HASTE_AURAS[] = { 2825, 32182, 80353, 390386, 264667 };
    constexpr uint32 HASTE_CASTS[] = { 2825, 32182, 80353, 390386 };
    constexpr uint32 HASTE_EXHAUSTION[] = { 57724, 57723, 80354, 390435, 264689, 95809 };

    // The two Holy Armaments share one button: Holy Bulwark and Sacred Weapon take turns on it.
    constexpr uint32 SPELL_HOLY_ARMAMENTS = 432459;
    constexpr uint32 AURA_SACRED_WEAPON_NEXT = 432478;

    std::shared_mutex PlansLock;
    std::map<std::pair<uint32, uint32>, std::shared_ptr<BotBurstPlan::Plan const>> Plans;   // (map, route id) -> its plan; guarded by PlansLock

    std::shared_ptr<BotBurstPlan::Plan const> PlanOf(uint32 mapId, uint32 route)
    {
        std::shared_lock<std::shared_mutex> const guard(PlansLock);
        auto const it = Plans.find({ mapId, route });
        return it == Plans.end() ? nullptr : it->second;
    }

    uint32 SpecOf(Player const* bot) { return uint32(bot->GetPrimarySpecialization()); }

    template <std::size_t N>
    bool HasAny(Player const* player, uint32 const (&auras)[N])
    {
        return std::any_of(std::begin(auras), std::end(auras), [player](uint32 aura) { return player->HasAura(aura); });
    }

    std::vector<Player*> MembersOn(Group* group, Map const* map)
    {
        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
                members.push_back(member);
        return members;
    }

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
    BotBurstPlan::Cooldown CooldownOf(BotBurstOrders::PartyState const& party, Player const* bot, Action what, uint32 spell)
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
        else if (what == Action::DamagePotion)
            cooldown.Sec = POTION_SEC;
        if (what == Action::Spell && cooldown.Charges == 1)
            if (auto const it = party.Recoveries.find({ bot->GetGUID(), { uint8(what), spell } }); it != party.Recoveries.end() && it->second.LastSec > 0.0)
                cooldown.Sec = std::min(cooldown.Sec, std::max(it->second.LastSec, it->second.BeforeSec));
        return cooldown;
    }

    /// Keeps the time each of the party's planned spells took to come back.
    void WatchRecoveries(BotBurstOrders::PartyState& party, std::vector<Player*> const& members, uint32 now)
    {
        for (Player const* const member : members)
        {
            uint32 const spec = SpecOf(member);
            std::set<uint32> seen;
            for (BotBurstPlan::Window const& window : party.Plan->Windows)
                for (BotBurstPlan::Step const& step : window.Steps)
                {
                    if (step.Spec != spec || step.What != Action::Spell)
                        continue;
                    uint32 const spell = step.Spell;
                    SpellInfo const* const info = seen.insert(spell).second ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
                    if (!info)
                        continue;
                    BotBurstOrders::Recovery& recovery = party.Recoveries[{ member->GetGUID(), { uint8(Action::Spell), spell } }];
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
                if (!creature || !creature->IsAlive() || !BotDungeonMgr::FightsParty(creature, group))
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
            party.Bosses.clear();
            return;
        }
        for (uint32 const boss : bosses)
            party.Bosses.try_emplace(boss, now);
        party.Fighting = pulls;
        BotBurstPlan::Standing standing;
        standing.Held = run.Chain.StandAtMs != 0;
        standing.Stands = fresh && schedule->second.Stands && !(run.Chain.ChainGathering && !run.Chain.StandAtMs && !run.Pull.WalkCollapseMs);
        BotTargetPlan::Lane const targets = controller.TargetLane();
        standing.Summoner = targets.IsSummoner(group->GetGUID(), targets.PriorityOf(group->GetGUID()));
        standing.RestMs = fresh && schedule->second.BurstRestMs ? std::max(1u, getMSTimeDiff(schedule->second.BurstRestMs, now)) : 0;
        standing.RestMaxMs = uint32(BotLustSchedule::Config().BurstRestMaxSec * 1000.0);
        std::set<uint32> gathers;
        for (BotDungeonRoute::Pull const& pull : route.Pulls)
            if (pulls.count(pull.Number))
                for (uint64 const spawn : pull.Spawns)
                    if (uint32 const gather = sBotDungeonMgr->PullChainOf(run.MapId, run.PullRoute.RouteId, spawn))
                        gathers.insert(gather);
        for (BotDungeonRoute::Pull const& pull : route.Pulls)
            if (std::any_of(pull.Spawns.begin(), pull.Spawns.end(), [&](uint64 spawn)
                { return gathers.count(sBotDungeonMgr->PullChainOf(run.MapId, run.PullRoute.RouteId, spawn)) != 0; }))
                standing.Gather.insert(pull.Number);
        standing.Fighting = std::move(pulls);
        // The stand's moment is when the tank took it, unless the party waited there for more of the gather.
        uint32 const sinceMs = run.Chain.StandAtMs && getMSTimeDiff(run.Chain.StandAtMs, now) < STAND_FRESH_MS ? run.Chain.StandAtMs : now;
        for (uint32 const pull : BotBurstPlan::StandingPulls(standing))
            (standing.Fighting.count(pull) ? party.Stands : party.Parts).try_emplace(pull, sinceMs);
    }

    /// The projected time of each window's anchor, from the lust lane's reading of the fights ahead.
    void ReadAhead(BotInstanceController& controller, BotBurstOrders::PartyState& party, ObjectGuid group, BotInstanceController::Run const& run)
    {
        auto const it = controller.ResourceBoard().Lust.Schedules.find(group);
        if (it == controller.ResourceBoard().Lust.Schedules.end() || !it->second.AheadMs || it->second.AheadMs == party.ProjectedMs)
            return;
        party.ProjectedMs = it->second.AheadMs;
        party.AnchorInSec.clear();
        // The walk with a pack to its boss, which the reading of the fights leaves out.
        auto const drawsInto = [&](uint32 boss)
        {
            auto const ready = run.Carry.Ready.find(boss);
            return (ready == run.Carry.Ready.end() || ready->second.IsEmpty()) && std::any_of(run.PullRoute.Route->Pulls.begin(), run.PullRoute.Route->Pulls.end(),
                [&](BotDungeonRoute::Pull const& pull) { return BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel) == boss; });
        };
        for (std::size_t i = 0; i < party.Plan->Windows.size(); ++i)
        {
            BotBurstPlan::Window const& window = party.Plan->Windows[i];
            for (BotLustSchedule::Fight const& fight : it->second.Ahead)
            {
                bool const boss = window.At == BotBurstPlan::Anchor::Boss;
                if (fight.Boss != boss || (boss ? fight.Pull != window.AnchorId : fight.Pull > window.AnchorId))
                    continue;
                // The last gather that begins at or before the route pull holds it.
                party.AnchorInSec[uint32(i)] = fight.InSec + (boss && drawsInto(fight.Pull) ? CARRY_DRAW_SEC : 0.0);
            }
        }
    }

    double StartsInSec(BotBurstOrders::PartyState const& party, std::size_t window, uint32 now)
    {
        auto const it = party.AnchorInSec.find(uint32(window));
        double const inSec = it == party.AnchorInSec.end() ? -1.0
            : std::max(0.0, it->second - getMSTimeDiff(party.ProjectedMs, now) / 1000.0);
        return BotBurstPlan::StartsInSec(party.Plan->Windows[window], party.Progress[window], inSec, now);
    }

    /// Whether a use of the press now would leave \a bot without it for the next window that names it.
    bool KeptForWindow(BotBurstOrders::PartyState const& party, Player const* bot, Action what, uint32 spell, uint32 now, BotBurstPlan::Config const& config = CONFIG)
    {
        uint32 const spec = SpecOf(bot);
        for (std::size_t i = 0; i < party.Plan->Windows.size(); ++i)
        {
            if (party.Progress[i].At != BotBurstPlan::Phase::Ahead && party.Progress[i].At != BotBurstPlan::Phase::Anchored)
                continue;
            // A stand no fight ahead leads to, and that does not fight now, lies behind the party.
            if (party.Progress[i].At == BotBurstPlan::Phase::Ahead && !party.Progress[i].Again && party.ProjectedMs && !party.AnchorInSec.count(uint32(i))
                && !(party.Plan->Windows[i].At == BotBurstPlan::Anchor::Stand && party.Fighting.count(party.Plan->Windows[i].AnchorId)))
                continue;
            for (BotBurstPlan::Step const& step : party.Plan->Windows[i].Steps)
                if (step.Spec == spec && step.What == what && (what != Action::Spell || step.Spell == spell))
                    return BotBurstPlan::Keeps(step, StartsInSec(party, i, now), CooldownOf(party, bot, what, spell), config);
        }
        return false;
    }

    bool PlansPress(BotBurstPlan::Plan const& plan, uint32 spec, Action what, uint32 spell)
    {
        for (BotBurstPlan::Window const& window : plan.Windows)
            for (BotBurstPlan::Step const& step : window.Steps)
                if (step.Spec == spec && step.What == what && (what != Action::Spell || step.Spell == spell))
                    return true;
        return false;
    }

    /// The party of \a bot's group on \a controller while it follows a plan, null without one.
    BotBurstOrders::PartyState* PartyOf(BotInstanceController& controller, ObjectGuid group)
    {
        auto const it = controller.ResourceBoard().Burst.Parties.find(group);
        return it != controller.ResourceBoard().Burst.Parties.end() && it->second.Plan && !it->second.Progress.empty() ? &it->second : nullptr;
    }

    BotControllerRef ControllerOf(Player const* bot)
    {
        return bot->GetGroup() && bot->GetMap() && bot->GetMap()->IsDungeon() && !bot->GetMap()->IsRaid() ? BotControllerRef::OfObject(bot) : BotControllerRef();
    }

    void WindowRow(BotBurstOrders::PartyState const& party, std::size_t index, Player const* tank, ObjectGuid group, char const* result, uint32 now)
    {
        BotBurstPlan::Window const& window = party.Plan->Windows[index];
        BotBurstPlan::Progress const& progress = party.Progress[index];
        BotEvent("Group", "controller", "burst_window").Bot(tank).By("framework").UInt("party", group.GetCounter()).Str("result", result)
            .UInt("window", window.Number).Str("anchor", BotBurstPlan::AnchorName(window.At)).UInt("anchor_id", window.AnchorId)
            .Real("anchor_s", window.AnchorMs / 1000.0).UInt("opening", progress.Openings)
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

    void IssueStep(BotOrder::Board& board, BotBurstPlan::Window const& window, BotBurstPlan::Step const& step, Player const* member, ObjectGuid group,
        uint32 startMs, bool again, uint32 now)
    {
        Order order;
        order.Kind = OrderKind::Burst;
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
        order.Burst.DeadlineMs = BotBurstPlan::DeadlineOf(order.Burst.FireAtMs, 0, CONFIG);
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
    void CancelOrders(BotOrder::Board& board, ObjectGuid group, Pick pick, uint32 now)
    {
        std::vector<uint64> ids;
        for (Order const& order : board.Of(OrderKind::Burst))
            if (order.Party == group && BotOrder::IsUnfired(order.State) && pick(order))
                ids.push_back(order.Id);
        for (uint64 const id : ids)
            Close(board, id, OrderState::Cancelled, Reason::WindowClosed, now);
    }

    /// What keeps \a member from the order's press for good, or None: the spell or item it does not have, a cooldown that outlasts the tries.
    Reason Impossible(BotBurstOrders::PartyState const& party, Player const* member, Order const& order, uint32 now)
    {
        Action const what = Action(order.Burst.Action);
        double const leftSec = std::max<int64>(0, BotOrder::Diff(order.Burst.DeadlineMs, now)) / 1000.0;
        if (what == Action::Spell)
        {
            if (!member->HasSpell(order.Spell))
                return Reason::NotKnown;
            BotBurstPlan::Cooldown const cooldown = CooldownOf(party, member, what, order.Spell);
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

    /// Why \a member's order ran out.
    Reason RanOut(BotInstanceController& controller, Map* map, Player* member, Order const& order)
    {
        if (!member->IsAlive())
            return Reason::Dead;
        if (member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        if (!InReach(controller, map, member, order.Party))
            return Reason::Range;
        return order.Burst.Held == "combo_points" ? Reason::Resource : Action(order.Burst.Action) == Action::DamagePotion ? Reason::Cooldown : Reason::Deadline;
    }

    void Sweep(BotInstanceController& controller, BotOrder::Board& board, BotBurstOrders::PartyState& party, Map* map, ObjectGuid group, uint32 now)
    {
        struct Result { uint64 Id; OrderState State; Reason Why; };
        std::vector<Result> results;
        std::map<ObjectGuid, std::pair<bool, uint32>> before;       // the member's spells before: one still open, else when the last one closed
        std::vector<std::pair<uint64, uint32>> deadlines;
        std::vector<Order const*> orders;
        for (Order const& order : board.Of(OrderKind::Burst))
            if (order.Party == group)
                orders.push_back(&order);
        std::stable_sort(orders.begin(), orders.end(), [](Order const* a, Order const* b) { return BotOrder::After(b->Burst.FireAtMs, a->Burst.FireAtMs); });
        for (Order const* const order : orders)
        {
            auto& [waits, freeMs] = before[order->Bot];
            bool const unfired = BotOrder::IsUnfired(order->State);
            bool stays = unfired;
            if (unfired)
            {
                Player* const member = ObjectAccessor::GetPlayer(map, order->Bot);
                Action const what = Action(order->Burst.Action);
                uint32 const deadline = BotBurstPlan::DeadlineOf(order->Burst.FireAtMs, what == Action::RaidHaste ? 0 : freeMs, CONFIG);
                if (deadline != order->Burst.DeadlineMs)
                    deadlines.emplace_back(order->Id, deadline);
                std::optional<Result> result;
                if (!member)
                    result = Result{ order->Id, OrderState::Cancelled, Reason::TargetGone };
                else if (what == Action::RaidHaste && HasAny(member, HASTE_AURAS))
                    result = Result{ order->Id, OrderState::Fired, Reason::None };
                else if (Reason const never = Impossible(party, member, *order, now); never != Reason::None && !BotOrder::After(order->Burst.FireAtMs, now))
                    result = Result{ order->Id, OrderState::Refused, never };
                else if ((!waits || what == Action::RaidHaste) && BotOrder::After(now, deadline))
                    result = Result{ order->Id, OrderState::Expired, RanOut(controller, map, member, *order) };
                if (result)
                {
                    if (result->State == OrderState::Expired && (result->Why == Reason::Dead || result->Why == Reason::Range))
                        party.Missed[{ order->Bot, { order->Burst.Window, order->Burst.Step } }] = result->Why == Reason::Range;
                    results.push_back(*result);
                    stays = false;
                }
            }
            if (Action(order->Burst.Action) == Action::Spell)
            {
                waits = waits || stays;
                freeMs = stays ? 0 : unfired ? now : order->StateMs;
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
            return order.Kind == OrderKind::Burst && order.Party == group && !BotOrder::IsUnfired(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
        });
    }

    /// The orders of the steps members lost: of a member on its way, as it reaches the fight while the window is open; of a dead one, at a
    /// stand no window opens at (\a stand). What a window ahead needs stays with it.
    void OrderMissed(BotInstanceController& controller, BotOrder::Board& board, BotBurstOrders::PartyState& party, Map* map, ObjectGuid group, bool stand, uint32 now)
    {
        std::erase_if(party.Missed, [&](auto const& missed)
        {
            auto const& [bot, place] = missed.first;
            bool const away = missed.second;
            std::size_t index = 0;
            while (index < party.Plan->Windows.size() && party.Plan->Windows[index].Number != place.first)
                ++index;
            Player* const member = ObjectAccessor::GetPlayer(map, bot);
            if (!member || index == party.Plan->Windows.size() || (away && party.Progress[index].At != BotBurstPlan::Phase::Open))
                return true;
            if (away ? !member->IsAlive() || !InReach(controller, map, member, group) : !stand)
                return false;
            BotBurstPlan::Window const& window = party.Plan->Windows[index];
            auto const step = std::find_if(window.Steps.begin(), window.Steps.end(), [&](auto const& one) { return one.Spec == SpecOf(member) && one.Number == place.second; });
            if (step != window.Steps.end() && member->IsAlive()
                && !KeptForWindow(party, member, step->What, step->Spell, now, away ? LATE_CONFIG : CONFIG))
                IssueStep(board, window, *step, member, group, now - step->OffsetMs, true, now);
            return true;
        });
    }

    void PlanParty(BotInstanceController& controller, Map* map, Group* group, BotInstanceController::Run const& run, uint32 now)
    {
        ObjectGuid const guid = group->GetGUID();
        std::map<ObjectGuid, BotBurstOrders::PartyState>& parties = controller.ResourceBoard().Burst.Parties;
        std::shared_ptr<BotBurstPlan::Plan const> const plan = run.PullRoute.Route && run.PullRoute.KeyLevel ? PlanOf(run.MapId, run.PullRoute.RouteId) : nullptr;
        if (!plan)
        {
            parties.erase(guid);
            return;
        }
        BotBurstOrders::PartyState& party = parties[guid];
        if (party.MapId != run.MapId || party.RouteId != run.PullRoute.RouteId || party.Plan != plan)
        {
            party = BotBurstOrders::PartyState();
            party.MapId = run.MapId;
            party.RouteId = run.PullRoute.RouteId;
            party.Plan = plan;
        }
        party.Progress.resize(plan->Windows.size());

        BotOrder::Board& board = controller.OrderBoard();
        std::vector<Player*> const members = MembersOn(group, map);
        Player const* tank = ObjectAccessor::GetPlayer(map, run.Tank);
        if (members.empty())
            return;
        if (!tank)
            tank = members.front();
        WatchRecoveries(party, members, now);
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
            party.Bosses.clear();
            if (!facts.Wiped)
                return;
        }

        bool opened = false;
        for (BotBurstPlan::Change const& change : BotBurstPlan::Advance(*plan, party.Progress, facts, CONFIG))
        {
            BotBurstPlan::Window const& window = plan->Windows[change.Window];
            BotBurstPlan::Progress const& progress = party.Progress[change.Window];
            WindowRow(party, change.Window, tank, guid, BotBurstPlan::EventName(change.What), now);
            if (change.What != BotBurstPlan::Event::Opened)
            {
                CancelOrders(board, guid, [&](Order const& order) { return order.Burst.Window == window.Number; }, now);
                continue;
            }
            opened = true;
            std::erase_if(party.Missed, [&](auto const& missed)
            {
                Player const* const member = ObjectAccessor::GetPlayer(map, missed.first.first);
                auto const of = std::find_if(plan->Windows.begin(), plan->Windows.end(), [&](auto const& one) { return one.Number == missed.first.second.first; });
                if (!missed.second || !member || of == plan->Windows.end())
                    return true;
                auto const lost = std::find_if(of->Steps.begin(), of->Steps.end(), [&](auto const& one) { return one.Spec == SpecOf(member) && one.Number == missed.first.second.second; });
                return lost == of->Steps.end() || std::any_of(window.Steps.begin(), window.Steps.end(), [&](BotBurstPlan::Step const& step)
                    { return step.Spec == lost->Spec && step.What == lost->What && step.Spell == lost->Spell; });
            });
            // What the window before still has out goes on by its own times, except a press this one names again.
            CancelOrders(board, guid, [&](Order const& order)
            {
                Player const* const member = ObjectAccessor::GetPlayer(map, order.Bot);
                return !member || std::any_of(window.Steps.begin(), window.Steps.end(), [&](BotBurstPlan::Step const& step)
                    { return step.Spec == SpecOf(member) && step.What == Action(order.Burst.Action) && step.Spell == order.Spell; });
            }, now);
            std::map<std::pair<uint32, uint32>, std::set<ObjectGuid>> taken;
            for (std::size_t copy = 0; copy < members.size(); ++copy)
                for (BotBurstPlan::Step const& step : window.Steps)
                {
                    std::set<ObjectGuid>& by = taken[{ step.Spec, step.Number }];
                    if (step.What == Action::RaidHaste && !by.empty())
                        continue;
                    if (Player const* const member = ExecutorOf(step, members, by))
                    {
                        by.insert(member->GetGUID());
                        IssueStep(board, window, step, member, guid, progress.StartMs, progress.Openings > 1, now);
                    }
                }
        }
        bool stand = false;
        if (opened)
            party.MissedStandMs = now;
        else if (!party.Stands.empty())
        {
            uint32 const standMs = std::max_element(party.Stands.begin(), party.Stands.end(), [](auto const& a, auto const& b) { return BotOrder::After(b.second, a.second); })->second;
            stand = !party.MissedStandMs || BotOrder::After(standMs, party.MissedStandMs);
            if (stand)
                party.MissedStandMs = standMs;
        }
        OrderMissed(controller, board, party, map, guid, stand, now);
        Sweep(controller, board, party, map, guid, now);
    }
}

void BotBurstOrders::Load(bool reload)
{
    std::map<std::pair<uint32, uint32>, BotBurstPlan::Plan> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_BURST)))
    {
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
                window.AnchorMs = fields[5].GetUInt32() * 1000;
                plan.Windows.push_back(std::move(window));
            }
            BotBurstPlan::Step step;
            step.Spec = fields[6].GetUInt32();
            step.Number = fields[7].GetUInt32();
            step.What = Action(std::min<uint8>(fields[8].GetUInt8(), uint8(Action::RaidHaste)));
            step.Spell = fields[9].GetUInt32();
            step.OffsetMs = fields[10].GetUInt32();
            plan.Windows.back().Steps.push_back(step);
            ++rows;
        } while (result->NextRow());
    }
    std::map<std::pair<uint32, uint32>, std::shared_ptr<BotBurstPlan::Plan const>> plans;
    std::size_t windows = 0;
    for (auto& [key, plan] : fresh)
    {
        windows += plan.Windows.size();
        plans.emplace(key, std::make_shared<BotBurstPlan::Plan const>(std::move(plan)));
    }
    std::size_t const routes = plans.size();
    {
        std::unique_lock<std::shared_mutex> const guard(PlansLock);
        Plans.swap(plans);
    }
    BotEvent("Debug", "startup", "burst_plans").Str("phase", reload ? "reload" : "startup").UInt("steps", rows).UInt("windows", windows)
        .UInt("routes", routes).By(reload ? "gm" : "framework").Emit();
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
    PartyState const* const party = PartyOf(controller, group);
    if (!party || !party->Plan->HasAction(Action::RaidHaste))
        return std::nullopt;
    uint32 const now = getMSTime();
    for (Order const& order : controller.OrderBoard().Of(OrderKind::Burst))
        if (order.Party == group && Action(order.Burst.Action) == Action::RaidHaste && BotOrder::IsUnfired(order.State) && !BotOrder::After(order.Burst.FireAtMs, now))
            return true;
    return false;
}

std::optional<bool> BotBurstOrders::Holds(Player const* bot, Action what, uint32 spell)
{
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller)
        return std::nullopt;
    PartyState const* const party = PartyOf(*controller, bot->GetGroup()->GetGUID());
    if (!party || !PlansPress(*party->Plan, SpecOf(bot), what, spell))
        return std::nullopt;
    // What keeps a member alive is not kept: Holy Bulwark while the button of both armaments gives it, a healer's trinket.
    if ((what == Action::Spell && spell == SPELL_HOLY_ARMAMENTS && !bot->HasAura(AURA_SACRED_WEAPON_NEXT))
        || (what == Action::Trinket && sBotRotationMgr->IsPartyHealer(bot)))
        return false;
    uint32 const now = getMSTime();
    for (Order const& order : controller->OrderBoard().Of(OrderKind::Burst))
        if (order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && Action(order.Burst.Action) == what && (what != Action::Spell || order.Spell == spell))
            return !BotOrder::After(order.Burst.FireAtMs, now + CONFIG.EarlyMs)
                || !BotBurstPlan::BackAfterUse(CooldownOf(*party, bot, what, spell), BotOrder::Diff(order.Burst.FireAtMs, now) / 1000.0, CONFIG);
    return KeptForWindow(*party, bot, what, spell, now);
}

uint32 BotBurstOrders::LeftShort(Player const* bot, SpellInfo const* cast)
{
    struct Near { uint32 Spell; uint32 InMs; };
    std::vector<Near> steps;
    {
        BotControllerRef const controller = ControllerOf(bot);
        if (!controller || !PartyOf(*controller, bot->GetGroup()->GetGUID()))
            return 0;
        uint32 const now = getMSTime();
        for (Order const& order : controller->OrderBoard().Of(OrderKind::Burst))
        {
            if (order.Bot != bot->GetGUID() || !order.Spell || !BotOrder::IsUnfired(order.State))
                continue;
            if (order.Spell == cast->Id)
                return 0;
            if (int64 const inMs = BotOrder::Diff(order.Burst.FireAtMs, now); inMs <= int64(CONFIG.PrepareMs))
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

std::vector<BotBurstOrders::Press> BotBurstOrders::DueOf(Player const* bot)
{
    std::vector<Press> due;
    BotControllerRef const controller = ControllerOf(bot);
    if (!controller)
        return due;
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller->OrderBoard();
    std::vector<BotBurstPlan::Pending> pending;
    std::vector<uint64> issued;
    for (Order const& order : board.Of(OrderKind::Burst))
    {
        if (order.Bot != bot->GetGUID() || !BotOrder::IsUnfired(order.State))
            continue;
        if (order.State == OrderState::Issued)
            issued.push_back(order.Id);
        if (Action(order.Burst.Action) != Action::RaidHaste)
        {
            SpellInfo const* const info = order.Spell ? sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE) : nullptr;
            pending.push_back({ order.Id, Action(order.Burst.Action), order.Spell, order.Burst.FireAtMs, order.Burst.DeadlineMs,
                info ? BotRotationDetail::ReadyInMs(bot, info) : 0 });
        }
    }
    std::stable_sort(pending.begin(), pending.end(), [](BotBurstPlan::Pending const& a, BotBurstPlan::Pending const& b) { return BotOrder::After(b.FireAtMs, a.FireAtMs); });
    for (uint64 const id : issued)
        board.Ack(id, Reason::None, now);
    if (!issued.empty())
        BotOrder::EmitChanges(board, bot->GetMap());
    PartyState const* const party = PartyOf(*controller, bot->GetGroup()->GetGUID());
    for (BotBurstPlan::Pending const* const step : BotBurstPlan::Due(pending, now, CONFIG))
    {
        Order const* const order = board.Find(step->Id);
        bool const stand = party && std::any_of(party->Plan->Windows.begin(), party->Plan->Windows.end(), [&](BotBurstPlan::Window const& window)
            { return window.Number == order->Burst.Window && window.At == BotBurstPlan::Anchor::Stand; });
        due.push_back({ step->Id, step->What, step->Spell, uint32(std::max<int64>(0, BotOrder::Diff(now, step->FireAtMs))), stand });
    }
    return due;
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
    uint64 id = 0;
    for (Order const& order : board.Of(OrderKind::Burst))
        if (!id && order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && Action(order.Burst.Action) == what && (what != Action::Spell || order.Spell == spell)
            && !BotOrder::After(order.Burst.FireAtMs, now + CONFIG.EarlyMs))
            id = order.Id;
    Order* const order = id ? board.Find(id) : nullptr;
    if (!order)
        return;
    order->Burst.FiredMs = now;
    order->Burst.Own = own;
    if (!order->Spell)
        order->Spell = spell;
    board.SetState(*order, OrderState::Fired, Reason::None, now);
    BotOrder::EmitChanges(board, bot->GetMap());
}
