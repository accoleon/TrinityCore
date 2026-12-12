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

#include "BotKickPlanner.h"
#include <algorithm>
#include <cstdlib>

namespace BotKickPlan
{
    char const* KindName(OrderKind kind)
    {
        switch (kind)
        {
            case OrderKind::Kick: return "kick";
        }
        return "unknown";
    }

    char const* StateName(OrderState state)
    {
        switch (state)
        {
            case OrderState::Issued:    return "issued";
            case OrderState::Accepted:  return "accepted";
            case OrderState::Refused:   return "refused";
            case OrderState::Fired:     return "fired";
            case OrderState::Landed:    return "landed";
            case OrderState::Missed:    return "missed";
            case OrderState::Expired:   return "expired";
            case OrderState::Cancelled: return "cancelled";
        }
        return "unknown";
    }

    char const* ReasonName(OrderReason reason)
    {
        switch (reason)
        {
            case OrderReason::None:             return "";
            case OrderReason::Cooldown:         return "cooldown";
            case OrderReason::Range:            return "range";
            case OrderReason::Stunned:          return "stunned";
            case OrderReason::Silenced:         return "silenced";
            case OrderReason::Pacified:         return "pacified";
            case OrderReason::Dead:             return "dead";
            case OrderReason::Resource:         return "resource";
            case OrderReason::Busy:             return "busy";
            case OrderReason::Unknown:          return "unknown";
            case OrderReason::CastEnded:        return "cast_ended";
            case OrderReason::CasterDead:       return "caster_dead";
            case OrderReason::OtherInterrupt:   return "other_interrupt";
            case OrderReason::NotCast:          return "not_cast";
            case OrderReason::Deadline:         return "deadline";
            case OrderReason::NotCasting:       return "not_casting";
            case OrderReason::NotInterruptible: return "not_interruptible";
            case OrderReason::NoOutcome:        return "no_outcome";
            case OrderReason::Own:              return "own";
        }
        return "unknown";
    }

    // ---- Snapshot ---------------------------------------------------------------------------------------------------

    Kicker const* Snapshot::FindKicker(ObjectGuid bot) const
    {
        for (Kicker const& kicker : Kickers)
            if (kicker.Bot == bot)
                return &kicker;
        return nullptr;
    }

    Reach const* Snapshot::FindReach(ObjectGuid bot, ObjectGuid caster) const
    {
        for (Reach const& reach : Reaches)
            if (reach.Bot == bot && reach.Caster == caster)
                return &reach;
        return nullptr;
    }

    bool Snapshot::CasterAlive(ObjectGuid caster) const
    {
        return std::find(AliveCasters.begin(), AliveCasters.end(), caster) != AliveCasters.end();
    }

    bool Snapshot::CastOpen(ObjectGuid castId) const
    {
        return !castId.IsEmpty() && std::find(OpenCasts.begin(), OpenCasts.end(), castId) != OpenCasts.end();
    }

    // ---- Board ------------------------------------------------------------------------------------------------------

    Order* Board::Find(uint64 id)
    {
        for (Order& order : _orders)
            if (order.Id == id)
                return &order;
        return nullptr;
    }

    Order const* Board::Find(uint64 id) const
    {
        for (Order const& order : _orders)
            if (order.Id == id)
                return &order;
        return nullptr;
    }

    Order* Board::LatestForCast(ObjectGuid castId)
    {
        Order* latest = nullptr;
        if (castId.IsEmpty())
            return nullptr;
        for (Order& order : _orders)
            if (order.CastId == castId && (!latest || order.Id > latest->Id))
                latest = &order;
        return latest;
    }

    Order* Board::OpenForCast(ObjectGuid castId)
    {
        if (castId.IsEmpty())
            return nullptr;
        for (Order& order : _orders)
            if (order.CastId == castId && IsOpen(order.State))
                return &order;
        return nullptr;
    }

    Order* Board::Predicted(ObjectGuid caster, uint32 spell)
    {
        Order* best = nullptr;
        for (Order& order : _orders)
            if (order.CastId.IsEmpty() && order.Target == caster && order.Spell == spell && IsUnfired(order.State)
                && (!best || Diff(order.EndMs, best->EndMs) < 0))
                best = &order;
        return best;
    }

    void Board::Bind(Order& order, ObjectGuid castId, uint32 endMs, Config const& config)
    {
        order.CastId = castId;
        order.EndMs = endMs;
        order.DeadlineMs = endMs - config.MinRemainingMs;
        order.ExpireMs = endMs + 500;
    }

    void Board::SetState(Order& order, OrderState state, OrderReason reason, uint32 nowMs)
    {
        order.State = state;
        order.Reason = reason;
        order.StateMs = nowMs;
        _changes.push_back(order);
    }

    bool Board::Ack(uint64 id, OrderReason refusal, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order)
            return false;
        if (refusal == OrderReason::None)
        {
            if (order->State != OrderState::Issued)
                return false;
            SetState(*order, OrderState::Accepted, OrderReason::None, nowMs);
            return true;
        }
        if (!IsUnfired(order->State))
            return false;
        SetState(*order, OrderState::Refused, refusal, nowMs);
        return true;
    }

    Order* Board::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
        uint32 spell, uint32 kickSpell, uint32 nowMs)
    {
        // The bot's own order on this cast: open, or already closed by the interrupt effect that ran inside the cast call.
        Order* order = nullptr;
        for (Order& candidate : _orders)
            if (candidate.Bot == bot && !castId.IsEmpty() && candidate.CastId == castId
                && candidate.State != OrderState::Refused && candidate.State != OrderState::Cancelled
                && candidate.State != OrderState::Expired
                && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (!order)
            for (Order& candidate : _orders)
                if (candidate.Bot == bot && candidate.CastId.IsEmpty() && candidate.Target == caster && candidate.Spell == spell
                    && IsUnfired(candidate.State))
                {
                    candidate.CastId = castId;
                    order = &candidate;
                    break;
                }
        // The interrupt effect ran inside this cast call and closed the kick's record already (its cast was over: the
        // record carries no cast instance).
        if (!order)
            for (Order& candidate : _orders)
                if (candidate.Bot == bot && candidate.Target == caster && (candidate.State == OrderState::Landed
                    || candidate.State == OrderState::Missed) && Diff(nowMs, candidate.StateMs) < 50 && (!order || candidate.Id > order->Id))
                    order = &candidate;
        if (order)
        {
            if (IsUnfired(order->State))
            {
                if (kickSpell)
                    order->KickSpell = kickSpell;
                SetState(*order, OrderState::Fired, OrderReason::None, nowMs);
            }
            return order;
        }

        Order own;
        own.Id = _nextId++;
        own.Bot = bot;
        own.BotName = botName;
        own.Target = caster;
        own.TargetEntry = casterEntry;
        own.CastId = castId;
        own.Spell = spell;
        own.KickSpell = kickSpell;
        own.IssuedMs = nowMs;
        own.DueMs = nowMs;
        own.EndMs = nowMs;
        own.DeadlineMs = nowMs;
        own.ExpireMs = nowMs + 500;
        own.Priority = 5;
        _orders.push_back(own);
        SetState(_orders.back(), OrderState::Fired, OrderReason::Own, nowMs);
        return &_orders.back();
    }

    void Board::Outcome(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
        uint32 spell, uint32 kickSpell, OrderReason reason, uint32 nowMs)
    {
        bool const landed = reason == OrderReason::None;
        uint64 mine = 0;
        if (!bot.IsEmpty() && castId.IsEmpty())
        {
            // No cast to stop: the kick's open order on this caster missed; a trailing interrupt effect of a kick that
            // resolved within the last second (Skull Bash's charge lands, its 32747 effect follows ~250 ms later)
            // changes nothing; any other kick is recorded fired (own) and missed.
            Order* latest = nullptr;
            for (Order& candidate : _orders)
                if (candidate.Bot == bot && candidate.Target == caster && (!latest || candidate.Id > latest->Id))
                    latest = &candidate;
            if (latest && (latest->State == OrderState::Landed || latest->State == OrderState::Missed)
                && Diff(nowMs, latest->StateMs) < 1000)
                return;
            Order* const order = latest && IsOpen(latest->State) ? latest
                : Fire(bot, botName, caster, casterEntry, castId, spell, kickSpell, nowMs);
            if (IsUnfired(order->State))
                SetState(*order, OrderState::Fired, OrderReason::None, nowMs);
            if (order->State == OrderState::Fired)
                SetState(*order, OrderState::Missed, reason, nowMs);
            return;
        }
        if (!bot.IsEmpty())
        {
            Order* const order = Fire(bot, botName, caster, casterEntry, castId, spell, kickSpell, nowMs);
            if (order && order->State == OrderState::Fired)
                SetState(*order, landed ? OrderState::Landed : OrderState::Missed, reason, nowMs);
            if (order)
                mine = order->Id;
        }
        if (!landed || castId.IsEmpty())
            return;
        for (Order& other : _orders)
            if (other.Id != mine && other.CastId == castId && IsUnfired(other.State))
                SetState(other, OrderState::Cancelled, OrderReason::OtherInterrupt, nowMs);
    }

    void Board::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;

        // A predicted order whose cast opened is bound to that cast instance.
        for (Need const& need : snapshot.Needs)
        {
            if (need.CastId.IsEmpty() || OpenForCast(need.CastId))
                continue;
            if (Order* const predicted = Predicted(need.Caster, need.Spell))
                Bind(*predicted, need.CastId, need.EndMs, config);
        }

        for (Order& order : _orders)
        {
            if (IsUnfired(order.State))
            {
                Kicker const* const kicker = snapshot.FindKicker(order.Bot);
                if (!kicker || !kicker->Alive)
                {
                    SetState(order, OrderState::Refused, kicker ? OrderReason::Dead : OrderReason::Unknown, now);
                    continue;
                }
                if (!order.CastId.IsEmpty())
                {
                    if (!snapshot.CastOpen(order.CastId))
                    {
                        SetState(order, OrderState::Cancelled,
                            snapshot.CasterAlive(order.Target) ? OrderReason::CastEnded : OrderReason::CasterDead, now);
                        continue;
                    }
                    if (After(now, order.DeadlineMs))
                    {
                        SetState(order, OrderState::Expired, OrderReason::Deadline, now);
                        continue;
                    }
                }
                else if (!snapshot.CasterAlive(order.Target))
                {
                    SetState(order, OrderState::Cancelled, OrderReason::CasterDead, now);
                    continue;
                }
                else if (After(now, order.DueMs + config.PredictSlackMs))
                {
                    SetState(order, OrderState::Cancelled, OrderReason::NotCast, now);
                    continue;
                }
                if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) >= int64(config.AckTimeoutMs))
                    SetState(order, OrderState::Refused, OrderReason::Unknown, now);
            }
            else if (order.State == OrderState::Fired)
            {
                if (!snapshot.CastOpen(order.CastId))
                    SetState(order, OrderState::Missed, OrderReason::CastEnded, now);
                else if (Diff(now, order.StateMs) >= int64(config.MissGraceMs))
                    SetState(order, OrderState::Missed, OrderReason::NoOutcome, now);
            }
        }

        _orders.erase(std::remove_if(_orders.begin(), _orders.end(), [&](Order const& order)
        {
            return !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        }), _orders.end());
        if (_ordinal.size() > 512)
            _ordinal.clear();
    }

    void Board::Commit(std::vector<Order> orders, uint32 nowMs)
    {
        for (Order& order : orders)
        {
            order.Id = _nextId++;
            order.IssuedMs = nowMs;
            if (order.Replaces)
            {
                if (Order const* const replaced = Find(order.Replaces))
                    order.Ordinal = replaced->Ordinal;
            }
            else
            {
                uint8& ordinal = _ordinal[order.Target];
                ordinal = uint8(std::min(255, ordinal + 1));
                order.Ordinal = ordinal;
            }
            _orders.push_back(order);
            SetState(_orders.back(), OrderState::Issued, OrderReason::None, nowMs);
        }
    }

    std::vector<Change> Board::TakeChanges()
    {
        std::vector<Change> changes;
        changes.swap(_changes);
        return changes;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    namespace
    {
        /// Whether \a order is a record of \a need: the same cast instance, or the same predicted cast of the caster
        /// (an unbound order of the caster's spell ending within 3 s of the need's end).
        bool SameNeed(Order const& order, Need const& need)
        {
            if (!order.CastId.IsEmpty() && order.CastId == need.CastId)
                return true;
            if (order.Target != need.Caster || order.Spell != need.Spell)
                return false;
            if (order.CastId.IsEmpty())
                return std::abs(Diff(order.EndMs, need.EndMs)) < 3000;
            // A bound record of another instance of the same spell is another cast.
            return false;
        }
    }

    std::vector<Order> PlanKicks(Snapshot const& snapshot, Board const& board, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Order> planned;

        // The ends of the casts each kicker is committed to and has not kicked yet.
        std::vector<std::pair<ObjectGuid, uint32>> committed;
        for (Order const& order : board.Orders())
            if (IsUnfired(order.State))
                committed.emplace_back(order.Bot, order.EndMs);

        std::vector<Need const*> needs;
        for (Need const& need : snapshot.Needs)
            needs.push_back(&need);
        std::stable_sort(needs.begin(), needs.end(), [](Need const* a, Need const* b)
        {
            return a->Danger != b->Danger ? a->Danger < b->Danger : Diff(a->EndMs, b->EndMs) < 0;
        });

        std::vector<Kicker const*> kickers;
        for (Kicker const& kicker : snapshot.Kickers)
            kickers.push_back(&kicker);
        std::stable_sort(kickers.begin(), kickers.end(), [](Kicker const* a, Kicker const* b)
        {
            return a->Rank != b->Rank ? a->Rank < b->Rank : a->Bot < b->Bot;
        });

        for (Need const* needPtr : needs)
        {
            Need const& need = *needPtr;
            if (Diff(need.EndMs, now) < int64(config.MinRemainingMs))
                continue;

            bool covered = false;
            std::vector<ObjectGuid> tried;
            Order const* lastFailed = nullptr;
            for (Order const& order : board.Orders())
            {
                if (!SameNeed(order, need))
                    continue;
                if (IsOpen(order.State) || order.State == OrderState::Landed)
                    covered = true;
                else if (IsFailed(order.State))
                {
                    tried.push_back(order.Bot);
                    if (!lastFailed || order.Id > lastFailed->Id)
                        lastFailed = &order;
                }
            }
            for (Order const& order : planned)
                if (SameNeed(order, need))
                    covered = true;
            if (covered)
                continue;

            uint32 const latest = need.EndMs - config.MinRemainingMs;
            Kicker const* inRange = nullptr;
            Kicker const* stepIn = nullptr;
            for (Kicker const* kicker : kickers)
            {
                if (kicker->Group != need.Group || !kicker->Alive || !kicker->KickSpell)
                    continue;
                if (std::find(tried.begin(), tried.end(), kicker->Bot) != tried.end())
                    continue;
                if (After(now + kicker->CooldownLeftMs, latest))
                    continue;   // its interrupt is not back before the cast's last window

                bool conflict = false;
                for (auto const& [bot, end] : committed)
                {
                    if (bot != kicker->Bot)
                        continue;
                    if (Diff(end, need.EndMs) <= 0)
                        conflict = After(end + kicker->CooldownMs, latest);   // the earlier kick is not back in time
                    else
                        conflict = After(need.EndMs + kicker->CooldownMs, end - config.MinRemainingMs);   // this kick would starve the later one
                    if (conflict)
                        break;
                }
                if (conflict)
                    continue;

                Reach const* const reach = snapshot.FindReach(kicker->Bot, need.Caster);
                if (!reach)
                    continue;
                if (reach->InRange)
                {
                    inRange = kicker;
                    break;
                }
                if (reach->StepIn && !stepIn && Diff(need.EndMs, now) - int64(reach->TravelMs) >= int64(config.StepInMinLeftMs))
                    stepIn = kicker;
            }
            Kicker const* const chosen = inRange ? inRange : stepIn;
            if (!chosen)
                continue;

            Order order;
            order.Kind = OrderKind::Kick;
            order.Bot = chosen->Bot;
            order.BotName = chosen->Name;
            order.Target = need.Caster;
            order.TargetEntry = need.CasterEntry;
            order.CastId = need.CastId;
            order.Spell = need.Spell;
            order.KickSpell = chosen->KickSpell;
            order.DueMs = need.StartMs;
            order.EndMs = need.EndMs;
            order.DeadlineMs = latest;
            order.ExpireMs = need.EndMs + 500;
            order.Priority = need.Danger;
            order.StepIn = !inRange;
            order.State = OrderState::Issued;
            order.StateMs = now;
            order.Attempt = lastFailed ? uint8(std::min(255, lastFailed->Attempt + 1)) : 0;
            order.Replaces = lastFailed ? lastFailed->Id : 0;
            planned.push_back(order);
            committed.emplace_back(chosen->Bot, need.EndMs);
        }
        return planned;
    }
}
