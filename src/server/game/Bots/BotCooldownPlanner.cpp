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
#include <optional>
#include <cmath>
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

    bool Lane::OpenOnlyPhysical(ObjectGuid party) const
    {
        bool open = false;
        for (Window const& window : _state.Windows)
            if (window.Party == party)
            {
                if (window.MagicShare >= MagicEnough)
                    return false;
                open = true;
            }
        return open;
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

    bool Lane::WindowServed(ObjectGuid party, uint64 key, bool overwhelmed) const
    {
        for (Order const& order : Orders())
            if (order.Party == party && order.Cooldown.WindowKey == key && order.Why != Reason::Own
                && (IsOpen(order.State) || (order.Cooldown.FiredMs && !overwhelmed)))
                return true;
        return false;
    }

    bool Lane::EffectRunning(ObjectGuid party, uint32 nowMs, bool overwhelmed) const
    {
        for (Order const& order : Orders())
        {
            if (order.Party != party)
                continue;
            if (OpenOrder(order))
                return true;
            if (order.Cooldown.FiredMs && After(order.Cooldown.FiredMs
                + (overwhelmed ? std::min(order.Cooldown.EffectMs, OverwhelmedMs) : order.Cooldown.EffectMs), nowMs))
                return true;
        }
        return false;
    }

    bool Lane::FiredWithin(ObjectGuid bot, uint32 withinMs, uint32 nowMs) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && order.Cooldown.FiredMs && After(order.Cooldown.FiredMs + withinMs, nowMs))
                return true;
        return false;
    }

    void Pressure::Add(float lostPct, float healthPct)
    {
        LostPct += lostPct;
        LowPct = std::min(LowPct, healthPct);
        if (healthPct <= ReserveLowPct)
            ++Dying;
    }

    bool DamageLanded(Pressure const& pressure)
    {
        return pressure.LowPct <= ReserveLowPct || (pressure.LostPct >= LandedLostPct && pressure.LowPct <= LandedLowPct);
    }

    bool Overwhelmed(Pressure const& pressure)
    {
        return pressure.LostPct >= OverwhelmedLostPct && pressure.LowPct <= ReserveLowPct;
    }

    bool KeptInReserve(Lane const& lane, ObjectGuid bot, Pressure const& pressure, uint32 nowMs)
    {
        return pressure.Dying < ReserveDying && lane.FiredWithin(bot, Overwhelmed(pressure) ? OverwhelmedMs : ReserveMs, nowMs);
    }

    void NoteStrike(std::vector<PartyStrike>& strikes, ObjectGuid caster, uint32 spell, uint32 landMs, uint32 endMs)
    {
        for (PartyStrike& strike : strikes)
            if (strike.Caster == caster && strike.Spell == spell && !After(landMs, strike.EndMs))
            {
                strike.LandMs = After(strike.LandMs, landMs) ? landMs : strike.LandMs;
                strike.EndMs = After(endMs, strike.EndMs) ? endMs : strike.EndMs;
                return;
            }
        strikes.push_back({ caster, spell, landMs, landMs, endMs });
    }

    bool SavesMarked(float healthPct, float absorbPct, float hitPct, float meanPct, GroupGuard const& guard)
    {
        return hitPct - absorbPct >= healthPct
            && (meanPct + MarkedHitSlackPct) * (1.0f - std::clamp(guard.Share, 0.0f, 1.0f)) - absorbPct < healthPct + guard.HealthPct;
    }

    bool KeepsLast(uint32 ready, bool striker, Pressure const& pressure)
    {
        return striker && ready <= 1 && !NeedsSecond(pressure);
    }

    bool NeedsSecond(Pressure const& pressure)
    {
        return pressure.Dying >= ReserveDying || pressure.LowPct <= LastLowPct;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    std::vector<Order> PlanCooldowns(Snapshot const& snapshot, Lane const& lane, Config const& config,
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
        // A hit that kills one member first, then a raid damage event before a group-deadly window: the encounter's own window takes the party's
        // cooldown.
        std::stable_sort(windows.begin(), windows.end(), [](Window const* a, Window const* b)
        {
            if (a->Marked != b->Marked)
                return a->Marked;
            if (a->Kind != b->Kind)
                return a->Kind == WindowKind::RaidCooldown;
            if (a->Strike != b->Strike)
                return a->Strike;
            return After(b->StartMs, a->StartMs);
        });

        for (Window const* const window : windows)
        {
            if (lane.WindowServed(window->Party, window->Key, window->Overwhelmed))
                continue;
            if (std::find(served.begin(), served.end(), window->Party) != served.end())
                continue;
            // A marked member dies with whatever runs now on it.
            if (!window->Marked && lane.EffectRunning(window->Party, snapshot.NowMs, window->Overwhelmed))
                continue;
            if (window->Kind == WindowKind::GroupDeadly && !window->Strike && Diff(window->EndMs, snapshot.NowMs) < int64(config.LeastLeftMs))
                continue;

            // Who failed this window before (refused, expired, cancelled) is not asked again; the last failed order is the
            // one a new order replaces. A fired order serves its window whatever its outcome: its cooldown is spent.
            std::vector<ObjectGuid> failed;
            uint64 replaces = 0;
            uint8 attempt = 0;
            for (Order const& order : lane.Orders())
                if (order.Party == window->Party && order.Cooldown.WindowKey == window->Key && order.Why != Reason::Own)
                {
                    // A cooldown given back to the plan may be asked for again when a member dies after all.
                    if (order.Why != Reason::Held && (!window->Overwhelmed || !order.Cooldown.FiredMs))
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
                    if (window->Marked)
                    {
                        // A cooldown the plan holds is ready: the member dies before the window it is held for.
                        if ((cooldown.ReadyInMs && !cooldown.Held) || cooldown.Reserved || std::none_of(window->Savers.begin(), window->Savers.end(),
                            [&](std::pair<ObjectGuid, uint32> const& saver) { return saver.first == agent.Bot && saver.second == cooldown.Spell; }))
                            continue;
                    }
                    else if (bool const fits = window->Kind == WindowKind::RaidCooldown ? cooldown.Raid : cooldown.Deadly;
                        !fits || !Protects(cooldown, *window) || cooldown.ReadyInMs || (cooldown.Reserved && !window->Strike))
                        continue;
                    if (!best || (cooldown.Held != best->Held ? best->Held : window->Uneven && cooldown.Evens != best->Evens ? cooldown.Evens
                        : cooldown.RecoveryMs < best->RecoveryMs))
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
                if (a.Cooldown->Held != b.Cooldown->Held)
                    return b.Cooldown->Held;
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

    std::optional<std::size_t> OpeningCast(std::vector<EventCast> const& casts, uint32 declared)
    {
        std::optional<std::size_t> found;
        for (std::size_t i = 0; i < casts.size(); ++i)
            if (casts[i].Own && (!found || casts[i].Site < casts[*found].Site
                || (casts[i].Site == casts[*found].Site && declared && casts[i].Spell == declared)))
                found = i;
        return found;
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

    float DeclaredDamage(float hitDamage, float share, uint32 hits)
    {
        return std::max(1.0f, hitDamage * share * float(hits));
    }

    std::optional<std::size_t> HitMember(std::vector<Weighable> const& members)
    {
        for (std::size_t i = 0; i < members.size(); ++i)
            if (members[i].Alive && members[i].Aimed)
                return i;
        for (std::size_t i = 0; i < members.size(); ++i)
            if (members[i].Alive && !members[i].Tank)
                return i;
        return std::nullopt;
    }

    bool AnsweredByPlan(std::vector<PlanEntry> const& sequence, ObjectGuid caster, uint32 startMs, uint32 sameEventMs)
    {
        return std::any_of(sequence.begin(), sequence.end(), [&](PlanEntry const& entry)
        {
            return entry.Status != PlanStatus::Replanned && entry.Status != PlanStatus::Cancelled
                && entry.Row.Caster == caster && std::abs(Diff(entry.Row.StartMs, startMs)) <= int64(sameEventMs);
        });
    }

    bool StillLanding(uint32 dueMs, uint32 landMs, std::vector<uint32> const& lands, uint32 nowMs, uint32 sameEventMs)
    {
        constexpr uint32 StartSlackMs = 500;    // the boss's timer and the plan's clock tick apart
        return After(landMs, nowMs) && !After(dueMs, nowMs + StartSlackMs)
            && std::none_of(lands.begin(), lands.end(), [&](uint32 other) { return std::abs(Diff(other, landMs)) <= int64(sameEventMs); });
    }

    bool ReactiveHeld(std::vector<std::pair<uint32, uint32>> const& fresh, float lowPct, float dieNowPct, uint32 nowMs)
    {
        return lowPct > dieNowPct && std::any_of(fresh.begin(), fresh.end(), [&](std::pair<uint32, uint32> const& span) { return After(span.second, nowMs); });
    }

    float MemberHealPerSec(double partyHeal, double ownHealing, uint32 alive)
    {
        if (!alive)
            return 0.0f;
        return float(std::max(0.0, partyHeal) / double(alive) + std::max(0.0, ownHealing) / double(std::max<uint32>(1, alive - 1)));
    }

    void NoteEventDue(EventRepeat& repeat, uint32 dueMs, uint32 nowMs, uint32 sameEventMs)
    {
        if (repeat.DueMs && !After(repeat.DueMs, nowMs) && Diff(dueMs, repeat.DueMs) > int64(sameEventMs))
            repeat.EveryMs = uint32(Diff(dueMs, repeat.DueMs));
        repeat.DueMs = dueMs;
    }

    uint32 FightLeftMs(uint64 health, uint64 lost, uint32 elapsedMs, uint32 settleMs)
    {
        if (!lost || elapsedMs < settleMs)
            return 0;
        return uint32(std::min(double(health) * double(elapsedMs) / double(lost), 3600000.0));
    }

    float TurnChance(int64 inMs, uint32 leftMs)
    {
        if (inMs <= int64(leftMs))
            return 1.0f;
        return leftMs ? std::max(0.0f, 1.0f - float(inMs - int64(leftMs)) / (FightLeftSlack * float(leftMs))) : 0.0f;
    }

    float DeclaredTurnChance(bool soonest, int64 inMs, uint32 leftMs)
    {
        return soonest || !leftMs ? 1.0f : TurnChance(inMs, leftMs);
    }

    std::vector<UpcomingWindow> ExpectedRepeats(UpcomingWindow const& window, uint32 everyMs, uint32 leftMs, uint32 nowMs, bool slack)
    {
        std::vector<UpcomingWindow> out;
        if (!everyMs || int64(everyMs) <= Diff(window.EndMs, window.StartMs))
            return out;
        for (uint32 turn = 1; turn <= MaxExpectedRepeats; ++turn)
        {
            UpcomingWindow later = window;
            later.StartMs += turn * everyMs;
            later.EndMs += turn * everyMs;
            later.PastEnd = Diff(later.EndMs, nowMs) > int64(leftMs);
            if (later.PastEnd && (!slack || TurnChance(Diff(later.EndMs, nowMs), leftMs) <= 0.0f))
                break;
            later.Fresh = false;
            later.Expected = true;
            later.Planned.Clear();
            later.PlannedSpell = 0;
            out.push_back(later);
        }
        return out;
    }

    void KeepRunning(std::vector<DueWindow>& running, std::vector<DueWindow> const& last, std::vector<DueWindow> const& pending, uint32 nowMs,
        uint32 leadMs, uint32 sameEventMs)
    {
        constexpr uint32 StartSlackMs = 500;    // the boss's timer and the plan's clock tick apart
        auto const listed = [&](std::vector<DueWindow> const& windows, DueWindow const& of)
        {
            return std::any_of(windows.begin(), windows.end(), [&](DueWindow const& other)
            {
                return other.Window.Key == of.Window.Key && std::abs(Diff(other.DueMs, of.DueMs)) <= int64(sameEventMs);
            });
        };
        for (DueWindow const& window : last)
            if (!After(window.DueMs, nowMs + StartSlackMs) && !listed(running, window))
                running.push_back(window);
        std::erase_if(running, [&](DueWindow const& window)
        {
            return After(nowMs + leadMs, window.Window.StartMs) || listed(pending, window);
        });
    }

    void ProjectWindows(std::vector<UpcomingWindow>& windows, float meanHealth, float meanMax, float healPerSec, uint32 nowMs,
        bool met, float fullShare, float heavyShare, OwnGuard const& guard)
    {
        std::vector<UpcomingWindow*> order;
        for (UpcomingWindow& window : windows)
            order.push_back(&window);
        std::stable_sort(order.begin(), order.end(), [](UpcomingWindow const* a, UpcomingWindow const* b) { return After(b->StartMs, a->StartMs); });
        float health = meanHealth;
        uint32 at = nowMs;
        for (UpcomingWindow* const window : order)
        {
            if (After(window->StartMs, at))
            {
                health = std::min(meanMax, health + std::max(0.0f, healPerSec) * float(Diff(window->StartMs, at)) / 1000.0f);
                at = window->StartMs;
            }
            window->Projected = std::max(health, 1.0f);
            // The members outlive it on their health and the healing they receive while its damage lands.
            int64 const landing = window->DamageMs >= 0 ? int64(window->DamageMs) : std::max<int64>(0, Diff(window->EndMs, window->StartMs));
            float const healed = std::max({ 0.0f, healPerSec, guard.HealPerSec }) * float(landing) / 1000.0f;
            window->Fresh = !met && window == order.front() && !window->Expected && meanMax > 0.0f && health >= fullShare * meanMax
                && window->Weight * (1.0f - std::clamp(guard.Cover, 0.0f, 1.0f)) < health + std::max(0.0f, guard.Absorb) + healed;
            window->Need = window->Weight >= heavyShare * window->Projected ? 2 : 1;
            health = std::max(0.0f, health - window->Weight * std::clamp(window->Struck, 0.0f, 1.0f));
        }
    }

    std::vector<PlanRow> PlanSequence(std::vector<UpcomingWindow> const& windows, std::vector<Agent> const& agents, uint32 nowMs,
        uint32 leadMs, std::vector<PlanRow> const& fixed)
    {
        auto const fireOf = [&](uint32 startMs) { return After(startMs, nowMs + leadMs) ? startMs - leadMs : nowMs; };
        struct Use { ObjectGuid Bot; uint32 Spell; uint32 FireMs; uint32 LatestMs; };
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
            uses.push_back({ row.Bot, row.Spell, fireOf(row.StartMs), fireOf(row.StartMs) });
            addRow(row.Bot);
            taken.push_back(row.WindowKey);
            hold(row, fireOf(row.StartMs));
        }

        std::vector<UpcomingWindow const*> order;
        for (UpcomingWindow const& window : windows)
            if (!window.Fresh && std::find(taken.begin(), taken.end(), window.Key) == taken.end())
                order.push_back(&window);
        bool const wholeFight = std::any_of(order.begin(), order.end(), [](UpcomingWindow const* window) { return window->Expected; });
        float fullest = 1.0f;
        for (UpcomingWindow const* const window : order)
            fullest = std::max(fullest, window->Projected);
        // What a window leaves of its projected health, the members' own defensives planned for it counted.
        auto const leaves = [](UpcomingWindow const& window)
        {
            return window.Projected - window.Weight * (1.0f - std::clamp(window.Cover, 0.0f, 1.0f));
        };
        float worst = order.empty() ? 0.0f : leaves(*order.front());
        for (UpcomingWindow const* const window : order)
            worst = std::min(worst, leaves(*window));
        std::stable_sort(order.begin(), order.end(), [&](UpcomingWindow const* a, UpcomingWindow const* b)
        {
            if (a->PastEnd != b->PastEnd)
                return b->PastEnd;
            float left = a->Projected - a->Weight, right = b->Projected - b->Weight;
            if (wholeFight)
            {
                left = std::floor((leaves(*a) - worst) * 10.0f / fullest);
                right = std::floor((leaves(*b) - worst) * 10.0f / fullest);
            }
            if (left != right)
                return left < right;
            // A raid cooldown takes more from a hit on every member than from one on a part of them.
            if (wholeFight && a->Struck != b->Struck)
                return a->Struck > b->Struck;
            return After(b->StartMs, a->StartMs);
        });

        std::vector<PlanRow> out;
        auto const latestOf = [&](UpcomingWindow const& window)
        {
            uint32 const orderMs = fireOf(window.StartMs);
            uint32 const untilMs = ServedUntil(window.StartMs, window.EndMs);
            return After(untilMs, orderMs) ? untilMs : orderMs;
        };
        // When a cooldown is cast for a window: back from its ready time and its uses before, and back again for its uses after.
        auto const castOf = [&](Agent const& agent, Cooldown const& cooldown, UpcomingWindow const& window, std::vector<Use> const& others)
            -> std::optional<uint32>
        {
            uint32 const orderMs = fireOf(window.StartMs);
            uint32 castMs = After(nowMs + cooldown.ReadyInMs, orderMs) ? nowMs + cooldown.ReadyInMs : orderMs;
            for (Use const& use : others)
                if (use.Bot == agent.Bot && use.Spell == cooldown.Spell && !After(use.FireMs, orderMs)
                    && After(use.FireMs + cooldown.RecoveryMs, castMs))
                    castMs = use.FireMs + cooldown.RecoveryMs;
            if (After(castMs, latestOf(window)) || std::any_of(others.begin(), others.end(), [&](Use const& use)
                {
                    return use.Bot == agent.Bot && use.Spell == cooldown.Spell && After(use.FireMs, orderMs)
                        && After(castMs + cooldown.RecoveryMs, use.LatestMs);
                }))
                return std::nullopt;
            return castMs;
        };
        auto const give = [&](UpcomingWindow const& window, Agent const& agent, Cooldown const& cooldown, uint32 fireMs)
        {
            PlanRow row;
            row.WindowKey = window.Key;
            row.Caster = window.Caster;
            row.Party = window.Party;
            row.DriverSpell = window.DriverSpell;
            row.StartMs = window.StartMs;
            row.EndMs = window.EndMs;
            row.Weight = window.Weight;
            row.Projected = window.Projected;
            row.Bot = agent.Bot;
            row.BotName = agent.Name;
            row.Spell = cooldown.Spell;
            row.RecoveryMs = cooldown.RecoveryMs;
            row.EffectMs = cooldown.EffectMs;
            row.DamageMs = window.DamageMs;
            row.Cover = window.Cover;
            row.Struck = window.Struck;
            uses.push_back({ row.Bot, row.Spell, fireMs, latestOf(window) });
            addRow(row.Bot);
            taken.push_back(row.WindowKey);
            hold(row, fireMs);
            out.push_back(std::move(row));
        };
        std::vector<Use> const fixedUses = uses;
        std::vector<Span> const fixedHeld = held;
        std::vector<uint64> const fixedTaken = taken;
        std::vector<std::pair<ObjectGuid, uint32>> const fixedRows = rowsOf;
        // No cooldown is left for a window: the ones given to the windows before it are dealt again, so that each of them keeps
        // one and this window gets one too. Without such a deal the rows stand.
        auto const hasRow = [&](UpcomingWindow const& window)
        {
            return std::any_of(out.begin(), out.end(), [&](PlanRow const& row) { return row.WindowKey == window.Key; });
        };
        auto const reassign = [&](std::vector<UpcomingWindow const*> covered, UpcomingWindow const* without = nullptr) -> bool
        {
            struct Choice { UpcomingWindow const* For; Agent const* Holder; Cooldown const* Spell; uint32 FireMs; };
            for (UpcomingWindow const* const window : order)
                if (window != without && hasRow(*window))
                    covered.push_back(window);
            std::stable_sort(covered.begin(), covered.end(), [](UpcomingWindow const* a, UpcomingWindow const* b) { return After(b->StartMs, a->StartMs); });
            std::vector<Choice> deal;
            std::vector<Use> dealt = fixedUses;
            uint32 steps = 0;
            auto const next = [&](auto const& self, std::size_t at) -> bool
            {
                if (at == covered.size())
                    return true;
                UpcomingWindow const& window = *covered[at];
                std::vector<Choice> choices;
                for (Agent const& agent : agents)
                    if (agent.Party == window.Party && agent.Alive)
                        for (Cooldown const& cooldown : agent.Cooldowns)
                            if (cooldown.Raid)
                                if (std::optional<uint32> const castMs = castOf(agent, cooldown, window, dealt))
                                    choices.push_back({ &window, &agent, &cooldown, *castMs });
                std::stable_sort(choices.begin(), choices.end(), [&](Choice const& a, Choice const& b)
                {
                    auto const kept = [&](Choice const& choice)
                    {
                        return !window.Planned.IsEmpty() && choice.Holder->Bot == window.Planned && choice.Spell->Spell == window.PlannedSpell;
                    };
                    if (kept(a) != kept(b))
                        return kept(a);
                    return a.Spell->RecoveryMs < b.Spell->RecoveryMs;
                });
                for (Choice const& choice : choices)
                {
                    if (++steps > MaxDealSteps)
                        return false;
                    // Its effect must not reach the next covered window of the party: that one is this row's then.
                    if (at + 1 < covered.size() && covered[at + 1]->Party == window.Party
                        && After(choice.FireMs + choice.Spell->EffectMs, covered[at + 1]->StartMs))
                        continue;
                    deal.push_back(choice);
                    dealt.push_back({ choice.Holder->Bot, choice.Spell->Spell, choice.FireMs, latestOf(window) });
                    if (self(self, at + 1))
                        return true;
                    deal.pop_back();
                    dealt.pop_back();
                }
                return false;
            };
            if (!next(next, 0))
                return false;
            uses = fixedUses;
            held = fixedHeld;
            taken = fixedTaken;
            rowsOf = fixedRows;
            out.clear();
            for (Choice const& choice : deal)
                give(*choice.For, *choice.Holder, *choice.Spell, choice.FireMs);
            return true;
        };
        // What a window takes past the members' projected health.
        auto const shortOf = [&](UpcomingWindow const& window) { return std::max(0.0f, -leaves(window)); };
        // One window without a raid cooldown rather than two, unless it is worse than the two together.
        auto const trade = [&]
        {
            for (std::size_t first = 0; first < order.size(); ++first)
                for (std::size_t second = first + 1; second < order.size(); ++second)
                {
                    UpcomingWindow const& a = *order[first];
                    UpcomingWindow const& b = *order[second];
                    if (a.Party != b.Party || hasRow(a) || hasRow(b) || overlapsHeld(a) || overlapsHeld(b))
                        continue;
                    for (std::size_t least = order.size(); least-- > 0;)
                        if (order[least]->Party == a.Party && hasRow(*order[least]) && shortOf(*order[least]) <= shortOf(a) + shortOf(b) && reassign({ &a, &b }, order[least]))
                            return true;
                }
            return false;
        };
        uint8 mostNeed = 1;
        for (UpcomingWindow const* const window : order)
            mostNeed = std::max(mostNeed, window->Need);
        // Every window's first cooldown, then the further ones of the heavy windows (`Need`).
        for (uint8 take = 0; take < mostNeed; ++take)
        {
            for (UpcomingWindow const* const window : order)
            {
                std::vector<ObjectGuid> chosen;     // the members already planned into this window
                for (PlanRow const& row : out)
                    if (row.WindowKey == window->Key)
                        chosen.push_back(row.Bot);
                if (take ? chosen.size() != take || take >= window->Need
                    : std::find(taken.begin(), taken.end(), window->Key) != taken.end())
                    continue;
                // A window that overlaps a planned row's window or its cooldown's effect is that row's: one raid cooldown at a
                // time, except the further rows of a heavy window, which stack on its first.
                if (!take && overlapsHeld(*window))
                    continue;
                uint32 fireMs = fireOf(window->StartMs);
                Agent const* bestAgent = nullptr;
                Cooldown const* bestCooldown = nullptr;
                bool bestPlanned = false;
                for (Agent const& agent : agents)
                {
                    if (agent.Party != window->Party || !agent.Alive
                        || std::find(chosen.begin(), chosen.end(), agent.Bot) != chosen.end())
                        continue;
                    bool const planned = !window->Planned.IsEmpty() && agent.Bot == window->Planned;
                    for (Cooldown const& cooldown : agent.Cooldowns)
                    {
                        if (!cooldown.Raid)
                            continue;
                        std::optional<uint32> const cast = castOf(agent, cooldown, *window, uses);
                        if (!cast)
                            continue;
                        uint32 const castMs = *cast;
                        if (!bestAgent)
                        {
                            fireMs = castMs;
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
                        else if (wholeFight && cooldown.RecoveryMs != bestCooldown->RecoveryMs)
                            better = cooldown.RecoveryMs < bestCooldown->RecoveryMs;
                        else if (rows != bestRows)
                            better = rows < bestRows;
                        else if (agent.Healer != bestAgent->Healer)
                            better = agent.Healer;
                        else if (cooldown.RecoveryMs != bestCooldown->RecoveryMs)
                            better = cooldown.RecoveryMs > bestCooldown->RecoveryMs;
                        else if (cooldown.EffectMs != bestCooldown->EffectMs)
                            better = cooldown.EffectMs > bestCooldown->EffectMs;
                        else if (agent.Name != bestAgent->Name)
                            better = agent.Name < bestAgent->Name;
                        else
                            better = cooldown.Spell < bestCooldown->Spell;
                        if (better)
                        {
                            fireMs = castMs;
                            bestAgent = &agent;
                            bestCooldown = &cooldown;
                            bestPlanned = planned;
                        }
                    }
                }
                if (bestAgent)
                    give(*window, *bestAgent, *bestCooldown, fireMs);
                else if (!take && wholeFight)
                    reassign({ window });
            }
            while (!take && wholeFight && trade())
                ;
        }
        std::stable_sort(out.begin(), out.end(), [](PlanRow const& a, PlanRow const& b) { return After(b.StartMs, a.StartMs); });
        return out;
    }
}
