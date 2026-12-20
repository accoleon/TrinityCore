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

#ifndef TRINITYCORE_BOT_RESOURCE_PLANNER_H
#define TRINITYCORE_BOT_RESOURCE_PLANNER_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

/// The battle res lane of the instance's order board (`BotOrder::Board`): which member raises which dead member while an
/// encounter is in progress, within the encounter's combat resurrection charges.
///
/// A dead member of a planned party is a need. Needs are taken tank first, then healer, then damage dealer, the earliest
/// death first within a role. A need waits while the member lies in a lasting hazard (it would die again at once), and
/// while no charge is left: the charges the open orders and the pending resurrect requests hold are counted against the
/// encounter's charges, so the orders never ask for more raises than the encounter can pay for. The raiser is a member
/// with a battle res ready that reaches the corpse, a damage dealer before a healer before a tank (the healing rotation
/// and the boss are kept), not busy with another kind's order and not failed on this need before.
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the executor
/// (the raiser's tick) acknowledges and casts, and the resurrect answer reports the outcome. Times are
/// `GameTime::GetGameTimeMS()` milliseconds.
namespace BotBattleResPlan
{
    using BotOrder::After;
    using BotOrder::Change;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::MemberRole;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    /// One member that may raise.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        ObjectGuid Party;
        MemberRole Role = MemberRole::Damage;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or silenced
        uint32 Spell = 0;               // its battle res (0: none)
        uint32 ReadyInMs = 0;           // 0: ready now
        std::vector<ObjectGuid> InReach;    // the dead members its battle res reaches now (range and line of sight)
    };

    /// One dead member.
    struct Dead
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        MemberRole Role = MemberRole::Damage;
        uint32 DiedMs = 0;
        bool InHazard = false;          // the corpse lies in a lasting hazard (a harmful liquid, a ground effect)
        bool Requested = false;         // a resurrect request is pending on it
        bool Needed = true;             // a battle res is planned for it (in a keystone run's trash fight: a tank or healer)
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        bool Encounter = false;         // a battle res window is open: an encounter of the instance is in progress, or a
                                        // party of a keystone run (whose charges are the whole dungeon's) is in combat
        uint32 Charges = 0;             // its combat resurrection charges now
        std::vector<ObjectGuid> Parties;
        std::vector<Agent> Agents;
        std::vector<Dead> Dead;
        std::vector<ObjectGuid> Living;     // the planned parties' living members

        Agent const* FindAgent(ObjectGuid bot) const;
        BotBattleResPlan::Dead const* FindDead(ObjectGuid guid) const;
        bool IsLiving(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this: refused{unknown}
        uint32 FireTimeoutMs = 4000;    // an accepted order not cast this long: the executor refuses it{busy}
        uint32 OutcomeMs = 15000;       // a fired order whose target is not up this long: missed{no_outcome}
        uint32 KeepMs = 120000;         // a closed record stays this long
    };

    /// A need the plan held back, and why (hazard, no charge, or no raiser).
    struct Held
    {
        ObjectGuid Target;
        std::string Name;
        ObjectGuid Party;
        MemberRole Role = MemberRole::Damage;
        uint32 DiedMs = 0;
        Reason Why = Reason::None;
    };

    struct State
    {
        std::vector<ObjectGuid> Parties;            // bot-state: owner State
        std::map<ObjectGuid, uint32> DeadSince;     // bot-state: owner State - when each dead member was first seen dead
        std::vector<std::pair<ObjectGuid, uint32>> HeldLogged;  // bot-state: owner State - (member, reason) held rows written
    };

    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::BattleRes); }
        Order* Find(uint64 id);
        State& Own() { return _state; }

        /// \a bot's battle res \a spell was cast at \a target (SPELL_CAST_OK): its unfired order on that target -> Fired.
        /// With no such order an `Own` record is added (fired; it holds a charge until its outcome). Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
            uint32 spell, uint32 nowMs);
        /// The resurrect answer: \a target accepted (or declined) \a raiser's request.
        void Outcome(ObjectGuid raiser, ObjectGuid target, bool accepted, uint32 nowMs);

        /// The controller's sweep: ack timeouts, raisers gone or dead, targets up or gone, the encounter's end, fired orders
        /// with no outcome.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders and keeps the parties it planned.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders);

        /// The charges held now: open orders (unfired, or fired with no outcome) and pending requests no order holds.
        uint32 InFlight(Snapshot const& snapshot) const;
        /// The unfired order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const;
        /// The open order (unfired, or fired with no outcome) on \a target (null: none).
        Order const* OpenOrderOn(ObjectGuid target) const;
        bool Planned(ObjectGuid party) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// The new orders: the needs in role order (tank, healer, damage dealer; the earliest death first), each given to the
    /// best raiser while a charge is left. \a held receives the needs held back and why.
    std::vector<Order> PlanBattleRes(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Held>& held);
}

/// The defensive lane of the instance's order board: a member's own defensive timed to a predicted hit.
///
/// A predicted hit is a timeline ability that would leave the member below the timeline's floor (its projection is deadly
/// by that ability once the claimed externals are walked in). A hit no external covers (an external's aura, or an open
/// external order on the member) gets one order to the member itself: the defensive of its own `self_deadly` rows that is
/// ready by the fire time, the one that comes back soonest first (the longer ones are kept for the next hit), fired so its
/// aura stands when the hit lands. The rows' own `self_deadly` cast stays the fallback: it waits while the member holds
/// an open order and answers again once an order is refused, expires or is cancelled.
///
/// Each hit is watched to two seconds past its landing: the member's lowest health in that window is the hit's result.
namespace BotDefensivePlan
{
    using BotOrder::After;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    struct Defensive
    {
        uint32 Spell = 0;
        uint32 ReadyInMs = 0;           // 0: ready now
        uint32 DurationMs = 0;          // its aura's length (0: none in its data)
        uint32 RecoveryMs = 0;          // its cooldown
        uint32 StandsUntilMs = 0;       // its aura stands on the member until then (0: not standing)
    };

    /// One predicted hit on a member.
    struct Hit
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 LandMs = 0;
        float ProjectedPct = 100.0f;    // the member's projected lowest health with no defensive
    };

    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        bool Alive = true;
        float HealthPct = 100.0f;
        uint32 CoveredUntilMs = 0;      // an external's aura stands, or an external order is open on it, until then (0: none)
        std::vector<Defensive> Defensives;
        std::vector<Hit> Hits;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;
        std::vector<Member> Members;

        Member const* FindMember(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this: refused{unknown}
        uint32 LeadMs = 1500;           // the defensive is fired this long before the hit lands (less for a short aura)
        uint32 MinLeadMs = 300;         // ... and never later than this before it
        uint32 SameHitMs = 1500;        // two predictions of one caster's ability on one member this close are one hit
        uint32 NeedHoldMs = 1200;       // a hit no longer predicted is kept this long
        uint32 OutcomeMs = 1500;        // a fired order with no aura this long: missed{no_outcome}
        uint32 WatchMs = 2000;          // the hit's lowest health is watched to this long past the landing
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    /// One predicted hit the lane tracks, from its first prediction to the end of its watch.
    struct Need
    {
        ObjectGuid Party;
        ObjectGuid Member;
        std::string Name;
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 FirstMs = 0;
        uint32 LastMs = 0;              // last predicted
        uint32 LandMs = 0;
        float ProjectedPct = 100.0f;
        uint32 CoveredUntilMs = 0;      // an external covered the member when last seen
        bool OwnStanding = false;       // a defensive of the member's own already stood over the landing
        bool NoDefensive = false;       // the last plan found no defensive ready by the hit
        uint64 Order = 0;               // the last order given for it
        uint32 Orders = 0;              // the orders given for it
        float LowestPct = 100.0f;       // the member's lowest health from the first prediction to the watch's end
        bool Died = false;
        bool Reported = false;          // its result row is written
    };

    struct State
    {
        std::vector<Need> Needs;                    // bot-state: owner State
        std::vector<ObjectGuid> Parties;            // bot-state: owner State
    };

    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Defensive); }
        Order* Find(uint64 id);
        std::vector<Need>& Needs() { return _state.Needs; }
        std::vector<Need> const& Needs() const { return _state.Needs; }

        /// \a bot cast its defensive \a spell (SPELL_CAST_OK): its unfired order -> Fired (-> Landed when \a standing). With
        /// no such order an `Own` record is added. Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, bool standing, uint32 nowMs);

        /// The controller's sweep: the needs updated from the snapshot's hits and health, then ack timeouts, members dead or
        /// gone, covered or vanished hits, deadlines, outcomes.
        void Sweep(Snapshot const& snapshot, Config const& config);
        void Commit(Snapshot const& snapshot, std::vector<Order> orders);

        /// The unfired order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const;
        /// Whether \a bot's own `self_deadly` rows wait for its order: it holds an unfired order, or a fired one whose hit has
        /// not landed yet.
        bool Holds(ObjectGuid bot, uint32 nowMs) const;
        bool Planned(ObjectGuid party) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// The new orders: one per hit that lands later than now, that no external covers, no defensive of the member stands
    /// over and no open order serves, to the member itself with the defensive ready by the fire time that comes back
    /// soonest (a spell refused on this hit before is skipped).
    std::vector<Order> PlanDefensives(Snapshot const& snapshot, Lane& lane, Config const& config);
}

/// The lust lane of the instance's order board: the raid's Bloodlust (or Heroism, Time Warp, Fury of the Aspects) cast by
/// one member at the pull plan's moment (`BotPullPlan`, its `Lust` entry), or, on the trash of a running Mythic Keystone,
/// at the moment a creature of a route pull the guide's `lust` lines name (`bot_dungeon_lust`) joins the party's pull.
///
/// One order per party and pull, to the member the plan's entry names, fired at the pull plus the entry's moment and by its
/// window's end. The member acknowledges it (or refuses: dead, stunned, silenced, the spell unknown or not back by the
/// moment, sated, out of the boss's reach); a refusal leaves the member out of the plan's lust entries and the re-plan names
/// another, whose order replaces the refused one. The cast fires the order; the raid haste aura seen on the party lands it.
/// While the party's plan holds a lust entry not yet spent, the rotation's own lust rows wait; once the window closes with
/// no lust they cast it as before. A lust the rotation (or another member) cast with no order is recorded as `Own`.
///
/// Times are `getMSTime()` milliseconds, the pull plan's clock. Nothing here reads the world.
namespace BotLustPlan
{
    using BotOrder::After;
    using BotOrder::Diff;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    /// One party with a pull plan.
    struct Party
    {
        ObjectGuid Guid;
        ObjectGuid Boss;
        uint32 BossEntry = 0;
        bool Engaged = false;
        uint32 PullMs = 0;              // the pull (Engaged)
        // The plan's lust entry (EntryId 0: none, or none left to cast).
        uint32 EntryId = 0;
        uint32 EntryAtMs = 0;           // its moment, from the pull
        uint32 EntryEndMs = 0;          // its window's end, from the pull
        ObjectGuid Bot;
        std::string BotName;
        uint32 Spell = 0;
        uint32 Candidates = 0;          // the members with a lust spell
        // The raid haste aura seen on the party this pull: its caster and spell, and the members carrying it.
        bool Spent = false;
        ObjectGuid SpentBy;
        std::string SpentByName;
        uint32 SpentSpell = 0;
        uint32 Buffed = 0;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<Party> Parties;

        Party const* FindParty(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this: refused{unknown}
        uint32 OutcomeMs = 1500;        // a fired order with no aura on the party this long: missed{no_outcome}
        uint32 KeepMs = 120000;         // a closed record stays this long
    };

    /// A party's trash pull in a running Mythic Keystone: from its first member in combat to the last out of it.
    struct KeystonePull
    {
        uint32 PullMs = 0;              // the first member in combat
        uint32 QualifiedMs = 0;         // from the pull, when a creature of a guide lust route pull joined it
        ObjectGuid Victim;              // that creature (the order's reach is measured to it)
        uint32 VictimEntry = 0;
        ObjectGuid Bot;                 // the member that casts the lust
        std::string BotName;
        uint32 Spell = 0;
    };

    struct State
    {
        std::vector<std::pair<ObjectGuid, uint32>> OwnRecorded;     // bot-state: owner State - (party, pull) whose lust has a record
        std::map<ObjectGuid, KeystonePull> KeystonePulls;           // bot-state: owner BotRotationMgr::PlanLustOrders - per party, its keystone trash pull
    };

    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Lust); }
        Order* Find(uint64 id);

        /// \a bot cast its lust \a spell (SPELL_CAST_OK) on its order: the unfired order -> Fired. Returns the order id (0: none).
        uint64 Fire(ObjectGuid bot, uint32 spell, uint32 nowMs);

        /// The controller's sweep: ack timeouts, deadlines, the plan's end, the aura seen (Landed, or Cancelled{covered} for an
        /// unfired order), fired orders with no aura; and an `Own` record of a lust no order fired.
        void Sweep(Snapshot const& snapshot, Config const& config);
        void Commit(std::vector<Order> orders);

        /// The open order (unfired, or fired with no outcome) of \a party in the pull at \a pullMs (null: none).
        Order const* OpenOrderOf(ObjectGuid party, uint32 pullMs) const;
        /// The orders of \a party in the pull at \a pullMs so far, and the last of them (null: none).
        uint32 OrdersOf(ObjectGuid party, uint32 pullMs, Order const** last) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// The new orders: one per engaged party whose plan names a lust member, whose aura is not seen yet, with no open order
    /// and its window still open; none again to a member whose order of this pull failed.
    std::vector<Order> PlanLust(Snapshot const& snapshot, Lane const& lane);
}

#endif // TRINITYCORE_BOT_RESOURCE_PLANNER_H
