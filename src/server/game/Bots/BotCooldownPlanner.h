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

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <string>
#include <utility>
#include <vector>

/// The group cooldown lane of the instance's order board (`BotOrder::Board`): which member spends its group cooldown (Tranquility, Aura Mastery, Power
/// Word: Barrier, Revival, Rallying Cry, ...) on which damage window of its party.
///
/// A window is either an encounter's raid damage event (`bot_encounter_raid_cooldown`: a boss cast plus the rule's
/// from/to offsets) or the timeline's group-deadly window (at least `Bot.Timeline.GroupCooldownMembers` members projected
/// deadly). Each window gets one order; a refused, expired or cancelled order is given to the next candidate while the
/// window is open (a fired one has spent its cooldown and serves the window, landed or missed). The states and the wrapping clock are the board's (`BotOrder::OrderState`, `After`, `Diff`).
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and the rotation's group cooldown row
/// fires, and the aura and heal hooks report the outcome. Times are `GameTime::GetGameTimeMS()` milliseconds (the clock
/// the boss casts of the raid cooldown rules are stamped with).
namespace BotCooldownPlan
{
    using BotOrder::After;
    using BotOrder::Change;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::ReasonName;
    using BotOrder::WindowKind;

    /// One damage window of a party, open now.
    struct Window
    {
        uint64 Key = 0;                 // stable while the window is open: the boss cast's time and spell, or the deadly start
        ObjectGuid Party;
        WindowKind Kind = WindowKind::RaidCooldown;
        uint32 DriverSpell = 0;         // the boss cast of a raid cooldown window (0: group deadly)
        uint32 StartMs = 0;
        uint32 EndMs = 0;               // a group-deadly window: the last time the count was reached plus the hold
        ObjectGuid Planned;             // the healer the pull plan assigned to it (`BotPullPlan`): the first choice when it can act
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

    /// The group cooldown lane's own state: the windows and parties of the last plan, and the windows it found no
    /// candidate for.
    struct State
    {
        std::vector<Window> Windows;                                    // bot-state: owner State
        std::vector<std::pair<ObjectGuid, uint64>> NoCandidate;         // bot-state: owner State
        std::vector<ObjectGuid> Parties;                                // bot-state: owner State
    };

    /// The group cooldown records of a board. The ids, the acknowledgement and the change stream are the board's.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::GroupCooldown); }
        Order* Find(uint64 id);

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
        BotOrder::Board& _board;
        State& _state;
    };

    /// One raid damage window of a party known ahead: a boss event pending in its EventMap whose `bot_boss_event_cast`
    /// rows lead to raid damage (a guide `raid_cooldown` rule of its cast, or a follow-up hit row of kind `other`).
    struct UpcomingWindow
    {
        uint64 Key = 0;                 // the boss and its event, stable while the event is pending
        ObjectGuid Party;
        uint32 DriverSpell = 0;         // the boss cast that leads to it
        uint32 StartMs = 0;             // when the damage (or the rule's window) begins
        uint32 EndMs = 0;
        float Weight = 1.0f;            // the expected damage on one member inside the window (`WindowDamage`)
        ObjectGuid Planned;             // the healer the pull plan assigned to it (`BotPullPlan`), and its planned cooldown
        uint32 PlannedSpell = 0;
    };

    /// One spell of a boss event that leads to a raid damage window, and what the learned damage store holds for it.
    struct WindowSpell
    {
        bool Cast = false;              // the event's cast spell: the hits it triggers are credited to its cast rows
        bool HasCast = false;           // a learned per-cast row: Total on one member, over DurationMs
        float Total = 0.0f;
        float DurationMs = 0.0f;
        bool HasHit = false;            // a learned per-hit average
        float Average = 0.0f;
    };

    /// The expected damage on one member inside a window of \a windowMs: a learned cast's damage on one member, the share
    /// of it that falls inside the window when the cast lasts longer (a stacking damage over time is not counted past the
    /// window); a spell with no learned cast counts one hit. When the cast spell has a learned cast, its triggered hits are
    /// in it and a hit spell counts only with a learned cast of its own. Every spell counts once.
    float WindowDamage(std::vector<WindowSpell> const& spells, uint32 windowMs);

    /// One row of a pull's sequence plan: which healer spends which raid cooldown on which upcoming window.
    struct PlanRow
    {
        uint64 WindowKey = 0;
        ObjectGuid Party;
        uint32 DriverSpell = 0;
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        float Weight = 1.0f;
        ObjectGuid Bot;
        std::string BotName;
        uint32 Spell = 0;
        uint32 RecoveryMs = 0;
        uint32 EffectMs = 0;
    };

    /// Where a sequence plan row stands: planned (its order not issued yet), issued (its order is on the board), fired
    /// (its cooldown was cast), or closed by a re-plan or a cancel with a reason.
    enum class PlanStatus : uint8 { Planned, Issued, Fired, Replanned, Cancelled };

    inline char const* PlanStatusName(PlanStatus status)
    {
        switch (status)
        {
            case PlanStatus::Planned: return "planned";
            case PlanStatus::Issued: return "issued";
            case PlanStatus::Fired: return "fired";
            case PlanStatus::Replanned: return "replanned";
            case PlanStatus::Cancelled: return "cancelled";
        }
        return "?";
    }

    /// One row of a party's sequence plan on the board: the row, the boss event it comes from and its state.
    struct PlanEntry
    {
        uint32 Id = 0;
        PlanRow Row;                    // Row.WindowKey: the order's window key (unique per entry)
        uint64 SourceKey = 0;           // the boss and its event (`UpcomingWindow::Key`)
        uint32 DueMs = 0;               // when the boss event was due when last seen pending
        PlanStatus Status = PlanStatus::Planned;
        std::string Reason;             // the plan's reason (pull, new_window, ...) or the close's
    };

    /// Whether \a bot's own cast of the group cooldown \a spell waits for its own row in \a sequence: a planned row of that
    /// spell (0: any spell; its order not issued yet) whose cooldown, cast at \a nowMs, would still be recovering when the
    /// row's order is due (`StartMs - leadMs`). A cooldown the bot holds no planned row of is free.
    bool HoldsOwnCooldowns(std::vector<PlanEntry> const& sequence, ObjectGuid bot, uint32 spell, uint32 nowMs, uint32 leadMs);

    /// The sequence plan of the upcoming windows: one raid cooldown per window, never two. The windows are taken
    /// heaviest first (then the earliest); each takes, among the living healers of its party with a raid cooldown
    /// (`Cooldown::Raid`) that is ready when its order is issued (`StartMs - leadMs`, not before \a nowMs) and is not
    /// planned into another window closer than its recovery, the healer with the fewest rows so far (in turn across the
    /// healers), then the strongest cooldown (the longest recovery), then the name. \a fixed rows (already issued or
    /// fired) hold their cooldowns and are not planned again. A window no cooldown is ready for gets no row; a window that
    /// overlaps a planned row's window, or that row's cooldown's effect from its order's fire, gets no row of its own.
    /// A window the pull plan assigned (`UpcomingWindow::Planned`) takes that healer first when it is alive and has a raid
    /// cooldown ready by then that no other row holds (its planned cooldown first, then the strongest).
    std::vector<PlanRow> PlanSequence(std::vector<UpcomingWindow> const& windows, std::vector<Agent> const& agents, uint32 nowMs,
        uint32 leadMs, std::vector<PlanRow> const& fixed = {});

    /// The new orders: for each open window that no order serves and no group cooldown's effect covers, one order to the
    /// best candidate - a party member whose rotation casts a group cooldown for the window's kind, ready now, holding no
    /// other open order and not failed on this window before. Healers rank first; among a rank the cooldown that comes
    /// back soonest is spent, so the longer ones are kept for the next window; then the member ordered least recently.
    /// A member holding an unfired tactic or external order is busy (`BotOrder::BusyForOtherKind`). The member the pull plan
    /// assigned to the window (`Window::Planned`) ranks before every other candidate.
    /// \a noCandidate receives the windows with no candidate.
    std::vector<Order> PlanCooldowns(Snapshot const& snapshot, Lane const& lane, Config const& config,
        std::vector<std::pair<ObjectGuid, uint64>>& noCandidate);
}

#endif // TRINITYCORE_BOT_COOLDOWN_PLANNER_H
