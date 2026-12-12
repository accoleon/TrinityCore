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

#include "BotExternalPlanner.h"
#include <algorithm>

namespace BotExternalPlan
{
    namespace
    {
        /// An order the planner gave that is still to fire or to land (an own cast is a record, never open).
        bool OpenOrder(Order const& order)
        {
            return order.Why != Reason::Own && IsOpen(order.State);
        }

        bool Covered(Member const& member, uint32 nowMs)
        {
            return member.CoverEndMs && After(member.CoverEndMs, nowMs);
        }
    }

    char const* NeedName(NeedKind kind)
    {
        switch (kind)
        {
            case NeedKind::Deadly: return "deadly";
            case NeedKind::Asked:  return "asked";
        }
        return "unknown";
    }

    char const* ReasonName(Reason reason)
    {
        switch (reason)
        {
            case Reason::None:       return "";
            case Reason::Cooldown:   return "cooldown";
            case Reason::Range:      return "range";
            case Reason::Dead:       return "dead";
            case Reason::Stunned:    return "stunned";
            case Reason::Silenced:   return "silenced";
            case Reason::NotKnown:   return "not_known";
            case Reason::TargetDead: return "target_dead";
            case Reason::Busy:       return "busy";
            case Reason::Unknown:    return "unknown";
            case Reason::NeedGone:   return "need_gone";
            case Reason::Covered:    return "covered";
            case Reason::Deadline:   return "deadline";
            case Reason::NoOutcome:  return "no_outcome";
            case Reason::Own:        return "own";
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

    Member const* Snapshot::FindMember(ObjectGuid guid) const
    {
        for (Member const& member : Members)
            if (member.Guid == guid)
                return &member;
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

    void Board::SetState(Order& order, OrderState state, Reason why, uint32 nowMs)
    {
        order.State = state;
        order.Why = why;
        order.StateMs = nowMs;
        _changes.push_back(order);
    }

    bool Board::Ack(uint64 id, Reason refusal, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order || order->Why == Reason::Own)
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

    uint64 Board::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
        uint32 spell, uint32 nowMs)
    {
        for (Order& order : _orders)
        {
            if (order.Bot != bot || order.Spell != spell || order.Target != target || order.Why == Reason::Own || !IsUnfired(order.State))
                continue;
            order.FiredMs = nowMs;
            SetState(order, OrderState::Fired, Reason::None, nowMs);
            if (order.OutcomeSeen)
                SetState(order, OrderState::Landed, Reason::None, nowMs);
            return order.Id;
        }
        Order own;
        own.Id = _nextId++;
        own.Party = party;
        own.Bot = bot;
        own.BotName = botName;
        own.Target = target;
        own.TargetName = targetName;
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.FiredMs = nowMs;
        _orders.push_back(own);
        SetState(_orders.back(), OrderState::Fired, Reason::Own, nowMs);
        return own.Id;
    }

    void Board::Outcome(ObjectGuid bot, uint32 spell, ObjectGuid target, uint32 nowMs)
    {
        Order* order = nullptr;
        for (Order& candidate : _orders)
            if (candidate.Bot == bot && candidate.Spell == spell && candidate.Target == target && OpenOrder(candidate)
                && candidate.State != OrderState::Issued && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (!order)
            return;
        if (order->State == OrderState::Accepted)
        {
            // The aura applied inside the cast call: the fire that follows closes it as landed.
            order->OutcomeSeen = true;
            return;
        }
        SetState(*order, OrderState::Landed, Reason::None, nowMs);
    }

    void Board::Ask(ObjectGuid party, ObjectGuid target, ObjectGuid bot, uint32 nowMs)
    {
        for (AskRecord& ask : _asks)
            if (ask.Target == target)
            {
                if (Diff(nowMs, ask.LastMs) > 2000)
                    ask.FirstMs = nowMs;
                ask.LastMs = nowMs;
                ask.Bot = bot;
                ask.Party = party;
                return;
            }
        _asks.push_back({ party, target, bot, nowMs, nowMs });
    }

    void Board::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Need> const needs = FindNeeds(snapshot, *this, config);
        for (Order& order : _orders)
        {
            if (order.Why == Reason::Own)
                continue;
            Member const* const member = snapshot.FindMember(order.Target);
            if (IsUnfired(order.State))
            {
                Agent const* const agent = snapshot.FindAgent(order.Bot);
                if (!agent || !agent->Alive)
                {
                    SetState(order, OrderState::Refused, agent ? Reason::Dead : Reason::Unknown, now);
                    continue;
                }
                if (!member || !member->Alive)
                {
                    SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                    continue;
                }
                if (Covered(*member, now))
                {
                    SetState(order, OrderState::Cancelled, Reason::Covered, now);
                    continue;
                }
                bool const needed = std::any_of(needs.begin(), needs.end(), [&](Need const& need) { return need.Target == order.Target; });
                if (!needed)
                {
                    SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                    continue;
                }
                if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) > int64(config.AckTimeoutMs))
                {
                    SetState(order, OrderState::Refused, Reason::Unknown, now);
                    continue;
                }
                // The executor refuses an accepted order its row does not cast; one it never answers again expires.
                if (order.State == OrderState::Accepted && Diff(now, order.StateMs) > int64(config.FireTimeoutMs + config.AckTimeoutMs))
                    SetState(order, OrderState::Expired, Reason::Deadline, now);
                continue;
            }
            if (order.State == OrderState::Fired)
            {
                // The aura hook is the outcome; the standing aura of this bot's external on the target is the same fact.
                if (member && member->CoverCaster == order.Bot && member->CoverSpell == order.Spell && Covered(*member, now))
                    SetState(order, OrderState::Landed, Reason::None, now);
                else if (Diff(now, order.FiredMs) > int64(config.OutcomeMs))
                    SetState(order, OrderState::Missed, Reason::NoOutcome, now);
            }
        }
        std::erase_if(_orders, [&](Order const& order)
        {
            return (!IsOpen(order.State) || order.Why == Reason::Own) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
        std::erase_if(_asks, [&](AskRecord const& ask) { return Diff(now, ask.LastMs) > 10000; });
    }

    void Board::Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<Need> needs)
    {
        _needs = std::move(needs);
        _parties = snapshot.Parties;
        for (Order& order : orders)
        {
            order.Id = _nextId++;
            order.IssuedMs = snapshot.NowMs;
            order.State = OrderState::Issued;
            order.StateMs = snapshot.NowMs;
            _orders.push_back(order);
            _changes.push_back(order);
        }
    }

    std::vector<Change> Board::TakeChanges()
    {
        std::vector<Change> out;
        out.swap(_changes);
        return out;
    }

    Order const* Board::AcceptedOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : _orders)
            if (order.Bot == bot && order.Why != Reason::Own && order.State == OrderState::Accepted)
                return &order;
        return nullptr;
    }

    bool Board::Planned(ObjectGuid party) const
    {
        return std::find(_parties.begin(), _parties.end(), party) != _parties.end();
    }

    Order const* Board::OpenOrderOn(ObjectGuid target, uint32 nowMs, uint32 inFlightMs) const
    {
        Order const* found = nullptr;
        for (Order const& order : _orders)
        {
            if (order.Target != target)
                continue;
            // An own cast is in flight until its outcome window passes (or its aura shows on the target).
            bool const open = order.Why == Reason::Own ? Diff(nowMs, order.FiredMs) <= int64(inFlightMs) : IsOpen(order.State);
            if (open && (!found || order.Id > found->Id))
                found = &order;
        }
        return found;
    }

    Need const* Board::NeedOf(ObjectGuid target) const
    {
        for (Need const& need : _needs)
            if (need.Target == target)
                return &need;
        return nullptr;
    }

    uint32 Board::AskedMs(ObjectGuid target, uint32 nowMs, uint32 holdMs, ObjectGuid* by) const
    {
        for (AskRecord const& ask : _asks)
            if (ask.Target == target && Diff(nowMs, ask.LastMs) <= int64(holdMs))
            {
                if (by)
                    *by = ask.Bot;
                return ask.LastMs ? ask.LastMs : 1;
            }
        return 0;
    }

    uint32 Board::FirstAskMs(ObjectGuid target) const
    {
        for (AskRecord const& ask : _asks)
            if (ask.Target == target)
                return ask.FirstMs;
        return 0;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    std::vector<Need> FindNeeds(Snapshot const& snapshot, Board const& board, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Need> out;
        for (Member const& member : snapshot.Members)
        {
            if (!member.Alive || Covered(member, now))
                continue;
            Need const* const previous = board.NeedOf(member.Guid);
            bool const asked = member.AskedMs != 0;
            if (member.Deadly || asked)
            {
                Need need;
                need.Party = member.Party;
                need.Target = member.Guid;
                need.Kind = member.Deadly ? NeedKind::Deadly : NeedKind::Asked;
                bool const keep = previous && Diff(now, previous->LastMs) <= int64(config.NeedHoldMs);
                need.SinceMs = keep ? previous->SinceMs : now;
                need.LastMs = now;
                out.push_back(need);
            }
            else if (previous && Diff(now, previous->LastMs) <= int64(config.NeedHoldMs))
                out.push_back(*previous);
        }
        return out;
    }

    std::vector<Order> PlanExternals(Snapshot const& snapshot, Board const& board, Config const& config, std::vector<Need>& needs)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Order> out;
        std::vector<ObjectGuid> busy;   // bots holding an open order, this plan's included
        for (Order const& order : board.Orders())
            if (OpenOrder(order))
                busy.push_back(order.Bot);

        // The deadly needs first, then the oldest.
        std::vector<Need*> ordered;
        for (Need& need : needs)
            ordered.push_back(&need);
        std::stable_sort(ordered.begin(), ordered.end(), [](Need const* a, Need const* b)
        {
            if (a->Kind != b->Kind)
                return a->Kind == NeedKind::Deadly;
            return After(b->SinceMs, a->SinceMs);
        });

        for (Need* const need : ordered)
        {
            need->NoCandidate = false;
            Member const* const member = snapshot.FindMember(need->Target);
            if (!member)
                continue;
            if (board.OpenOrderOn(need->Target, now, config.OutcomeMs))
                continue;
            // A deadly tank's own wall answers first; its row fires on the same projection.
            if (member->Tank && member->DeadlyAny && member->WallReady && Diff(now, need->SinceMs) < int64(config.WallGraceMs))
                continue;

            // Who failed this need before (refused, expired, cancelled, missed) is not asked again; the last failed order
            // is the one a new order replaces.
            std::vector<ObjectGuid> failed;
            uint64 replaces = 0;
            uint8 attempt = 0;
            for (Order const& order : board.Orders())
                if (order.Target == need->Target && order.NeedSinceMs == need->SinceMs && order.Why != Reason::Own)
                {
                    failed.push_back(order.Bot);
                    if (order.Id > replaces)
                        replaces = order.Id;
                    ++attempt;
                }

            struct Pick { Agent const* Agent; External const* External; uint32 LastOrderedMs; };
            std::vector<Pick> picks;
            for (Agent const& agent : snapshot.Agents)
            {
                if (agent.Party != need->Party || !agent.Alive || !agent.CanAct)
                    continue;
                if (std::find(busy.begin(), busy.end(), agent.Bot) != busy.end()
                    || std::find(failed.begin(), failed.end(), agent.Bot) != failed.end())
                    continue;
                if (std::find(agent.InReach.begin(), agent.InReach.end(), need->Target) == agent.InReach.end())
                    continue;
                External const* best = nullptr;
                for (External const& external : agent.Externals)
                {
                    if (external.ReadyInMs || (!external.SelfOk && agent.Bot == need->Target))
                        continue;
                    if (!best || external.RecoveryMs < best->RecoveryMs)
                        best = &external;
                }
                if (!best)
                    continue;
                uint32 last = 0;
                for (Order const& order : board.Orders())
                    if (order.Bot == agent.Bot && order.Why != Reason::Own && (!last || After(order.IssuedMs, last)))
                        last = order.IssuedMs;
                picks.push_back({ &agent, best, last });
            }
            if (picks.empty())
            {
                need->NoCandidate = true;
                continue;
            }
            std::sort(picks.begin(), picks.end(), [&](Pick const& a, Pick const& b)
            {
                if (a.External->RecoveryMs != b.External->RecoveryMs)
                    return a.External->RecoveryMs < b.External->RecoveryMs;
                if (a.LastOrderedMs != b.LastOrderedMs)
                    return !a.LastOrderedMs || (b.LastOrderedMs && After(b.LastOrderedMs, a.LastOrderedMs));
                return a.Agent->Name < b.Agent->Name;
            });
            Pick const& pick = picks.front();
            Order order;
            order.Party = need->Party;
            order.Bot = pick.Agent->Bot;
            order.BotName = pick.Agent->Name;
            order.Target = member->Guid;
            order.TargetName = member->Name;
            order.Spell = pick.External->Spell;
            order.Need = need->Kind;
            order.NeedSinceMs = need->SinceMs;
            order.ProjectedPct = member->ProjectedPct;
            order.RecoveryMs = pick.External->RecoveryMs;
            order.Attempt = attempt;
            order.Replaces = replaces;
            order.Candidates = uint32(picks.size());
            busy.push_back(order.Bot);
            out.push_back(std::move(order));
        }
        return out;
    }
}
