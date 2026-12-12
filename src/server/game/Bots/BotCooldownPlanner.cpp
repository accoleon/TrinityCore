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

#include "BotCooldownPlanner.h"
#include <algorithm>

namespace BotCooldownPlan
{
    namespace
    {
        /// An order the planner gave that is still to fire or to land (an own cast is a record, never open).
        bool OpenOrder(Order const& order)
        {
            return order.Why != Reason::Own && IsOpen(order.State);
        }
    }

    char const* KindName(WindowKind kind)
    {
        switch (kind)
        {
            case WindowKind::RaidCooldown: return "raid_cooldown";
            case WindowKind::GroupDeadly:  return "group_deadly";
        }
        return "unknown";
    }

    char const* ReasonName(Reason reason)
    {
        switch (reason)
        {
            case Reason::None:         return "";
            case Reason::Cooldown:     return "cooldown";
            case Reason::Dead:         return "dead";
            case Reason::Stunned:      return "stunned";
            case Reason::Silenced:     return "silenced";
            case Reason::NotKnown:     return "not_known";
            case Reason::Busy:         return "busy";
            case Reason::Unknown:      return "unknown";
            case Reason::WindowClosed: return "window_closed";
            case Reason::Deadline:     return "deadline";
            case Reason::NoOutcome:    return "no_outcome";
            case Reason::Own:          return "own";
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

    Window const* Snapshot::FindWindow(ObjectGuid party, uint64 key) const
    {
        for (Window const& window : Windows)
            if (window.Party == party && window.Key == key)
                return &window;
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

    uint64 Board::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, uint32 effectMs, uint32 nowMs)
    {
        for (Order& order : _orders)
        {
            if (order.Bot != bot || order.Spell != spell || order.Why == Reason::Own || !IsUnfired(order.State))
                continue;
            order.FiredMs = nowMs;
            order.EffectMs = effectMs;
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
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.FiredMs = nowMs;
        own.EffectMs = effectMs;
        _orders.push_back(own);
        SetState(_orders.back(), OrderState::Fired, Reason::Own, nowMs);
        return own.Id;
    }

    void Board::Outcome(ObjectGuid bot, uint32 nowMs)
    {
        Order* order = nullptr;
        for (Order& candidate : _orders)
            if (candidate.Bot == bot && OpenOrder(candidate) && candidate.State != OrderState::Issued && (!order || candidate.Id > order->Id))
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

    void Board::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (Order& order : _orders)
        {
            if (order.Why == Reason::Own)
                continue;
            if (IsUnfired(order.State))
            {
                Agent const* const agent = snapshot.FindAgent(order.Bot);
                if (!agent || !agent->Alive)
                {
                    SetState(order, OrderState::Refused, agent ? Reason::Dead : Reason::Unknown, now);
                    continue;
                }
                if (!snapshot.FindWindow(order.Party, order.WindowKey))
                {
                    SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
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
            if (order.State == OrderState::Fired && Diff(now, order.FiredMs) > int64(config.OutcomeMs))
                SetState(order, OrderState::Missed, Reason::NoOutcome, now);
        }
        std::erase_if(_orders, [&](Order const& order)
        {
            return (!IsOpen(order.State) || order.Why == Reason::Own) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Board::Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<std::pair<ObjectGuid, uint64>> noCandidate)
    {
        _windows = snapshot.Windows;
        _parties = snapshot.Parties;
        _noCandidate = std::move(noCandidate);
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

    bool Board::OpenWindow(ObjectGuid party, bool& noCandidate) const
    {
        bool open = false;
        noCandidate = true;
        for (Window const& window : _windows)
        {
            if (window.Party != party)
                continue;
            open = true;
            if (std::find(_noCandidate.begin(), _noCandidate.end(), std::make_pair(party, window.Key)) == _noCandidate.end())
                noCandidate = false;
        }
        if (!open)
            noCandidate = false;
        return open;
    }

    bool Board::WindowServed(ObjectGuid party, uint64 key) const
    {
        for (Order const& order : _orders)
            if (order.Party == party && order.WindowKey == key && order.Why != Reason::Own
                && (IsOpen(order.State) || order.FiredMs))
                return true;
        return false;
    }

    bool Board::EffectRunning(ObjectGuid party, uint32 nowMs) const
    {
        for (Order const& order : _orders)
        {
            if (order.Party != party)
                continue;
            if (OpenOrder(order))
                return true;
            if (order.FiredMs && After(order.FiredMs + order.EffectMs, nowMs))
                return true;
        }
        return false;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    std::vector<Order> PlanCooldowns(Snapshot const& snapshot, Board const& board, Config const& /*config*/,
        std::vector<std::pair<ObjectGuid, uint64>>& noCandidate)
    {
        std::vector<Order> out;
        std::vector<ObjectGuid> busy;   // bots holding an open order, this plan's included
        for (Order const& order : board.Orders())
            if (OpenOrder(order))
                busy.push_back(order.Bot);
        std::vector<ObjectGuid> served;  // parties a window was served for in this plan

        std::vector<Window const*> windows;
        for (Window const& window : snapshot.Windows)
            windows.push_back(&window);
        // A raid damage event before a group-deadly window: the encounter's own window takes the party's cooldown.
        std::stable_sort(windows.begin(), windows.end(), [](Window const* a, Window const* b)
        {
            if (a->Kind != b->Kind)
                return a->Kind == WindowKind::RaidCooldown;
            return After(b->StartMs, a->StartMs);
        });

        for (Window const* const window : windows)
        {
            if (board.WindowServed(window->Party, window->Key))
                continue;
            if (std::find(served.begin(), served.end(), window->Party) != served.end())
                continue;
            if (board.EffectRunning(window->Party, snapshot.NowMs))
                continue;

            // Who failed this window before (refused, expired, cancelled) is not asked again; the last failed order is the
            // one a new order replaces. A fired order serves its window whatever its outcome: its cooldown is spent.
            std::vector<ObjectGuid> failed;
            uint64 replaces = 0;
            uint8 attempt = 0;
            for (Order const& order : board.Orders())
                if (order.Party == window->Party && order.WindowKey == window->Key && order.Why != Reason::Own)
                {
                    failed.push_back(order.Bot);
                    if (order.Id > replaces)
                        replaces = order.Id;
                    ++attempt;
                }

            struct Pick { Agent const* Agent; Cooldown const* Cooldown; uint32 LastOrderedMs; };
            std::vector<Pick> picks;
            for (Agent const& agent : snapshot.Agents)
            {
                if (agent.Party != window->Party || !agent.Alive || !agent.CanAct)
                    continue;
                if (std::find(busy.begin(), busy.end(), agent.Bot) != busy.end()
                    || std::find(failed.begin(), failed.end(), agent.Bot) != failed.end())
                    continue;
                Cooldown const* best = nullptr;
                for (Cooldown const& cooldown : agent.Cooldowns)
                {
                    bool const fits = window->Kind == WindowKind::RaidCooldown ? cooldown.Raid : cooldown.Deadly;
                    if (!fits || cooldown.ReadyInMs)
                        continue;
                    if (!best || cooldown.RecoveryMs < best->RecoveryMs)
                        best = &cooldown;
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
                noCandidate.emplace_back(window->Party, window->Key);
                continue;
            }
            std::sort(picks.begin(), picks.end(), [&](Pick const& a, Pick const& b)
            {
                if (a.Agent->Healer != b.Agent->Healer)
                    return a.Agent->Healer;
                if (a.Cooldown->RecoveryMs != b.Cooldown->RecoveryMs)
                    return a.Cooldown->RecoveryMs < b.Cooldown->RecoveryMs;
                if (a.LastOrderedMs != b.LastOrderedMs)
                    return !a.LastOrderedMs || (b.LastOrderedMs && After(b.LastOrderedMs, a.LastOrderedMs));
                return a.Agent->Name < b.Agent->Name;
            });
            Pick const& pick = picks.front();
            Order order;
            order.Party = window->Party;
            order.Bot = pick.Agent->Bot;
            order.BotName = pick.Agent->Name;
            order.Spell = pick.Cooldown->Spell;
            order.EffectMs = pick.Cooldown->EffectMs;
            order.WindowKey = window->Key;
            order.Kind = window->Kind;
            order.DriverSpell = window->DriverSpell;
            order.WindowStartMs = window->StartMs;
            order.WindowEndMs = window->EndMs;
            order.Rank = pick.Agent->Healer ? 0 : 1;
            order.Attempt = attempt;
            order.Replaces = replaces;
            busy.push_back(order.Bot);
            served.push_back(window->Party);
            out.push_back(std::move(order));
        }
        return out;
    }
}
