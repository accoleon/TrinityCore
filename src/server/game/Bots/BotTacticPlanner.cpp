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

    // ---- Lane -------------------------------------------------------------------------------------------------------

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && order->Kind == OrderKind::Tactic ? order : nullptr;
    }

    bool Lane::SpellDead(uint32 spell) const
    {
        for (auto const& [id, result] : _state.SpellResults)
            if (id == spell)
                return result.first == 0 && result.second >= DeadSpellFires;
        return false;
    }

    void Lane::SetState(Order& order, OrderState state, Reason why, uint32 nowMs)
    {
        if (state == OrderState::Landed || (state == OrderState::Missed && why == Reason::NoOutcome))
        {
            auto it = std::find_if(_state.SpellResults.begin(), _state.SpellResults.end(), [&](auto const& entry) { return entry.first == order.Spell; });
            if (it == _state.SpellResults.end())
            {
                _state.SpellResults.push_back({ order.Spell, { 0, 0 } });
                it = std::prev(_state.SpellResults.end());
            }
            ++(state == OrderState::Landed ? it->second.first : it->second.second);
        }
        _board.SetState(order, state, why, nowMs);
    }

    bool Lane::Fire(uint64 id, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order || !IsUnfired(order->State))
            return false;
        SetState(*order, OrderState::Fired, Reason::None, nowMs);
        return true;
    }

    void Lane::Outcome(ObjectGuid bot, ObjectGuid target, Verb kind, bool landed, Reason reason, uint32 nowMs)
    {
        Order* order = nullptr;
        for (Order& candidate : _board.Of(OrderKind::Tactic))
            if (candidate.Bot == bot && candidate.Target == target && candidate.Tactic.Verb == kind && IsOpen(candidate.State)
                && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (!order)
            return;
        if (IsUnfired(order->State))
            SetState(*order, OrderState::Fired, Reason::None, nowMs);
        SetState(*order, landed ? OrderState::Landed : OrderState::Missed, landed ? Reason::None : reason, nowMs);
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (Order& order : _board.Of(OrderKind::Tactic))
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
                if (!IsDisplace(order.Tactic.Verb))
                {
                    uint32 holdEnd = 0;
                    for (uint32 end : { add->StunEndMs, add->RootEndMs })
                        if (end && (!holdEnd || After(end, holdEnd)))
                            holdEnd = end;
                    if (holdEnd && After(holdEnd - order.Tactic.CastMs, order.Tactic.FireAtMs))
                    {
                        order.Tactic.FireAtMs = holdEnd - order.Tactic.CastMs;
                        order.Tactic.DeadlineMs = order.Tactic.FireAtMs + config.FireWindowMs;
                        order.Tactic.CoverEndMs = holdEnd;
                    }
                }
                if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) >= int64(config.AckTimeoutMs))
                {
                    SetState(order, OrderState::Refused, Reason::Unknown, now);
                    continue;
                }
                if (After(now, order.Tactic.DeadlineMs))
                    SetState(order, OrderState::Expired, Reason::Deadline, now);
            }
            else if (order.State == OrderState::Fired && Diff(now, order.StateMs) >= int64(config.OutcomeMs + order.Tactic.CastMs))
                SetState(order, OrderState::Missed, Reason::NoOutcome, now);
        }

        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::Tactic && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
        if (_state.Links.size() > 512)
            _state.Links.clear();
    }

    void Lane::Commit(std::vector<Order> orders, uint32 nowMs)
    {
        for (Order& order : orders)
        {
            auto link = std::find_if(_state.Links.begin(), _state.Links.end(), [&](auto const& entry) { return entry.first == order.Target; });
            if (link == _state.Links.end())
            {
                _state.Links.emplace_back(order.Target, 0);
                link = std::prev(_state.Links.end());
            }
            link->second = uint8(std::min(255, link->second + 1));
            order.Tactic.Link = link->second;
            _board.Issue(std::move(order), nowMs);
        }
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    namespace
    {
        /// An open tactic order of \a bot's own, on the board or planned this pass.
        bool BusyOwn(Lane const& lane, std::vector<Order> const& planned, ObjectGuid bot)
        {
            for (Order const& order : lane.Orders())
                if (order.Bot == bot && IsOpen(order.State))
                    return true;
            for (Order const& order : planned)
                if (order.Bot == bot)
                    return true;
            return false;
        }

        /// \a bot's order on \a target failed lately.
        bool FailedRecently(Lane const& lane, Config const& config, uint32 now, ObjectGuid bot, ObjectGuid target)
        {
            for (Order const& order : lane.Orders())
                if (order.Bot == bot && order.Target == target && IsFailed(order.State)
                    && Diff(now, order.StateMs) < int64(config.RetryHoldMs))
                    return true;
            return false;
        }

        /// An ability that was fired and landed nothing (a pet command whose pet never cast, an immune target).
        bool MissedRecently(Lane const& lane, Config const& config, uint32 now, ObjectGuid bot, uint32 spell)
        {
            for (Order const& order : lane.Orders())
                if (order.Bot == bot && order.Spell == spell && order.State == OrderState::Missed
                    && Diff(now, order.StateMs) < int64(config.MissHoldMs))
                    return true;
            return false;
        }

        /// A grip or knockback on \a target fired or landed lately: the unit is not displaced again yet.
        bool Displaced(Lane const& lane, Config const& config, uint32 now, ObjectGuid target)
        {
            for (Order const& order : lane.Orders())
                if (order.Target == target && IsDisplace(order.Tactic.Verb)
                    && (order.State == OrderState::Fired || order.State == OrderState::Landed)
                    && Diff(now, order.StateMs) < int64(order.Tactic.Verb == Verb::Grip ? config.GripHoldMs : config.KnockbackHoldMs))
                    return true;
            return false;
        }
    }

    char const* SkipName(Skip skip)
    {
        switch (skip)
        {
            case Skip::Dead:           return "dead";
            case Skip::CannotAct:      return "cannot_act";
            case Skip::Role:           return "role";
            case Skip::BusyOwn:        return "busy_own";
            case Skip::BusyOtherKind:  return "busy_other_kind";
            case Skip::NoAbility:      return "no_ability";
            case Skip::DisplaceHold:   return "displace_hold";
            case Skip::Cooldown:       return "cooldown";
            case Skip::OutOfReach:     return "out_of_reach";
            case Skip::MissedRecently: return "missed_recently";
            case Skip::SpellDead:      return "spell_dead";
            case Skip::RetryHold:      return "retry_hold";
            case Skip::None:           return "none";
        }
        return "unknown";
    }

    Candidate Evaluate(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Order> const& planned,
        Agent const& agent, Add const& add, Verb kind, uint32 fireAtMs)
    {
        uint32 const now = snapshot.NowMs;
        Candidate result;
        Rule const* const rule = snapshot.FindRule(kind);
        if (!agent.Alive)
            result.Why = Skip::Dead;
        else if (!agent.CanAct)
            result.Why = Skip::CannotAct;
        else if (!rule || !(agent.Roles & rule->Roles))
            result.Why = Skip::Role;
        else if (BusyOwn(lane, planned, agent.Bot))
            result.Why = Skip::BusyOwn;
        // A group cooldown or external order the bot has not fired yet holds it.
        else if (BotOrder::BusyForOtherKind(lane.Board(), agent.Bot, OrderKind::Tactic))
            result.Why = Skip::BusyOtherKind;
        if (result.Why != Skip::None)
            return result;

        int64 const fireIn = std::max<int64>(0, Diff(fireAtMs, now));
        Skip closest = Skip::NoAbility;
        uint32 cooldownLeft = 0;
        for (Ability const& candidate : agent.Abilities)
        {
            if (candidate.Kind != kind)
                continue;
            Skip why = Skip::None;
            if (int64(candidate.CooldownLeftMs) > fireIn)
            {
                why = Skip::Cooldown;
                uint32 const left = uint32(int64(candidate.CooldownLeftMs) - fireIn);
                if (!cooldownLeft || left < cooldownLeft)
                    cooldownLeft = left;
            }
            else if (!snapshot.InRange(agent.Bot, add.Guid, candidate.Spell))
                why = Skip::OutOfReach;
            else if (MissedRecently(lane, config, now, agent.Bot, candidate.Spell))
                why = Skip::MissedRecently;
            else if (lane.SpellDead(candidate.Spell))
                why = Skip::SpellDead;
            if (why == Skip::None)
            {
                result.Pick = &candidate;
                break;
            }
            if (why > closest)
                closest = why;
        }
        if (!result.Pick)
        {
            result.Why = closest;
            result.CooldownLeftMs = closest == Skip::Cooldown ? cooldownLeft : 0;
            return result;
        }
        if (FailedRecently(lane, config, now, agent.Bot, add.Guid))
        {
            result.Why = Skip::RetryHold;
            result.Pick = nullptr;
        }
        return result;
    }

    Gap ExplainGap(Snapshot const& snapshot, Lane const& lane, Config const& config, Add const& add)
    {
        uint32 const now = snapshot.NowMs;
        Gap gap;
        bool const slowed = add.SlowEndMs && After(add.SlowEndMs, now);
        if (add.DrStun <= HoldDiminishLimit && snapshot.FindRule(Verb::Stun))
            gap.Verbs.push_back(Verb::Stun);
        if (add.DrRoot <= HoldDiminishLimit)
            if (Rule const* const root = snapshot.FindRule(Verb::Root); root && (!(root->Conditions & IfNotSlowed) || !slowed))
                gap.Verbs.push_back(Verb::Root);
        gap.Displaced = Displaced(lane, config, now, add.Guid);
        for (Verb kind : { Verb::Grip, Verb::Knockback })
            if (snapshot.FindRule(kind))
                gap.Verbs.push_back(kind);
        if (!(add.SlowEndMs && Diff(add.SlowEndMs, now) > int64(config.PlanLeadMs)) && snapshot.FindRule(Verb::Slow))
            gap.Verbs.push_back(Verb::Slow);

        std::vector<Order> const none;
        for (Agent const& agent : snapshot.Agents)
        {
            GapAgent row;
            row.Who = &agent;
            bool first = true;
            for (Verb kind : gap.Verbs)
            {
                Candidate verdict = Evaluate(snapshot, lane, config, none, agent, add, kind, now);
                if (gap.Displaced && IsDisplace(kind) && verdict.Why > Skip::DisplaceHold)
                    verdict = Candidate{ Skip::DisplaceHold, nullptr, 0 };
                if (first || verdict.Why > row.Verdict.Why)
                {
                    row.Kind = kind;
                    row.Verdict = verdict;
                    first = false;
                }
            }
            if (!first)
                gap.Agents.push_back(row);
        }
        return gap;
    }

    std::vector<Order> PlanTactics(Snapshot const& snapshot, Lane const& lane, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Order> planned;

        // When the bot was last ordered (0: never).
        auto const lastOrdered = [&](ObjectGuid bot)
        {
            uint32 last = 0;
            for (Order const& order : lane.Orders())
                if (order.Bot == bot && (!last || After(order.IssuedMs, last)))
                    last = order.IssuedMs;
            return last;
        };
        // The open order (board or planned) of one of \a kinds on \a target.
        auto const open = [&](ObjectGuid target, std::initializer_list<Verb> kinds)
        {
            auto const match = [&](Order const& order)
            {
                return order.Target == target && std::find(kinds.begin(), kinds.end(), order.Tactic.Verb) != kinds.end();
            };
            for (Order const& order : lane.Orders())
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
            for (Order const& order : lane.Orders())
                if (order.Target == target && IsFailed(order.State) && Diff(now, order.StateMs) < int64(config.RetryHoldMs)
                    && std::find(kinds.begin(), kinds.end(), order.Tactic.Verb) != kinds.end() && (!latest || order.Id > latest->Id))
                    latest = &order;
            return latest;
        };

        auto const plan = [&](Add const& add, Verb kind, uint32 fireAt, uint32 coverEnd, std::initializer_list<Verb> linkKinds) -> bool
        {
            Rule const* const rule = snapshot.FindRule(kind);
            if (!rule)
                return false;
            Agent const* best = nullptr;
            Ability const* bestAbility = nullptr;
            uint32 bestLast = 0;
            for (Agent const& agent : snapshot.Agents)
            {
                Candidate const verdict = Evaluate(snapshot, lane, config, planned, agent, add, kind, fireAt);
                if (verdict.Why != Skip::None)
                    continue;
                Ability const* const ability = verdict.Pick;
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
            order.Party = best->Party;
            order.Target = add.Guid;
            order.TargetEntry = add.Entry;
            order.Kind = OrderKind::Tactic;
            order.Tactic.Verb = kind;
            order.Spell = bestAbility->Spell;
            order.Tactic.CastMs = std::max(bestAbility->CastMs, snapshot.LeadMs(best->Bot, add.Guid, bestAbility->Spell));
            order.Tactic.FireAtMs = fireAt;
            order.Tactic.DeadlineMs = fireAt + config.FireWindowMs;
            order.Tactic.CoverEndMs = coverEnd;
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
                if (!Displaced(lane, config, now, add.Guid) && !plan(add, Verb::Grip, now, 0, { Verb::Grip, Verb::Knockback }))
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
