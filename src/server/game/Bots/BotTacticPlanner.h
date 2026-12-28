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

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <string>
#include <utility>
#include <vector>

/// The tactic lane of the instance's order board (`BotOrder::Board`): who stuns, roots, slows, knocks back or grips which
/// walking add, and when.
///
/// A tactic order is bound to a unit and a time to fire (the end of the control already on the unit), not to an enemy
/// cast instance, and its outcome is an aura or a displacement on the unit, not an interrupt result. The states and the
/// wrapping clock are the board's (`BotOrder::OrderState`, `After`, `Diff`).
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and fires, and the aura and spell hit
/// hooks report the outcome. Times are `getMSTime()` milliseconds.
namespace BotTacticPlan
{
    using BotOrder::After;
    using BotOrder::Change;
    using BotOrder::Diff;
    using BotOrder::IsDisplace;
    using BotOrder::IsFailed;
    using BotOrder::IsHold;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::Verb;
    using BotOrder::VerbName;
    using BotOrder::ReasonName;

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
        ObjectGuid Party;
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

        Agent const* FindAgent(ObjectGuid bot) const { return BotOrder::FindIn(Agents, &Agent::Bot, bot); }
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

    /// The tactic lane's own state.
    struct State
    {
        std::vector<std::pair<ObjectGuid, uint8>> Links;   // bot-state: owner State
        /// Keyed by ability: (landed, missed with no outcome).
        std::vector<std::pair<uint32, std::pair<uint32, uint32>>> SpellResults;   // bot-state: owner State
        void Clear() { Links.clear(); SpellResults.clear(); }
    };

    /// The tactic records of a board. The ids, the acknowledgement and the change stream are the board's.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Tactic); }
        Order* Find(uint64 id);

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

        /// An ability whose orders on this board were fired `DeadSpellFires` times with no outcome and never landed
        /// (a spell the core carries out with no effect on the unit): the planner orders it no more.
        bool SpellDead(uint32 spell) const;
        static constexpr uint32 DeadSpellFires = 3;

    private:
        void SetState(Order& order, OrderState state, Reason why, uint32 nowMs);

        BotOrder::Board& _board;
        State& _state;
    };

    /// The test that keeps an agent from a link, in the order the planner applies them (`Evaluate`). A later value is
    /// closer to being chosen; None: the agent takes the link.
    enum class Skip : uint8
    {
        Dead,
        CannotAct,
        Role,
        BusyOwn,            // an open tactic order of its own (on the board or planned this pass)
        BusyOtherKind,      // an unfired group cooldown or external order (`BotOrder::BusyForOtherKind`)
        NoAbility,          // no ability of the verb
        DisplaceHold,       // a grip or knockback while the add is still displaced by the last one
        Cooldown,           // not back by the fire time
        OutOfReach,         // range, line of sight or direction (no `Reach` row)
        MissedRecently,     // fired lately and landed nothing (`Config::MissHoldMs`)
        SpellDead,          // `Lane::SpellDead`
        RetryHold,          // its order on this add failed lately (`Config::RetryHoldMs`)
        None
    };
    char const* SkipName(Skip skip);

    /// One agent's verdict for one link.
    struct Candidate
    {
        Skip Why = Skip::None;
        Ability const* Pick = nullptr;  // Why None: the ability the order uses
        uint32 CooldownLeftMs = 0;      // Why Cooldown: the least time an ability of the verb is still down past the fire time
    };

    /// Whether \a agent takes the \a kind link on \a add fired at \a fireAtMs (\a planned: the orders of this pass not on the
    /// board yet): the planner's own tests, the first one it fails, or the ability it orders.
    Candidate Evaluate(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Order> const& planned,
        Agent const& agent, Add const& add, Verb kind, uint32 fireAtMs);

    /// One agent's verdict on a free add: the verb it came closest to and the test that kept it from that link.
    struct GapAgent
    {
        Agent const* Who = nullptr;
        Verb Kind = Verb::Max;
        Candidate Verdict;
    };

    /// A free add (no hold on it, no open order on it) the planner did not order: the verbs it tries on it now, and per
    /// agent the closest verdict over those verbs.
    struct Gap
    {
        std::vector<Verb> Verbs;
        bool Displaced = false;         // a grip or knockback landed lately (the planner tries neither)
        std::vector<GapAgent> Agents;
    };

    /// The planner's view of \a add as it stands now, after this pass's orders are on the board.
    Gap ExplainGap(Snapshot const& snapshot, Lane const& lane, Config const& config, Add const& add);

    /// The new orders: for each walking add by its arrival, the next hold (a stun while its diminishing allows, else a
    /// root) timed to the end of the hold on it; with no hold to give, a grip or a knockback while it walks free; and a
    /// slow last, when no hold follows. Each link goes to a bot of a role its rule asks for, with no other open order,
    /// whose ability is back by the fire time, reaches the add now and has not missed lately; among those the one ordered
    /// least recently. A bot holding an unfired group cooldown or external order is busy (`BotOrder::BusyForOtherKind`).
    std::vector<Order> PlanTactics(Snapshot const& snapshot, Lane const& lane, Config const& config);
}

#endif // TRINITYCORE_BOT_TACTIC_PLANNER_H
