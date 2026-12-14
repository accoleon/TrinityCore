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
#include <cstdlib>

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

    // ---- Lane -------------------------------------------------------------------------------------------------------

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && order->Kind == OrderKind::GroupCooldown ? order : nullptr;
    }

    uint64 Lane::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, uint32 effectMs, uint32 nowMs)
    {
        // The order the outcome inside the cast call marked is the one that fired (`Outcome` marks the bot's latest
        // accepted order); without a mark, the bot's first unfired order of the spell.
        Order* fired = nullptr;
        for (Order& order : _board.Of(OrderKind::GroupCooldown))
        {
            if (order.Bot != bot || order.Spell != spell || order.Why == Reason::Own || !IsUnfired(order.State))
                continue;
            if (!fired || (order.Cooldown.OutcomeSeen && !fired->Cooldown.OutcomeSeen))
                fired = &order;
        }
        if (fired)
        {
            Order& order = *fired;
            order.Cooldown.FiredMs = nowMs;
            order.Cooldown.EffectMs = effectMs;
            _board.SetState(order, OrderState::Fired, Reason::None, nowMs);
            if (order.Cooldown.OutcomeSeen)
                _board.SetState(order, OrderState::Landed, Reason::None, nowMs);
            return order.Id;
        }
        Order own;
        own.Kind = OrderKind::GroupCooldown;
        own.Party = party;
        own.Bot = bot;
        own.BotName = botName;
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.Cooldown.FiredMs = nowMs;
        own.Cooldown.EffectMs = effectMs;
        Order& added = _board.Add(std::move(own));
        _board.SetState(added, OrderState::Fired, Reason::Own, nowMs);
        return added.Id;
    }

    void Lane::Outcome(ObjectGuid bot, uint32 nowMs)
    {
        Order* order = nullptr;
        for (Order& candidate : _board.Of(OrderKind::GroupCooldown))
            if (candidate.Bot == bot && OpenOrder(candidate) && candidate.State != OrderState::Issued && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (!order)
            return;
        if (order->State == OrderState::Accepted)
        {
            // The aura applied inside the cast call: the fire that follows closes it as landed.
            order->Cooldown.OutcomeSeen = true;
            return;
        }
        _board.SetState(*order, OrderState::Landed, Reason::None, nowMs);
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (Order& order : _board.Of(OrderKind::GroupCooldown))
        {
            if (order.Why == Reason::Own)
                continue;
            if (IsUnfired(order.State))
            {
                Agent const* const agent = snapshot.FindAgent(order.Bot);
                if (!agent || !agent->Alive)
                {
                    _board.SetState(order, OrderState::Refused, agent ? Reason::Dead : Reason::Unknown, now);
                    continue;
                }
                if (!snapshot.FindWindow(order.Party, order.Cooldown.WindowKey))
                {
                    _board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
                    continue;
                }
                if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) > int64(config.AckTimeoutMs))
                {
                    _board.SetState(order, OrderState::Refused, Reason::Unknown, now);
                    continue;
                }
                // The executor refuses an accepted order its row does not cast; one it never answers again expires.
                if (order.State == OrderState::Accepted && Diff(now, order.StateMs) > int64(config.FireTimeoutMs + config.AckTimeoutMs))
                    _board.SetState(order, OrderState::Expired, Reason::Deadline, now);
                continue;
            }
            if (order.State == OrderState::Fired && Diff(now, order.Cooldown.FiredMs) > int64(config.OutcomeMs))
                _board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
        }
        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::GroupCooldown && (!IsOpen(order.State) || order.Why == Reason::Own)
                && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<std::pair<ObjectGuid, uint64>> noCandidate)
    {
        _state.Windows = snapshot.Windows;
        _state.Parties = snapshot.Parties;
        _state.NoCandidate = std::move(noCandidate);
        for (Order& order : orders)
            _board.Issue(std::move(order), snapshot.NowMs);
    }

    Order const* Lane::AcceptedOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && order.Why != Reason::Own && order.State == OrderState::Accepted)
                return &order;
        return nullptr;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    bool Lane::OpenWindow(ObjectGuid party, bool& noCandidate) const
    {
        bool open = false;
        noCandidate = true;
        for (Window const& window : _state.Windows)
        {
            if (window.Party != party)
                continue;
            open = true;
            if (std::find(_state.NoCandidate.begin(), _state.NoCandidate.end(), std::make_pair(party, window.Key)) == _state.NoCandidate.end())
                noCandidate = false;
        }
        if (!open)
            noCandidate = false;
        return open;
    }

    bool Lane::WindowServed(ObjectGuid party, uint64 key) const
    {
        for (Order const& order : Orders())
            if (order.Party == party && order.Cooldown.WindowKey == key && order.Why != Reason::Own
                && (IsOpen(order.State) || order.Cooldown.FiredMs))
                return true;
        return false;
    }

    bool Lane::EffectRunning(ObjectGuid party, uint32 nowMs) const
    {
        for (Order const& order : Orders())
        {
            if (order.Party != party)
                continue;
            if (OpenOrder(order))
                return true;
            if (order.Cooldown.FiredMs && After(order.Cooldown.FiredMs + order.Cooldown.EffectMs, nowMs))
                return true;
        }
        return false;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    std::vector<Order> PlanCooldowns(Snapshot const& snapshot, Lane const& lane, Config const& /*config*/,
        std::vector<std::pair<ObjectGuid, uint64>>& noCandidate)
    {
        std::vector<Order> out;
        std::vector<ObjectGuid> busy;   // bots holding an open order, this plan's included
        for (Order const& order : lane.Orders())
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
            if (lane.WindowServed(window->Party, window->Key))
                continue;
            if (std::find(served.begin(), served.end(), window->Party) != served.end())
                continue;
            if (lane.EffectRunning(window->Party, snapshot.NowMs))
                continue;

            // Who failed this window before (refused, expired, cancelled) is not asked again; the last failed order is the
            // one a new order replaces. A fired order serves its window whatever its outcome: its cooldown is spent.
            std::vector<ObjectGuid> failed;
            uint64 replaces = 0;
            uint8 attempt = 0;
            for (Order const& order : lane.Orders())
                if (order.Party == window->Party && order.Cooldown.WindowKey == window->Key && order.Why != Reason::Own)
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
                    || std::find(failed.begin(), failed.end(), agent.Bot) != failed.end()
                    || BotOrder::BusyForOtherKind(lane.Board(), agent.Bot, OrderKind::GroupCooldown))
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
                for (Order const& order : lane.Orders())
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
                bool const aPlanned = !window->Planned.IsEmpty() && a.Agent->Bot == window->Planned;
                bool const bPlanned = !window->Planned.IsEmpty() && b.Agent->Bot == window->Planned;
                if (aPlanned != bPlanned)
                    return aPlanned;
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
            order.Kind = OrderKind::GroupCooldown;
            order.Party = window->Party;
            order.Bot = pick.Agent->Bot;
            order.BotName = pick.Agent->Name;
            order.Spell = pick.Cooldown->Spell;
            order.Cooldown.EffectMs = pick.Cooldown->EffectMs;
            order.Cooldown.WindowKey = window->Key;
            order.Cooldown.Window = window->Kind;
            order.Cooldown.DriverSpell = window->DriverSpell;
            order.Cooldown.WindowStartMs = window->StartMs;
            order.Cooldown.WindowEndMs = window->EndMs;
            order.Cooldown.Rank = pick.Agent->Healer ? 0 : 1;
            order.Attempt = attempt;
            order.Replaces = replaces;
            busy.push_back(order.Bot);
            served.push_back(window->Party);
            out.push_back(std::move(order));
        }
        return out;
    }

    float WindowDamage(std::vector<WindowSpell> const& spells, uint32 windowMs)
    {
        auto const castShare = [windowMs](WindowSpell const& spell)
        {
            float const total = std::max(0.0f, spell.Total);
            return spell.DurationMs > float(windowMs) && spell.DurationMs > 0.0f ? total * float(windowMs) / spell.DurationMs : total;
        };
        bool const castLearned = std::any_of(spells.begin(), spells.end(), [](WindowSpell const& spell) { return spell.Cast && spell.HasCast; });
        float damage = 0.0f;
        for (WindowSpell const& spell : spells)
        {
            if (spell.HasCast)
                damage += castShare(spell);
            else if (spell.HasHit && (spell.Cast || !castLearned))
                damage += std::max(0.0f, spell.Average);
        }
        return damage;
    }

    bool HoldsOwnCooldowns(std::vector<PlanEntry> const& sequence, ObjectGuid bot, uint32 spell, uint32 nowMs, uint32 leadMs)
    {
        return std::any_of(sequence.begin(), sequence.end(), [&](PlanEntry const& entry)
        {
            return entry.Status == PlanStatus::Planned && entry.Row.Bot == bot && (!spell || entry.Row.Spell == spell)
                && After(nowMs + entry.Row.RecoveryMs, entry.Row.StartMs - leadMs);
        });
    }

    std::vector<PlanRow> PlanSequence(std::vector<UpcomingWindow> const& windows, std::vector<Agent> const& agents, uint32 nowMs,
        uint32 leadMs, std::vector<PlanRow> const& fixed)
    {
        auto const fireOf = [&](uint32 startMs) { return After(startMs, nowMs + leadMs) ? startMs - leadMs : nowMs; };
        struct Use { ObjectGuid Bot; uint32 Spell; uint32 FireMs; };
        std::vector<Use> uses;
        std::vector<std::pair<ObjectGuid, uint32>> rowsOf;   // rows per bot, this plan's and the fixed ones
        auto const countOf = [&](ObjectGuid bot) -> uint32
        {
            for (auto const& [guid, count] : rowsOf)
                if (guid == bot)
                    return count;
            return 0;
        };
        auto const addRow = [&](ObjectGuid bot)
        {
            for (auto& [guid, count] : rowsOf)
                if (guid == bot)
                {
                    ++count;
                    return;
                }
            rowsOf.emplace_back(bot, 1);
        };
        std::vector<uint64> taken;
        // The time a planned row holds for its party: its window, and its cooldown's effect from its order's fire.
        struct Span { ObjectGuid Party; uint32 StartMs; uint32 EndMs; };
        std::vector<Span> held;
        auto const hold = [&](PlanRow const& row, uint32 fireMs)
        {
            held.push_back({ row.Party, row.StartMs, row.EndMs });
            held.push_back({ row.Party, fireMs, fireMs + row.EffectMs });
        };
        auto const overlapsHeld = [&](UpcomingWindow const& window)
        {
            for (Span const& span : held)
                if (span.Party == window.Party && After(span.EndMs, window.StartMs) && After(window.EndMs, span.StartMs))
                    return true;
            return false;
        };
        for (PlanRow const& row : fixed)
        {
            uses.push_back({ row.Bot, row.Spell, fireOf(row.StartMs) });
            addRow(row.Bot);
            taken.push_back(row.WindowKey);
            hold(row, fireOf(row.StartMs));
        }

        std::vector<UpcomingWindow const*> order;
        for (UpcomingWindow const& window : windows)
            if (std::find(taken.begin(), taken.end(), window.Key) == taken.end())
                order.push_back(&window);
        std::stable_sort(order.begin(), order.end(), [](UpcomingWindow const* a, UpcomingWindow const* b)
        {
            if (a->Weight != b->Weight)
                return a->Weight > b->Weight;
            return After(b->StartMs, a->StartMs);
        });

        std::vector<PlanRow> out;
        for (UpcomingWindow const* const window : order)
        {
            if (std::find(taken.begin(), taken.end(), window->Key) != taken.end())
                continue;
            // A window that overlaps a planned row's window or its cooldown's effect is that row's: one raid cooldown at a time.
            if (overlapsHeld(*window))
                continue;
            uint32 const fireMs = fireOf(window->StartMs);
            Agent const* bestAgent = nullptr;
            Cooldown const* bestCooldown = nullptr;
            bool bestPlanned = false;
            for (Agent const& agent : agents)
            {
                if (agent.Party != window->Party || !agent.Alive || !agent.Healer)
                    continue;
                bool const planned = !window->Planned.IsEmpty() && agent.Bot == window->Planned;
                for (Cooldown const& cooldown : agent.Cooldowns)
                {
                    if (!cooldown.Raid)
                        continue;
                    if (After(nowMs + cooldown.ReadyInMs, fireMs))
                        continue;
                    bool clash = false;
                    for (Use const& use : uses)
                        if (use.Bot == agent.Bot && use.Spell == cooldown.Spell
                            && std::abs(Diff(fireMs, use.FireMs)) < int64(cooldown.RecoveryMs))
                            clash = true;
                    if (clash)
                        continue;
                    if (!bestAgent)
                    {
                        bestAgent = &agent;
                        bestCooldown = &cooldown;
                        bestPlanned = planned;
                        continue;
                    }
                    uint32 const rows = countOf(agent.Bot), bestRows = countOf(bestAgent->Bot);
                    bool better = false;
                    if (planned != bestPlanned)
                        better = planned;
                    else if (planned && (cooldown.Spell == window->PlannedSpell) != (bestCooldown->Spell == window->PlannedSpell))
                        better = cooldown.Spell == window->PlannedSpell;
                    else if (rows != bestRows)
                        better = rows < bestRows;
                    else if (cooldown.RecoveryMs != bestCooldown->RecoveryMs)
                        better = cooldown.RecoveryMs > bestCooldown->RecoveryMs;
                    else if (agent.Name != bestAgent->Name)
                        better = agent.Name < bestAgent->Name;
                    else
                        better = cooldown.Spell < bestCooldown->Spell;
                    if (better)
                    {
                        bestAgent = &agent;
                        bestCooldown = &cooldown;
                        bestPlanned = planned;
                    }
                }
            }
            if (!bestAgent)
                continue;
            PlanRow row;
            row.WindowKey = window->Key;
            row.Party = window->Party;
            row.DriverSpell = window->DriverSpell;
            row.StartMs = window->StartMs;
            row.EndMs = window->EndMs;
            row.Weight = window->Weight;
            row.Bot = bestAgent->Bot;
            row.BotName = bestAgent->Name;
            row.Spell = bestCooldown->Spell;
            row.RecoveryMs = bestCooldown->RecoveryMs;
            row.EffectMs = bestCooldown->EffectMs;
            uses.push_back({ row.Bot, row.Spell, fireMs });
            addRow(row.Bot);
            taken.push_back(row.WindowKey);
            hold(row, fireMs);
            out.push_back(std::move(row));
        }
        std::stable_sort(out.begin(), out.end(), [](PlanRow const& a, PlanRow const& b) { return After(b.StartMs, a.StartMs); });
        return out;
    }
}
