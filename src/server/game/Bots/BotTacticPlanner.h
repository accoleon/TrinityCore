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

#ifndef TRINITYCORE_BOT_TACTIC_PLANNER_H
#define TRINITYCORE_BOT_TACTIC_PLANNER_H

#include "BotKickPlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <string>
#include <vector>

/// The tactic orders of one instance: who stuns, roots, slows, knocks back or grips which walking add, and when.
///
/// The board is its own (not the kick board's `Order`): a tactic order is bound to a unit and a time to fire (the end of
/// the control already on the unit), not to an enemy cast instance, and its outcome is an aura or a displacement on the
/// unit, not an interrupt result. The states and the wrapping clock are the kick board's (`BotKickPlan::OrderState`,
/// `After`, `Diff`).
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and fires, and the aura and spell hit
/// hooks report the outcome. Times are `getMSTime()` milliseconds.
namespace BotTacticPlan
{
    using BotKickPlan::OrderState;
    using BotKickPlan::After;
    using BotKickPlan::Diff;
    using BotKickPlan::IsOpen;
    using BotKickPlan::IsUnfired;
    using BotKickPlan::IsFailed;

    /// The verbs, in `BotEncounter::Tactic`'s values.
    enum class Verb : uint8 { Slow, Root, Stun, Knockback, Grip, Max };

    enum class Reason : uint8
    {
        None,
        // refusals (the executor's check, or the controller's for a bot that cannot answer)
        Cooldown, Range, LineOfSight, Direction, Stunned, Dead, Busy, NotKnown, Unknown,
        // cancellations and expiry
        TargetDead, TargetGone, Deadline,
        // misses (the spell hit's result on the target, or no result)
        Immune, DiminishImmune, Miss, NoOutcome
    };

    char const* VerbName(Verb verb);
    char const* ReasonName(Reason reason);
    /// A verb that holds the unit in place for an aura's length (stun, root).
    inline bool IsHold(Verb verb) { return verb == Verb::Stun || verb == Verb::Root; }
    /// A verb that moves the unit (knockback, grip).
    inline bool IsDisplace(Verb verb) { return verb == Verb::Knockback || verb == Verb::Grip; }

    struct Order
    {
        uint64 Id = 0;
        ObjectGuid Bot;
        std::string BotName;
        ObjectGuid Target;
        uint32 TargetEntry = 0;
        Verb Kind = Verb::Max;
        uint32 Spell = 0;               // the bot's ability
        uint32 CastMs = 0;              // from the fire to the effect: the cast time and the missile's flight (the order fires this
                                        // much before the hold it follows ends, and its outcome comes this much later)
        uint32 IssuedMs = 0;
        uint32 FireAtMs = 0;            // fire no earlier: the end of the hold already on the target (now when none)
        uint32 DeadlineMs = 0;          // fire by
        uint32 CoverEndMs = 0;          // the hold's end the order was timed to (0: the target was free)
        uint8 Link = 0;                 // the order's place in its target's chain (1st, 2nd, ...)
        OrderState State = OrderState::Issued;
        Reason Why = Reason::None;
        uint32 StateMs = 0;
        uint8 Attempt = 0;              // reassignments of the same link before this order
        uint64 Replaces = 0;            // the order this one reassigns
    };

    /// One ability an agent answers a verb with.
    struct Ability
    {
        Verb Kind = Verb::Max;
        uint32 Spell = 0;
        uint32 CooldownLeftMs = 0;
        uint32 CastMs = 0;
    };

    /// One member that may be ordered: its role bits (`BotEncounter::TacticRole`) and its abilities.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        uint8 Roles = 0;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared or confused
        std::vector<Ability> Abilities;
    };

    /// One walking add: its control now and how soon it reaches the boss's home.
    struct Add
    {
        ObjectGuid Guid;
        uint32 Entry = 0;
        uint32 StunEndMs = 0;           // 0: not stunned
        uint32 RootEndMs = 0;           // 0: not rooted
        uint32 SlowEndMs = 0;           // 0: not slowed by a player
        uint8 DrStun = 0;               // DiminishingLevels of the stun group
        uint8 DrRoot = 0;
        uint32 EtaMs = 0;               // the walk's time left to the boss's home
    };

    /// Whether \a Bot's ability \a Spell reaches \a Target from where it stands (range, line of sight, a valid target,
    /// and a knockback's or grip's direction rule).
    struct Reach
    {
        ObjectGuid Bot;
        ObjectGuid Target;
        uint32 Spell = 0;
        bool InRange = false;
        uint32 LeadMs = 0;              // from the fire to the effect on the target: the cast time and the missile's flight
    };

    /// A tactic rule of the engaged policy: the verb, the roles asked for it and its conditions
    /// (`BotEncounter::TacticCondition`).
    struct Rule
    {
        Verb Kind = Verb::Max;
        uint8 Roles = 0;
        uint8 Conditions = 0;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<Agent> Agents;
        std::vector<Add> Adds;
        std::vector<Reach> Reaches;
        std::vector<Rule> Rules;

        Agent const* FindAgent(ObjectGuid bot) const;
        Add const* FindAdd(ObjectGuid guid) const;
        bool InRange(ObjectGuid bot, ObjectGuid target, uint32 spell) const;
        uint32 LeadMs(ObjectGuid bot, ObjectGuid target, uint32 spell) const;
        Rule const* FindRule(Verb kind) const;
    };

    struct Config
    {
        uint32 PlanLeadMs = 2000;       // the next link is planned once the hold has this little left
        uint32 FireWindowMs = 2500;     // an order not fired this long after its fire time: expired
        uint32 AckTimeoutMs = 400;      // an order not acknowledged within this (two bot ticks): refused{unknown}
        uint32 OutcomeMs = 1500;        // a fired order with no aura or hit on its target this long after its cast: missed{no_outcome}
        uint32 KnockbackHoldMs = 3000;  // a knocked-back unit is not knocked back again for this long
        uint32 GripHoldMs = 5000;       // a gripped unit is not gripped again for this long
        uint32 RetryHoldMs = 4000;      // a bot whose order on a unit failed is not ordered on it again for this long
        uint32 MissHoldMs = 20000;      // an ability whose order missed (fired, nothing landed) is not ordered for this long
        uint32 KeepMs = 25000;          // a closed record stays this long (past MissHoldMs)
    };

    using Change = Order;

    class Board
    {
    public:
        std::vector<Order> const& Orders() const { return _orders; }
        Order* Find(uint64 id);

        /// The executor's answer: Issued -> Accepted, or Issued/Accepted -> Refused{reason}.
        bool Ack(uint64 id, Reason refusal, uint32 nowMs);
        /// The core accepted the order's cast (SPELL_CAST_OK): Accepted -> Fired. An order the hit hook already closed
        /// (the aura applied inside the cast call) stays closed.
        bool Fire(uint64 id, uint32 nowMs);
        /// The hit hooks: \a bot's \a kind on \a target landed (the hold or slow aura applied, the knockback or grip hit)
        /// or missed with \a reason. The bot's latest open order of that verb on the target takes it; none: nothing.
        void Outcome(ObjectGuid bot, ObjectGuid target, Verb kind, bool landed, Reason reason, uint32 nowMs);

        /// The controller's sweep: ack timeouts, deadlines, targets gone, bots gone, fired orders with no outcome; a hold
        /// that another bot put on the target moves an unfired order's fire time to the hold's end.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids, links and the issue time are given here).
        void Commit(std::vector<Order> orders, uint32 nowMs);

        std::vector<Change> TakeChanges();
        bool HasChanges() const { return !_changes.empty(); }
        void Clear() { _orders.clear(); _changes.clear(); _links.clear(); _spellResults.clear(); }

        /// An ability whose orders on this board were fired `DeadSpellFires` times with no outcome and never landed
        /// (a spell the core carries out with no effect on the unit): the planner orders it no more.
        bool SpellDead(uint32 spell) const;
        static constexpr uint32 DeadSpellFires = 3;

    private:
        void SetState(Order& order, OrderState state, Reason why, uint32 nowMs);

        std::vector<Order> _orders;
        std::vector<Change> _changes;
        uint64 _nextId = 1;
        std::vector<std::pair<ObjectGuid, uint8>> _links;   // bot-state: owner Board
        /// Keyed by ability: (landed, missed with no outcome).
        std::vector<std::pair<uint32, std::pair<uint32, uint32>>> _spellResults;
    };

    /// The new orders: for each walking add by its arrival, the next hold (a stun while its diminishing allows, else a
    /// root) timed to the end of the hold on it; with no hold to give, a grip or a knockback while it walks free; and a
    /// slow last, when no hold follows. Each link goes to a bot of a role its rule asks for, with no other open order,
    /// whose ability is back by the fire time, reaches the add now and has not missed lately; among those the one ordered
    /// least recently.
    std::vector<Order> PlanTactics(Snapshot const& snapshot, Board const& board, Config const& config);
}

#endif // TRINITYCORE_BOT_TACTIC_PLANNER_H
