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

#ifndef TRINITYCORE_BOT_EXTERNAL_PLANNER_H
#define TRINITYCORE_BOT_EXTERNAL_PLANNER_H

#include "BotKickPlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <string>
#include <vector>

/// The external orders of one instance: which healer spends its external (Pain Suppression, Ironbark, Life Cocoon,
/// Blessing of Sacrifice, Guardian Spirit, Time Dilation, ...) on which party member.
///
/// A member needs an external while the timeline projects a specific enemy ability deadly on it (the reservation rows'
/// `deadly and deadly_by_ability`), or while a healer's external row asks for it (the row's own health floor held and
/// its `external_claimed` gate was read). A member is covered while an external's aura or, for a tank, its own wall
/// stands on it (whoever cast it, a human included), and while an external fired at it is in flight. Each need gets at
/// most one order; a deadly tank whose own wall is ready gets none for a short grace (its wall row answers first). A
/// refused, expired or cancelled order is given to the next candidate while the need holds; a fired one serves it.
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and the `assigned_external` row
/// fires, and the aura hook reports the outcome. Times are `GameTime::GetGameTimeMS()` milliseconds.
namespace BotExternalPlan
{
    using BotKickPlan::OrderState;
    using BotKickPlan::After;
    using BotKickPlan::Diff;
    using BotKickPlan::IsOpen;
    using BotKickPlan::IsUnfired;
    using BotKickPlan::IsFailed;

    enum class NeedKind : uint8 { Deadly, Asked };

    enum class Reason : uint8
    {
        None,
        // refusals (the executor's check, or the controller's for a bot that cannot answer)
        Cooldown, Range, Dead, Stunned, Silenced, NotKnown, TargetDead, Busy, Unknown,
        // cancellations and expiry
        NeedGone, Covered, Deadline,
        // misses (no aura of the external on the target after the cast)
        NoOutcome,
        // an external the bot cast with no order (recorded, not ordered)
        Own
    };

    char const* NeedName(NeedKind kind);
    char const* ReasonName(Reason reason);

    /// One external a healer's rotation casts from its external rows.
    struct External
    {
        uint32 Spell = 0;
        uint32 ReadyInMs = 0;           // 0: ready now
        uint32 RecoveryMs = 0;          // the cooldown it starts when cast
        bool SelfOk = true;             // the rows may cast it on the healer itself
    };

    /// One healer that may be ordered.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        ObjectGuid Party;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or silenced
        std::vector<External> Externals;
        std::vector<ObjectGuid> InReach;    // the party members its externals reach now (range and line of sight)
    };

    /// One party member that may need an external.
    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        bool Alive = true;
        bool Tank = false;
        bool Deadly = false;            // the timeline projects a specific ability deadly on it (no claim lifts it)
        bool DeadlyAny = false;         // deadly from any source (the tank's `self_deadly`)
        bool WallReady = false;         // a tank whose own wall (its `self_deadly` rows) is ready and not standing
        float ProjectedPct = 100.0f;
        uint32 CoverEndMs = 0;          // an external's aura or the tank's own wall stands until then (0: none)
        uint32 CoverSpell = 0;
        ObjectGuid CoverCaster;
        uint32 AskedMs = 0;             // the last time an external row asked for it (0: none within the ask hold)
        ObjectGuid AskedBy;
    };

    struct Order
    {
        uint64 Id = 0;
        ObjectGuid Party;
        ObjectGuid Bot;
        std::string BotName;
        ObjectGuid Target;
        std::string TargetName;
        uint32 Spell = 0;
        NeedKind Need = NeedKind::Deadly;
        uint32 NeedSinceMs = 0;         // the need this order answers began then (the need's key with the target)
        float ProjectedPct = 100.0f;
        uint32 RecoveryMs = 0;
        uint32 IssuedMs = 0;
        OrderState State = OrderState::Issued;
        Reason Why = Reason::None;
        uint32 StateMs = 0;
        uint32 FiredMs = 0;
        bool OutcomeSeen = false;       // the external's aura landed inside the cast call, before the fire
        uint8 Attempt = 0;              // reassignments of the same need before this order
        uint64 Replaces = 0;            // the order this one reassigns
        uint32 Candidates = 0;          // the healers that could take it when it was issued
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;    // the parties planned this tick
        std::vector<Agent> Agents;
        std::vector<Member> Members;

        Agent const* FindAgent(ObjectGuid bot) const;
        Member const* FindMember(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this (a few bot ticks): refused{unknown}
        uint32 FireTimeoutMs = 1500;    // an accepted order its row has not cast this long: the executor refuses it{busy}
        uint32 OutcomeMs = 1500;        // a fired order with no aura on its target this long: missed{no_outcome}
        uint32 NeedHoldMs = 1000;       // a need stays open this long after it was last seen
        uint32 AskHoldMs = 400;         // an external row's ask counts as a need this long
        uint32 AskGraceMs = 400;        // a row's ask with no order this long falls back to the row's own cast
        uint32 WallGraceMs = 1000;      // a deadly tank with its own wall ready gets no external for this long
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    using Change = Order;

    /// One open need on the board: the member, when it began, when it was last seen and its kind.
    struct Need
    {
        ObjectGuid Party;
        ObjectGuid Target;
        NeedKind Kind = NeedKind::Deadly;
        uint32 SinceMs = 0;
        uint32 LastMs = 0;
        bool NoCandidate = false;       // the last plan found no healer for it
    };

    class Board
    {
    public:
        std::vector<Order> const& Orders() const { return _orders; }
        std::vector<Need> const& Needs() const { return _needs; }
        Order* Find(uint64 id);

        /// The executor's answer: Issued -> Accepted, or Issued/Accepted -> Refused{reason}.
        bool Ack(uint64 id, Reason refusal, uint32 nowMs);
        /// An external row cast \a spell at \a target (SPELL_CAST_OK): \a bot's unfired order of that spell on that target
        /// -> Fired (-> Landed when its aura came inside the cast call). With no such order an `Own` record is added
        /// (fired; it covers the target while in flight). Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
            uint32 spell, uint32 nowMs);
        /// The aura hook: \a bot's external \a spell landed on \a target. Its open order on that target takes it.
        void Outcome(ObjectGuid bot, uint32 spell, ObjectGuid target, uint32 nowMs);
        /// An external row read its gate for \a target (the row's own condition held).
        void Ask(ObjectGuid party, ObjectGuid target, ObjectGuid bot, uint32 nowMs);

        /// The controller's sweep: ack timeouts, bots gone or dead, needs gone or covered, fired orders with no outcome.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here) and keeps the needs it planned.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<Need> needs);

        std::vector<Change> TakeChanges();
        bool HasChanges() const { return !_changes.empty(); }

        /// The unfired order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const;
        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;
        /// The open order on \a target (unfired, or fired and in flight; an own cast is in flight \a inFlightMs after it
        /// fired), null when none.
        Order const* OpenOrderOn(ObjectGuid target, uint32 nowMs, uint32 inFlightMs) const;
        /// The need on \a target the last plan kept (null: none).
        Need const* NeedOf(ObjectGuid target) const;
        /// When an external row last asked for \a target and which bot (0: not within \a holdMs of \a nowMs).
        uint32 AskedMs(ObjectGuid target, uint32 nowMs, uint32 holdMs, ObjectGuid* by = nullptr) const;
        /// When an external row first asked for \a target in its current run of asks (0: none).
        uint32 FirstAskMs(ObjectGuid target) const;

    private:
        void SetState(Order& order, OrderState state, Reason why, uint32 nowMs);

        struct AskRecord
        {
            ObjectGuid Party;
            ObjectGuid Target;
            ObjectGuid Bot;
            uint32 FirstMs = 0;
            uint32 LastMs = 0;
        };

        std::vector<Order> _orders;
        std::vector<Change> _changes;
        uint64 _nextId = 1;
        std::vector<Need> _needs;
        std::vector<AskRecord> _asks;
        std::vector<ObjectGuid> _parties;
    };

    /// The open needs of the snapshot: each living, uncovered member that is deadly by ability or that an external row
    /// asked for, with the time the need began (kept from \a board while it holds within `NeedHoldMs`).
    std::vector<Need> FindNeeds(Snapshot const& snapshot, Board const& board, Config const& config);

    /// The new orders: for each need that no open or fired order serves, one order to the best candidate - a healer of
    /// the member's party, alive and able to act, holding no other open order, not failed on this need before, with an
    /// external ready that reaches the member (and may target it). The external that comes back soonest is spent, so the
    /// longer ones are kept for the next need; then the healer ordered least recently. A deadly tank with its own wall
    /// ready waits `WallGraceMs` from the need's start. \a needs receives the needs with their no-candidate mark.
    std::vector<Order> PlanExternals(Snapshot const& snapshot, Board const& board, Config const& config, std::vector<Need>& needs);
}

#endif // TRINITYCORE_BOT_EXTERNAL_PLANNER_H
