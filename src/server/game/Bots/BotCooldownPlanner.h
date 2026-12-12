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

#ifndef TRINITYCORE_BOT_COOLDOWN_PLANNER_H
#define TRINITYCORE_BOT_COOLDOWN_PLANNER_H

#include "BotKickPlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <string>
#include <vector>

/// The group cooldown orders of one instance: which member spends its group cooldown (Tranquility, Aura Mastery, Power
/// Word: Barrier, Revival, Rallying Cry, ...) on which damage window of its party.
///
/// A window is either an encounter's raid damage event (`bot_encounter_raid_cooldown`: a boss cast plus the rule's
/// from/to offsets) or the timeline's group-deadly window (at least `Bot.Timeline.GroupCooldownMembers` members projected
/// deadly). Each window gets one order; a refused, expired or cancelled order is given to the next candidate while the
/// window is open (a fired one has spent its cooldown and serves the window, landed or missed). The states and the wrapping clock are the kick board's (`BotKickPlan::OrderState`, `After`, `Diff`).
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and the rotation's group cooldown row
/// fires, and the aura and heal hooks report the outcome. Times are `GameTime::GetGameTimeMS()` milliseconds (the clock
/// the boss casts of the raid cooldown rules are stamped with).
namespace BotCooldownPlan
{
    using BotKickPlan::OrderState;
    using BotKickPlan::After;
    using BotKickPlan::Diff;
    using BotKickPlan::IsOpen;
    using BotKickPlan::IsUnfired;
    using BotKickPlan::IsFailed;

    enum class WindowKind : uint8 { RaidCooldown, GroupDeadly };

    enum class Reason : uint8
    {
        None,
        // refusals (the executor's check, or the controller's for a bot that cannot answer)
        Cooldown, Dead, Stunned, Silenced, NotKnown, Busy, Unknown,
        // cancellations and expiry
        WindowClosed, Deadline,
        // misses (no aura or heal of the cooldown on a party member after the cast)
        NoOutcome,
        // a group cooldown the bot cast with no order (recorded, not ordered)
        Own
    };

    char const* KindName(WindowKind kind);
    char const* ReasonName(Reason reason);

    /// One damage window of a party, open now.
    struct Window
    {
        uint64 Key = 0;                 // stable while the window is open: the boss cast's time and spell, or the deadly start
        ObjectGuid Party;
        WindowKind Kind = WindowKind::RaidCooldown;
        uint32 DriverSpell = 0;         // the boss cast of a raid cooldown window (0: group deadly)
        uint32 StartMs = 0;
        uint32 EndMs = 0;               // a group-deadly window: the last time the count was reached plus the hold
    };

    /// One group cooldown a member's rotation casts from a row gated by `group_cooldown_claimed`.
    struct Cooldown
    {
        uint32 Spell = 0;
        uint32 ReadyInMs = 0;           // 0: ready now
        uint32 RecoveryMs = 0;          // the cooldown it starts when cast
        uint32 EffectMs = 0;            // how long its effect lasts on the party
        bool Raid = false;              // a row of the spell reads `raid_cooldown_window`
        bool Deadly = false;            // a row of the spell reads `deadly_count`
    };

    /// One member that may be ordered.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        ObjectGuid Party;
        bool Healer = false;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or silenced
        std::vector<Cooldown> Cooldowns;
    };

    struct Order
    {
        uint64 Id = 0;
        ObjectGuid Party;
        ObjectGuid Bot;
        std::string BotName;
        uint32 Spell = 0;
        uint64 WindowKey = 0;
        WindowKind Kind = WindowKind::RaidCooldown;
        uint32 DriverSpell = 0;
        uint32 WindowStartMs = 0;
        uint32 WindowEndMs = 0;
        uint8 Rank = 0;                 // 0: a party healer, 1: any other member
        uint32 IssuedMs = 0;
        OrderState State = OrderState::Issued;
        Reason Why = Reason::None;
        uint32 StateMs = 0;
        uint32 EffectMs = 0;
        uint32 FiredMs = 0;
        bool OutcomeSeen = false;       // the cooldown's aura or heal landed inside the cast call, before the fire
        uint8 Attempt = 0;              // reassignments of the same window before this order
        uint64 Replaces = 0;            // the order this one reassigns
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;    // the parties planned this tick
        std::vector<Agent> Agents;
        std::vector<Window> Windows;

        Agent const* FindAgent(ObjectGuid bot) const;
        Window const* FindWindow(ObjectGuid party, uint64 key) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this (a few bot ticks): refused{unknown}
        uint32 FireTimeoutMs = 2500;    // an accepted order its row has not cast this long: the executor refuses it{busy}
        uint32 OutcomeMs = 2500;        // a fired order with no aura or heal on a party member this long: missed{no_outcome}
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    using Change = Order;

    class Board
    {
    public:
        std::vector<Order> const& Orders() const { return _orders; }
        Order* Find(uint64 id);

        /// The executor's answer: Issued -> Accepted, or Issued/Accepted -> Refused{reason}.
        bool Ack(uint64 id, Reason refusal, uint32 nowMs);
        /// The rotation's group cooldown row cast \a spell (SPELL_CAST_OK): \a bot's accepted order of that spell ->
        /// Fired (-> Landed when its outcome came inside the cast call). With no such order an `Own` record is added
        /// (fired, closed). Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, uint32 effectMs, uint32 nowMs);
        /// The aura and heal hooks: \a bot's group cooldown landed on a party member. Its open order takes it.
        void Outcome(ObjectGuid bot, uint32 nowMs);

        /// The controller's sweep: ack timeouts, bots gone or dead, windows closed, fired orders with no outcome.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here) and keeps the snapshot's windows and
        /// the windows the planner found no candidate for.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<std::pair<ObjectGuid, uint64>> noCandidate);

        std::vector<Change> TakeChanges();
        bool HasChanges() const { return !_changes.empty(); }

        /// The order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const;
        /// Whether the last plan covered \a party (the planner reads its members).
        bool Planned(ObjectGuid party) const;
        /// Whether \a party has a window open at the last plan, and whether every one of them found no candidate.
        bool OpenWindow(ObjectGuid party, bool& noCandidate) const;
        /// Whether \a party's window \a key has an order that is open or was fired (landed or missed: the cooldown is spent).
        bool WindowServed(ObjectGuid party, uint64 key) const;
        /// Whether a group cooldown of \a party is open or still running its effect at \a nowMs (an open order, or one
        /// fired - an own cast included - less than its effect's length ago).
        bool EffectRunning(ObjectGuid party, uint32 nowMs) const;

    private:
        void SetState(Order& order, OrderState state, Reason why, uint32 nowMs);

        std::vector<Order> _orders;
        std::vector<Change> _changes;
        uint64 _nextId = 1;
        std::vector<Window> _windows;
        std::vector<std::pair<ObjectGuid, uint64>> _noCandidate;
        std::vector<ObjectGuid> _parties;
    };

    /// The new orders: for each open window that no order serves and no group cooldown's effect covers, one order to the
    /// best candidate - a party member whose rotation casts a group cooldown for the window's kind, ready now, holding no
    /// other open order and not failed on this window before. Healers rank first; among a rank the cooldown that comes
    /// back soonest is spent, so the longer ones are kept for the next window; then the member ordered least recently.
    /// \a noCandidate receives the windows with no candidate.
    std::vector<Order> PlanCooldowns(Snapshot const& snapshot, Board const& board, Config const& config,
        std::vector<std::pair<ObjectGuid, uint64>>& noCandidate);
}

#endif // TRINITYCORE_BOT_COOLDOWN_PLANNER_H
