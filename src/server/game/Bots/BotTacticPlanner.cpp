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

#include "BotTacticPlanner.h"
#include <algorithm>

namespace BotTacticPlan
{
    namespace
    {
        // DiminishingLevels: a stun or root is planned while the next one lands at full or half length.
        constexpr uint8 HoldDiminishLimit = 1;
        // TacticCondition: the rule's verb is not used on a slowed unit.
        constexpr uint8 IfNotSlowed = 0x1;
    }

    char const* VerbName(Verb verb)
    {
        switch (verb)
        {
            case Verb::Slow:      return "slow";
            case Verb::Root:      return "root";
            case Verb::Stun:      return "stun";
            case Verb::Knockback: return "knockback";
            case Verb::Grip:      return "grip";
            default:              return "unknown";
        }
    }

    char const* ReasonName(Reason reason)
    {
        switch (reason)
        {
            case Reason::None:           return "";
            case Reason::Cooldown:       return "cooldown";
            case Reason::Range:          return "range";
            case Reason::LineOfSight:    return "line_of_sight";
            case Reason::Direction:      return "direction";
            case Reason::Stunned:        return "stunned";
            case Reason::Dead:           return "dead";
            case Reason::Busy:           return "busy";
            case Reason::NotKnown:       return "not_known";
            case Reason::Unknown:        return "unknown";
            case Reason::TargetDead:     return "target_dead";
            case Reason::TargetGone:     return "target_gone";
            case Reason::Deadline:       return "deadline";
            case Reason::Immune:         return "immune";
            case Reason::DiminishImmune: return "diminish_immune";
            case Reason::Miss:           return "miss";
            case Reason::NoOutcome:      return "no_outcome";
        }
        return "unknown";
    }

    // ---- Snapshot ---------------------------------------------------------------------------------------------------

    Agent const* Snapshot::FindAgent(ObjectGuid bot) const
    {
        for (Agent const& agent : Agents)
            if (agent.Bot == bot)
                return &agent;
        return nullptr;
    }

    Add const* Snapshot::FindAdd(ObjectGuid guid) const
    {
        for (Add const& add : Adds)
            if (add.Guid == guid)
                return &add;
        return nullptr;
    }

    bool Snapshot::InRange(ObjectGuid bot, ObjectGuid target, uint32 spell) const
    {
        for (Reach const& reach : Reaches)
            if (reach.Bot == bot && reach.Target == target && reach.Spell == spell)
                return reach.InRange;
        return false;
    }

    uint32 Snapshot::LeadMs(ObjectGuid bot, ObjectGuid target, uint32 spell) const
    {
        for (Reach const& reach : Reaches)
            if (reach.Bot == bot && reach.Target == target && reach.Spell == spell)
                return reach.LeadMs;
        return 0;
    }

    Rule const* Snapshot::FindRule(Verb kind) const
    {
        for (Rule const& rule : Rules)
            if (rule.Kind == kind)
                return &rule;
        return nullptr;
    }

    // ---- Board ------------------------------------------------------------------------------------------------------

    Order* Board::Find(uint64 id)
    {
        for (Order& order : _orders)
            if (order.Id == id)
                return &order;
        return nullptr;
    }

    bool Board::SpellDead(uint32 spell) const
    {
        for (auto const& [id, result] : _spellResults)
            if (id == spell)
                return result.first == 0 && result.second >= DeadSpellFires;
        return false;
    }

    void Board::SetState(Order& order, OrderState state, Reason why, uint32 nowMs)
    {
        if (state == OrderState::Landed || (state == OrderState::Missed && why == Reason::NoOutcome))
        {
            auto it = std::find_if(_spellResults.begin(), _spellResults.end(), [&](auto const& entry) { return entry.first == order.Spell; });
            if (it == _spellResults.end())
            {
                _spellResults.push_back({ order.Spell, { 0, 0 } });
                it = std::prev(_spellResults.end());
            }
            ++(state == OrderState::Landed ? it->second.first : it->second.second);
        }
        order.State = state;
        order.Why = why;
        order.StateMs = nowMs;
        _changes.push_back(order);
    }

    bool Board::Ack(uint64 id, Reason refusal, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order)
            return false;
        if (refusal == Reason::None)
        {
            if (order->State != OrderState::Issued)
                return false;
            SetState(*order, OrderState::Accepted, Reason::None, nowMs);
            return true;
        }
        if (!IsUnfired(order->State))
            return false;
        SetState(*order, OrderState::Refused, refusal, nowMs);
        return true;
    }

    bool Board::Fire(uint64 id, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order || !IsUnfired(order->State))
            return false;
        SetState(*order, OrderState::Fired, Reason::None, nowMs);
        return true;
    }

    void Board::Outcome(ObjectGuid bot, ObjectGuid target, Verb kind, bool landed, Reason reason, uint32 nowMs)
    {
        Order* order = nullptr;
        for (Order& candidate : _orders)
            if (candidate.Bot == bot && candidate.Target == target && candidate.Kind == kind && IsOpen(candidate.State)
                && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (!order)
            return;
        if (IsUnfired(order->State))
            SetState(*order, OrderState::Fired, Reason::None, nowMs);
        SetState(*order, landed ? OrderState::Landed : OrderState::Missed, landed ? Reason::None : reason, nowMs);
    }

    void Board::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (Order& order : _orders)
        {
            if (IsUnfired(order.State))
            {
                Agent const* const agent = snapshot.FindAgent(order.Bot);
                if (!agent || !agent->Alive)
                {
                    SetState(order, OrderState::Refused, agent ? Reason::Dead : Reason::Unknown, now);
                    continue;
                }
                Add const* const add = snapshot.FindAdd(order.Target);
                if (!add)
                {
                    SetState(order, OrderState::Cancelled, Reason::TargetGone, now);
                    continue;
                }
                // A hold another bot put on the target meanwhile: the order fires at its end instead.
                if (!IsDisplace(order.Kind))
                {
                    uint32 holdEnd = 0;
                    for (uint32 end : { add->StunEndMs, add->RootEndMs })
                        if (end && (!holdEnd || After(end, holdEnd)))
                            holdEnd = end;
                    if (holdEnd && After(holdEnd - order.CastMs, order.FireAtMs))
                    {
                        order.FireAtMs = holdEnd - order.CastMs;
                        order.DeadlineMs = order.FireAtMs + config.FireWindowMs;
                        order.CoverEndMs = holdEnd;
                    }
                }
                if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) >= int64(config.AckTimeoutMs))
                {
                    SetState(order, OrderState::Refused, Reason::Unknown, now);
                    continue;
                }
                if (After(now, order.DeadlineMs))
                    SetState(order, OrderState::Expired, Reason::Deadline, now);
            }
            else if (order.State == OrderState::Fired && Diff(now, order.StateMs) >= int64(config.OutcomeMs + order.CastMs))
                SetState(order, OrderState::Missed, Reason::NoOutcome, now);
        }

        _orders.erase(std::remove_if(_orders.begin(), _orders.end(), [&](Order const& order)
        {
            return !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        }), _orders.end());
        if (_links.size() > 512)
            _links.clear();
    }

    void Board::Commit(std::vector<Order> orders, uint32 nowMs)
    {
        for (Order& order : orders)
        {
            order.Id = _nextId++;
            order.IssuedMs = nowMs;
            auto link = std::find_if(_links.begin(), _links.end(), [&](auto const& entry) { return entry.first == order.Target; });
            if (link == _links.end())
            {
                _links.emplace_back(order.Target, 0);
                link = std::prev(_links.end());
            }
            link->second = uint8(std::min(255, link->second + 1));
            order.Link = link->second;
            _orders.push_back(order);
            SetState(_orders.back(), OrderState::Issued, Reason::None, nowMs);
        }
    }

    std::vector<Change> Board::TakeChanges()
    {
        std::vector<Change> changes;
        changes.swap(_changes);
        return changes;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    std::vector<Order> PlanTactics(Snapshot const& snapshot, Board const& board, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Order> planned;

        auto const busy = [&](ObjectGuid bot)
        {
            for (Order const& order : board.Orders())
                if (order.Bot == bot && IsOpen(order.State))
                    return true;
            for (Order const& order : planned)
                if (order.Bot == bot)
                    return true;
            return false;
        };
        // When the bot was last ordered (0: never).
        auto const lastOrdered = [&](ObjectGuid bot)
        {
            uint32 last = 0;
            for (Order const& order : board.Orders())
                if (order.Bot == bot && (!last || After(order.IssuedMs, last)))
                    last = order.IssuedMs;
            return last;
        };
        auto const failedRecently = [&](ObjectGuid bot, ObjectGuid target)
        {
            for (Order const& order : board.Orders())
                if (order.Bot == bot && order.Target == target && IsFailed(order.State)
                    && Diff(now, order.StateMs) < int64(config.RetryHoldMs))
                    return true;
            return false;
        };
        // An ability that was fired and landed nothing (a pet command whose pet never cast, an immune target).
        auto const missedRecently = [&](ObjectGuid bot, uint32 spell)
        {
            for (Order const& order : board.Orders())
                if (order.Bot == bot && order.Spell == spell && order.State == OrderState::Missed
                    && Diff(now, order.StateMs) < int64(config.MissHoldMs))
                    return true;
            return false;
        };
        // The open order (board or planned) of one of \a kinds on \a target.
        auto const open = [&](ObjectGuid target, std::initializer_list<Verb> kinds)
        {
            auto const match = [&](Order const& order)
            {
                return order.Target == target && std::find(kinds.begin(), kinds.end(), order.Kind) != kinds.end();
            };
            for (Order const& order : board.Orders())
                if (IsOpen(order.State) && match(order))
                    return true;
            for (Order const& order : planned)
                if (match(order))
                    return true;
            return false;
        };
        // The latest failed order of one of \a kinds on \a target (the order a new one replaces), or null.
        auto const lastFailed = [&](ObjectGuid target, std::initializer_list<Verb> kinds) -> Order const*
        {
            Order const* latest = nullptr;
            for (Order const& order : board.Orders())
                if (order.Target == target && IsFailed(order.State) && Diff(now, order.StateMs) < int64(config.RetryHoldMs)
                    && std::find(kinds.begin(), kinds.end(), order.Kind) != kinds.end() && (!latest || order.Id > latest->Id))
                    latest = &order;
            return latest;
        };

        auto const plan = [&](Add const& add, Verb kind, uint32 fireAt, uint32 coverEnd, std::initializer_list<Verb> linkKinds) -> bool
        {
            Rule const* const rule = snapshot.FindRule(kind);
            if (!rule)
                return false;
            int64 const fireIn = std::max<int64>(0, Diff(fireAt, now));
            Agent const* best = nullptr;
            Ability const* bestAbility = nullptr;
            uint32 bestLast = 0;
            for (Agent const& agent : snapshot.Agents)
            {
                if (!agent.Alive || !agent.CanAct || !(agent.Roles & rule->Roles) || busy(agent.Bot))
                    continue;
                Ability const* ability = nullptr;
                for (Ability const& candidate : agent.Abilities)
                    if (candidate.Kind == kind && int64(candidate.CooldownLeftMs) <= fireIn && snapshot.InRange(agent.Bot, add.Guid, candidate.Spell)
                        && !missedRecently(agent.Bot, candidate.Spell) && !board.SpellDead(candidate.Spell))
                    {
                        ability = &candidate;
                        break;
                    }
                if (!ability || failedRecently(agent.Bot, add.Guid))
                    continue;
                uint32 const last = lastOrdered(agent.Bot);
                bool better = !best;
                if (!better)
                {
                    // Never ordered first, then the one ordered longest ago, then the guid.
                    if ((last == 0) != (bestLast == 0))
                        better = last == 0;
                    else if (last != bestLast)
                        better = After(bestLast, last);
                    else
                        better = agent.Bot < best->Bot;
                }
                if (better)
                {
                    best = &agent;
                    bestAbility = ability;
                    bestLast = last;
                }
            }
            if (!best)
                return false;

            Order order;
            order.Bot = best->Bot;
            order.BotName = best->Name;
            order.Target = add.Guid;
            order.TargetEntry = add.Entry;
            order.Kind = kind;
            order.Spell = bestAbility->Spell;
            order.CastMs = std::max(bestAbility->CastMs, snapshot.LeadMs(best->Bot, add.Guid, bestAbility->Spell));
            order.FireAtMs = fireAt;
            order.DeadlineMs = fireAt + config.FireWindowMs;
            order.CoverEndMs = coverEnd;
            order.State = OrderState::Issued;
            order.StateMs = now;
            if (Order const* const failed = lastFailed(add.Guid, linkKinds))
            {
                order.Replaces = failed->Id;
                order.Attempt = uint8(std::min(255, failed->Attempt + 1));
            }
            planned.push_back(order);
            return true;
        };

        std::vector<Add const*> adds;
        for (Add const& add : snapshot.Adds)
            adds.push_back(&add);
        std::stable_sort(adds.begin(), adds.end(), [](Add const* a, Add const* b) { return a->EtaMs < b->EtaMs; });

        for (Add const* addPtr : adds)
        {
            Add const& add = *addPtr;
            uint32 holdEnd = 0;
            for (uint32 end : { add.StunEndMs, add.RootEndMs })
                if (end && After(end, now) && (!holdEnd || After(end, holdEnd)))
                    holdEnd = end;
            int64 const holdLeft = holdEnd ? Diff(holdEnd, now) : 0;
            uint32 const fireAt = holdEnd ? holdEnd : now;
            bool const slowedAtFire = add.SlowEndMs && After(add.SlowEndMs, fireAt);

            // The hold chain: the next stun or root lands as the current one ends.
            bool holdOpen = open(add.Guid, { Verb::Stun, Verb::Root });
            if (!holdOpen && holdLeft <= int64(config.PlanLeadMs))
            {
                if (add.DrStun <= HoldDiminishLimit)
                    holdOpen = plan(add, Verb::Stun, fireAt, holdEnd, { Verb::Stun, Verb::Root });
                if (!holdOpen && add.DrRoot <= HoldDiminishLimit)
                {
                    Rule const* const root = snapshot.FindRule(Verb::Root);
                    if (root && (!(root->Conditions & IfNotSlowed) || !slowedAtFire))
                        holdOpen = plan(add, Verb::Root, fireAt, holdEnd, { Verb::Stun, Verb::Root });
                }
            }

            // Free and with no hold to come: a grip pulls it away, a knockback pushes it back, one at a time.
            if (!holdEnd && !holdOpen && !open(add.Guid, { Verb::Grip, Verb::Knockback }))
            {
                bool displaced = false;
                for (Order const& order : board.Orders())
                    if (order.Target == add.Guid && IsDisplace(order.Kind)
                        && (order.State == OrderState::Fired || order.State == OrderState::Landed)
                        && Diff(now, order.StateMs) < int64(order.Kind == Verb::Grip ? config.GripHoldMs : config.KnockbackHoldMs))
                        displaced = true;
                if (!displaced && !plan(add, Verb::Grip, now, 0, { Verb::Grip, Verb::Knockback }))
                    plan(add, Verb::Knockback, now, 0, { Verb::Grip, Verb::Knockback });
            }

            // The slow is the chain's last link: it lands when the hold ends and no hold follows.
            if (!holdOpen && holdLeft <= int64(config.PlanLeadMs) && !open(add.Guid, { Verb::Slow })
                && !(add.SlowEndMs && Diff(add.SlowEndMs, fireAt) > int64(config.PlanLeadMs)))
                plan(add, Verb::Slow, fireAt, holdEnd, { Verb::Slow });
        }
        return planned;
    }
}
