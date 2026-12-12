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

#ifndef TRINITYCORE_BOT_KICK_PLANNER_H
#define TRINITYCORE_BOT_KICK_PLANNER_H

#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <string>
#include <vector>

/// The kick orders of one instance: the order records (`Order`), the board that moves them through their states
/// (`Board`) and the planner that decides which kicker takes which enemy cast (`PlanKicks`).
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` (units, casts, cooldowns, reach) on the
/// instance map's worker, the planner is a function of that snapshot and the board, and the executor (each bot's tick)
/// and the game's interrupt effect report into the board. Times are `getMSTime()` milliseconds; every comparison goes
/// through `After` so the 49-day wrap does not matter.
namespace BotKickPlan
{
    enum class OrderKind : uint8 { Kick };

    /// Issued -> Accepted | Refused -> Fired -> Landed | Missed | Expired, plus Cancelled.
    enum class OrderState : uint8 { Issued, Accepted, Refused, Fired, Landed, Missed, Expired, Cancelled };

    enum class OrderReason : uint8
    {
        None,
        // refusals (the executor's check, or the controller's for a kicker that cannot answer)
        Cooldown, Range, Stunned, Silenced, Pacified, Dead, Resource, Busy, Unknown,
        // cancellations and expiry
        CastEnded, CasterDead, OtherInterrupt, NotCast, Deadline,
        // misses (the interrupt effect's own result, or no result)
        NotCasting, NotInterruptible, NoOutcome,
        // a kick the bot fired with no order (recorded, not ordered)
        Own
    };

    char const* KindName(OrderKind kind);
    char const* StateName(OrderState state);
    char const* ReasonName(OrderReason reason);

    /// Issued, Accepted: the kick is still to come.
    inline bool IsUnfired(OrderState state) { return state == OrderState::Issued || state == OrderState::Accepted; }
    /// Unfired, or fired with no outcome yet.
    inline bool IsOpen(OrderState state) { return IsUnfired(state) || state == OrderState::Fired; }
    /// The order's kicker will not stop the cast; a backup may take it.
    inline bool IsFailed(OrderState state)
    {
        return state == OrderState::Refused || state == OrderState::Missed || state == OrderState::Expired;
    }
    /// \a a is later than \a b on the wrapping millisecond clock.
    inline bool After(uint32 a, uint32 b) { return int32(a - b) > 0; }
    inline int64 Diff(uint32 a, uint32 b) { return int64(int32(a - b)); }

    struct Order
    {
        uint64 Id = 0;
        OrderKind Kind = OrderKind::Kick;
        ObjectGuid Bot;                 // the executor; on an `Own` record the bot that kicked
        std::string BotName;
        ObjectGuid Target;              // the caster to kick
        uint32 TargetEntry = 0;
        ObjectGuid CastId;              // the enemy cast instance (Spell::m_castId); empty while the cast is predicted
        uint32 Spell = 0;               // the enemy cast
        uint32 KickSpell = 0;           // the bot's interrupt
        uint32 IssuedMs = 0;
        uint32 DueMs = 0;               // the cast's (predicted) start
        uint32 EndMs = 0;               // the cast's (predicted) end
        uint32 DeadlineMs = 0;          // fire by: the end minus the last window a kick still lands in
        uint32 ExpireMs = 0;            // the record's end
        uint8 Priority = 5;             // the kick danger rank (1 deadly .. 5)
        uint8 Ordinal = 0;              // the order's place among the kicks planned on its caster (1st, 2nd, ...)
        bool StepIn = false;            // the kicker walks to the caster (a melee kick out of reach)
        OrderState State = OrderState::Issued;
        OrderReason Reason = OrderReason::None;
        uint32 StateMs = 0;             // when the order entered its state
        uint8 Attempt = 0;              // reassignments of the same cast before this order
        uint64 Replaces = 0;            // the order this one reassigns
    };

    /// One member that can interrupt: its rank in the party's kick order (lower first) and its interrupt.
    struct Kicker
    {
        ObjectGuid Group;
        ObjectGuid Bot;
        std::string Name;
        uint8 Rank = 0xFF;
        uint32 KickSpell = 0;
        uint32 CooldownLeftMs = 0;
        uint32 CooldownMs = 0;          // the interrupt's full cooldown
        bool Alive = true;
    };

    /// How \a Bot's interrupt reaches \a Caster from where it stands now.
    struct Reach
    {
        ObjectGuid Bot;
        ObjectGuid Caster;
        bool InRange = false;           // in the interrupt's range with line of sight
        bool StepIn = false;            // a melee kicker that may walk in
        uint32 TravelMs = 0;            // the walk's time
    };

    /// One enemy cast to kick: a cast bar that is open (\a CastId set) or a cast the party's timeline expects.
    struct Need
    {
        ObjectGuid Group;
        ObjectGuid Caster;
        uint32 CasterEntry = 0;
        uint32 Spell = 0;
        ObjectGuid CastId;
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        uint8 Danger = 5;
    };

    /// The world as the controller read it this tick: the kickers, their reach, the casts to kick, and for the casters
    /// the board's open orders name, whether they live and which cast instances they are casting.
    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<Kicker> Kickers;
        std::vector<Reach> Reaches;
        std::vector<Need> Needs;
        std::vector<ObjectGuid> AliveCasters;
        std::vector<ObjectGuid> OpenCasts;

        Kicker const* FindKicker(ObjectGuid bot) const;
        Reach const* FindReach(ObjectGuid bot, ObjectGuid caster) const;
        bool CasterAlive(ObjectGuid caster) const;
        bool CastOpen(ObjectGuid castId) const;
    };

    struct Config
    {
        uint32 MinRemainingMs = 350;    // a kick with less of the cast left lands after it
        uint32 MissGraceMs = 150;       // a fired kick's cast still running this long after it: missed
        uint32 AckTimeoutMs = 400;      // an order not acknowledged within this (two bot ticks): refused{unknown}
        uint32 StepInMinLeftMs = 350;   // a step-in kicker arrives with at least this much of the cast left
        uint32 PredictSlackMs = 2000;   // a predicted cast that has not started this long after its due time: not cast
        uint32 KeepMs = 15000;          // a closed record stays this long (reassignment history, the veto)
    };

    /// One state change, as the order stood after it.
    using Change = Order;

    class Board
    {
    public:
        std::vector<Order> const& Orders() const { return _orders; }
        Order* Find(uint64 id);
        Order const* Find(uint64 id) const;

        /// The latest order bound to \a castId (any state), or null.
        Order* LatestForCast(ObjectGuid castId);
        /// The open order (Issued, Accepted, Fired) bound to \a castId, or null.
        Order* OpenForCast(ObjectGuid castId);
        /// The unfired, unbound (predicted) order of \a caster's \a spell with the earliest end, or null.
        Order* Predicted(ObjectGuid caster, uint32 spell);
        /// Bind \a order to the cast instance that opened, ending at \a endMs.
        void Bind(Order& order, ObjectGuid castId, uint32 endMs, Config const& config);

        /// The executor's answer: Issued -> Accepted, or Issued/Accepted -> Refused{reason}.
        bool Ack(uint64 id, OrderReason refusal, uint32 nowMs);
        /// The executor's kick was accepted by the core (SPELL_CAST_OK) at \a castId: its open order is Fired; with no
        /// order a record is opened in state Fired, reason Own. Returns the order.
        Order* Fire(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
            uint32 spell, uint32 kickSpell, uint32 nowMs);
        /// The interrupt effect's result for \a bot's kick on \a castId (empty bot: a unit that is no bot, e.g. a player):
        /// \a reason None = interrupted (Landed), NotCasting / NotInterruptible = Missed. A landed interrupt cancels
        /// every other open order on the same cast.
        void Outcome(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
            uint32 spell, uint32 kickSpell, OrderReason reason, uint32 nowMs);

        /// The controller's sweep: ack timeouts, deadlines, misses past the grace, casts that ended or never started,
        /// kickers that are gone; binds predicted orders to the casts that opened; drops old closed records.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids, ordinals and the issue time are given here).
        void Commit(std::vector<Order> orders, uint32 nowMs);

        /// The state changes since the last call, in order.
        std::vector<Change> TakeChanges();
        bool HasChanges() const { return !_changes.empty(); }

        void Clear() { _orders.clear(); _changes.clear(); _ordinal.clear(); }

    private:
        void SetState(Order& order, OrderState state, OrderReason reason, uint32 nowMs);

        std::vector<Order> _orders;
        std::vector<Change> _changes;
        uint64 _nextId = 1;
        /// Keyed by caster: the kicks planned on it so far.
        std::map<ObjectGuid, uint8> _ordinal;   // bot-state: owner Board
    };

    /// The new orders for the needs no open order covers. Needs are taken by danger, then by end; each goes to the
    /// first kicker in rank order of its group that: is alive, has not failed this cast already, will have its
    /// interrupt back before the cast's last window (its cooldown now and the kicks it is already committed to), and
    /// reaches the caster (in range first, then a melee step-in that arrives in time).
    std::vector<Order> PlanKicks(Snapshot const& snapshot, Board const& board, Config const& config);
}

#endif // TRINITYCORE_BOT_KICK_PLANNER_H
