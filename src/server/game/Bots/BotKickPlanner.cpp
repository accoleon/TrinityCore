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
#include <cmath>
#include <algorithm>
#include <cstdlib>

namespace BotKickPlan
{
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

    bool Snapshot::CasterStunned(ObjectGuid caster) const
    {
        return std::find(StunnedCasters.begin(), StunnedCasters.end(), caster) != StunnedCasters.end();
    }

    // ---- Lane -------------------------------------------------------------------------------------------------------

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && order->Kind == OrderKind::Kick ? order : nullptr;
    }

    Order const* Lane::Find(uint64 id) const
    {
        Order const* const order = std::as_const(_board).Find(id);
        return order && order->Kind == OrderKind::Kick ? order : nullptr;
    }

    Order* Lane::LatestForCast(ObjectGuid castId)
    {
        Order* latest = nullptr;
        if (castId.IsEmpty())
            return nullptr;
        for (Order& order : _board.Of(OrderKind::Kick))
            if (order.Kick.CastId == castId && (!latest || order.Id > latest->Id))
                latest = &order;
        return latest;
    }

    uint32 Lane::DueSince(ObjectGuid caster, uint32 spell, uint32 dueMs) const
    {
        auto const itr = _state.DueSince.find({ caster, spell });
        return itr == _state.DueSince.end() ? dueMs : itr->second;
    }

    Order* Lane::OpenForCast(ObjectGuid castId)
    {
        if (castId.IsEmpty())
            return nullptr;
        for (Order& order : _board.Of(OrderKind::Kick))
            if (order.Kick.CastId == castId && IsOpen(order.State))
                return &order;
        return nullptr;
    }

    Order* Lane::Predicted(ObjectGuid caster, uint32 spell)
    {
        Order* best = nullptr;
        for (Order& order : _board.Of(OrderKind::Kick))
            if (order.Kick.CastId.IsEmpty() && order.Target == caster && order.Spell == spell && IsUnfired(order.State)
                && (!best || Diff(order.Kick.EndMs, best->Kick.EndMs) < 0))
                best = &order;
        return best;
    }

    void Lane::Bind(Order& order, ObjectGuid castId, uint32 endMs, Config const& config)
    {
        order.Kick.CastId = castId;
        order.Kick.EndMs = endMs;
        order.Kick.DeadlineMs = endMs - config.MinRemainingMs;
        order.Kick.ExpireMs = endMs + 500;
    }

    Order* Lane::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
        uint32 spell, uint32 kickSpell, uint32 nowMs)
    {
        // The bot's own order on this cast: open, or already closed by the interrupt effect that ran inside the cast call.
        Order* order = nullptr;
        for (Order& candidate : _board.Of(OrderKind::Kick))
            if (candidate.Bot == bot && !castId.IsEmpty() && candidate.Kick.CastId == castId
                && candidate.State != OrderState::Refused && candidate.State != OrderState::Cancelled
                && candidate.State != OrderState::Expired
                && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (!order)
            for (Order& candidate : _board.Of(OrderKind::Kick))
                if (candidate.Bot == bot && candidate.Kick.CastId.IsEmpty() && candidate.Target == caster && candidate.Spell == spell
                    && IsUnfired(candidate.State))
                {
                    candidate.Kick.CastId = castId;
                    order = &candidate;
                    break;
                }
        // The interrupt effect ran inside this cast call and closed the kick's record already (its cast was over: the
        // record carries no cast instance).
        if (!order)
            for (Order& candidate : _board.Of(OrderKind::Kick))
                if (candidate.Bot == bot && candidate.Target == caster && (candidate.State == OrderState::Landed
                    || candidate.State == OrderState::Missed) && Diff(nowMs, candidate.StateMs) < 50 && (!order || candidate.Id > order->Id))
                    order = &candidate;
        if (order)
        {
            if (IsUnfired(order->State))
            {
                if (kickSpell)
                    order->Kick.KickSpell = kickSpell;
                _board.SetState(*order, OrderState::Fired, OrderReason::None, nowMs);
            }
            return order;
        }

        Order own;
        own.Kind = OrderKind::Kick;
        own.Bot = bot;
        own.BotName = botName;
        own.Target = caster;
        own.TargetEntry = casterEntry;
        own.Kick.CastId = castId;
        own.Spell = spell;
        own.Kick.KickSpell = kickSpell;
        own.IssuedMs = nowMs;
        own.Kick.DueMs = nowMs;
        own.Kick.EndMs = nowMs;
        own.Kick.DeadlineMs = nowMs;
        own.Kick.ExpireMs = nowMs + 500;
        own.Kick.Priority = 5;
        Order& added = _board.Add(std::move(own));
        _board.SetState(added, OrderState::Fired, OrderReason::Own, nowMs);
        return &added;
    }

    void Lane::Outcome(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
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
            for (Order& candidate : _board.Of(OrderKind::Kick))
                if (candidate.Bot == bot && candidate.Target == caster && (!latest || candidate.Id > latest->Id))
                    latest = &candidate;
            if (latest && (latest->State == OrderState::Landed || latest->State == OrderState::Missed)
                && Diff(nowMs, latest->StateMs) < 1000)
                return;
            Order* const order = latest && IsOpen(latest->State) ? latest
                : Fire(bot, botName, caster, casterEntry, castId, spell, kickSpell, nowMs);
            if (IsUnfired(order->State))
                _board.SetState(*order, OrderState::Fired, OrderReason::None, nowMs);
            if (order->State == OrderState::Fired)
                _board.SetState(*order, OrderState::Missed, reason, nowMs);
            return;
        }
        if (!bot.IsEmpty())
        {
            Order* const order = Fire(bot, botName, caster, casterEntry, castId, spell, kickSpell, nowMs);
            if (order && order->State == OrderState::Fired)
                _board.SetState(*order, landed ? OrderState::Landed : OrderState::Missed, reason, nowMs);
            if (order)
                mine = order->Id;
        }
        if (!landed || castId.IsEmpty())
            return;
        for (Order& other : _board.Of(OrderKind::Kick))
            if (other.Id != mine && other.Kick.CastId == castId && IsUnfired(other.State))
                _board.SetState(other, OrderState::Cancelled, OrderReason::OtherInterrupt, nowMs);
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;

        // Since when each predicted cast is due: forgotten once it begins, is put off or is no longer expected.
        {
            constexpr int64 PUT_OFF_MS = 500;
            std::map<std::pair<ObjectGuid, uint32>, uint32> due;
            for (Need const& need : snapshot.Needs)
            {
                // The caster's other cast puts it off no longer than that cast runs: it is still the cast that was due.
                bool const casts = std::any_of(snapshot.Needs.begin(), snapshot.Needs.end(), [&](Need const& other)
                    { return !other.CastId.IsEmpty() && other.Caster == need.Caster && other.Spell != need.Spell; });
                if (!need.CastId.IsEmpty() || (!casts && Diff(need.StartMs, now) > PUT_OFF_MS))
                    continue;
                auto const known = _state.DueSince.find({ need.Caster, need.Spell });
                if (known != _state.DueSince.end())
                    due.insert(*known);
                else if (Diff(need.StartMs, now) <= 0)
                    due.try_emplace({ need.Caster, need.Spell }, now);
            }
            _state.DueSince = std::move(due);
        }

        // A predicted order whose cast opened is bound to that cast instance.
        for (Need const& need : snapshot.Needs)
        {
            if (need.CastId.IsEmpty() || OpenForCast(need.CastId))
                continue;
            if (Order* const predicted = Predicted(need.Caster, need.Spell))
                Bind(*predicted, need.CastId, need.EndMs, config);
        }

        // A predicted order whose cast the timeline still expects follows its due time: a cast the caster's other casts
        // or a lockout hold back starts later than the order was issued for, and it is the same cast.
        for (Need const& need : snapshot.Needs)
        {
            if (!need.CastId.IsEmpty())
                continue;
            Order* const predicted = Predicted(need.Caster, need.Spell);
            if (!predicted || predicted->Party != need.Group || Diff(now, predicted->IssuedMs) > int64(config.PredictHoldMs))
                continue;
            predicted->Kick.DueMs = need.StartMs;
            predicted->Kick.EndMs = need.EndMs;
            predicted->Kick.DeadlineMs = need.EndMs - config.MinRemainingMs;
            predicted->Kick.ExpireMs = need.EndMs + 500;
        }

        for (Order& order : _board.Of(OrderKind::Kick))
        {
            if (IsUnfired(order.State))
            {
                Kicker const* const kicker = snapshot.FindKicker(order.Bot);
                if (!kicker || !kicker->Alive)
                {
                    _board.SetState(order, OrderState::Refused, kicker ? OrderReason::Dead : OrderReason::Unknown, now);
                    continue;
                }
                if (!order.Kick.CastId.IsEmpty())
                {
                    if (!snapshot.CastOpen(order.Kick.CastId))
                    {
                        _board.SetState(order, OrderState::Cancelled,
                            snapshot.CasterAlive(order.Target) ? OrderReason::CastEnded : OrderReason::CasterDead, now);
                        continue;
                    }
                    if (After(now, order.Kick.DeadlineMs))
                    {
                        _board.SetState(order, OrderState::Expired, OrderReason::Deadline, now);
                        continue;
                    }
                }
                else if (!snapshot.CasterAlive(order.Target))
                {
                    _board.SetState(order, OrderState::Cancelled, OrderReason::CasterDead, now);
                    continue;
                }
                else if (After(now, order.Kick.DueMs + config.PredictSlackMs))
                {
                    _board.SetState(order, OrderState::Cancelled, OrderReason::NotCast, now);
                    continue;
                }
                // A tactic stun on the caster stops the cast (or lands before the kick's last window): the kick is not needed.
                if (BotOrder::StunCoversKick(_board, order.Target, order.Kick.DeadlineMs, snapshot.CasterStunned(order.Target)))
                {
                    _board.SetState(order, OrderState::Cancelled, OrderReason::OtherOrder, now);
                    continue;
                }
                if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) >= int64(config.AckTimeoutMs))
                    _board.SetState(order, OrderState::Refused, OrderReason::Unknown, now);
            }
            else if (order.State == OrderState::Fired)
            {
                if (!snapshot.CastOpen(order.Kick.CastId))
                    _board.SetState(order, OrderState::Missed, OrderReason::CastEnded, now);
                else if (Diff(now, order.StateMs) >= int64(config.MissGraceMs))
                    _board.SetState(order, OrderState::Missed, OrderReason::NoOutcome, now);
            }
        }

        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::Kick && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
        if (_state.Ordinal.size() > 512)
            _state.Ordinal.clear();
    }

    void Lane::Commit(std::vector<Order> orders, uint32 nowMs)
    {
        for (Order& order : orders)
        {
            if (order.Replaces)
            {
                if (Order* const replaced = Find(order.Replaces))
                {
                    order.Kick.Ordinal = replaced->Kick.Ordinal;
                    if (IsUnfired(replaced->State))
                        _board.SetState(*replaced, OrderState::Cancelled, OrderReason::OtherOrder, nowMs);
                }
            }
            else
            {
                uint8& ordinal = _state.Ordinal[order.Target];
                ordinal = uint8(std::min(255, ordinal + 1));
                order.Kick.Ordinal = ordinal;
            }
            if (order.Kick.Preempts)
                if (Order* const given = Find(order.Kick.Preempts); given && IsUnfired(given->State))
                    _board.SetState(*given, OrderState::Cancelled, OrderReason::OtherOrder, nowMs);
            _board.Issue(std::move(order), nowMs);
        }
    }

    void Lane::Clear()
    {
        _board.EraseIf([](Order const& order) { return order.Kind == OrderKind::Kick; });
        _state.Clear();
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    namespace
    {
        /// Whether \a order is a record of \a need: the same cast instance, or the same predicted cast of the caster
        /// (an unbound order of the caster's spell ending within 3 s of the need's end).
        bool SameNeed(Order const& order, Need const& need)
        {
            if (!order.Kick.CastId.IsEmpty() && order.Kick.CastId == need.CastId)
                return true;
            if (order.Target != need.Caster || order.Spell != need.Spell)
                return false;
            if (order.Kick.CastId.IsEmpty())
                return std::abs(Diff(order.Kick.EndMs, need.EndMs)) < 3000;
            // A bound record of another instance of the same spell is another cast.
            return false;
        }
    }

    namespace
    {
        /// The walk a predicted cast's order leaves time for: none when a live kicker of the need's group stands in reach
        /// of the caster, else the shortest step-in walk of one. One whose interrupt is not back before the cast ends counts for nothing.
        uint32 LeadWalkMs(Snapshot const& snapshot, Need const& need)
        {
            uint32 walk = 0;
            bool any = false;
            for (Kicker const& kicker : snapshot.Kickers)
            {
                if (kicker.Group != need.Group || !kicker.Alive || !kicker.KickSpell || Diff(need.EndMs, snapshot.NowMs) <= int64(kicker.CooldownLeftMs))
                    continue;
                Reach const* const reach = snapshot.FindReach(kicker.Bot, need.Caster);
                if (!reach)
                    continue;
                if (reach->InRange)
                    return 0;
                if (StepsIn(*reach, need.Cost) && (!any || reach->TravelMs < walk))
                {
                    walk = reach->TravelMs;
                    any = true;
                }
            }
            return walk;
        }
    }

    /// Whether a needed caster of \a group stands where of its live kickers only one with a longer interrupt reaches it.
    static bool OnlyLongReaches(Snapshot const& snapshot, ObjectGuid group)
    {
        float shortest = 0.0f;
        for (Kicker const& kicker : snapshot.Kickers)
            if (kicker.Group == group && kicker.Alive && !kicker.Healer && (shortest <= 0.0f || kicker.RangeYd < shortest))
                shortest = kicker.RangeYd;
        for (Need const& need : snapshot.Needs)
        {
            if (need.Group != group)
                continue;
            bool longOnly = false;
            for (Reach const& reach : snapshot.Reaches)
            {
                if (reach.Caster != need.Caster || (!reach.InRange && !StepsIn(reach, need.Cost)))
                    continue;
                Kicker const* const kicker = snapshot.FindKicker(reach.Bot);
                if (!kicker || !kicker->Alive || kicker->Healer || kicker->Group != group)
                    continue;
                longOnly = kicker->RangeYd > shortest + 1.0f;
                if (!longOnly)
                    break;
            }
            if (longOnly)
                return true;
        }
        return false;
    }

    /// Of two kickers that both stand in range of a cast, whether \a a is asked before \a b (the order is rank order otherwise):
    /// a non-healer first; with \a keepLong the shorter interrupt reach; then the one that spent less interrupt time (kicks fired or
    /// landed in the lane's records times their cooldown), so an interrupt that comes back sooner is used more often.
    static bool InRangeBefore(Kicker const& a, Kicker const& b, std::map<ObjectGuid, uint32> const& recent, bool keepLong)
    {
        if (a.Healer != b.Healer)
            return !a.Healer;
        if (keepLong && std::fabs(a.RangeYd - b.RangeYd) > 1.0f)
            return a.RangeYd < b.RangeYd;
        auto const spent = [&recent](Kicker const& kicker)
        {
            auto const itr = recent.find(kicker.Bot);
            return itr == recent.end() ? uint64(0) : uint64(itr->second) * kicker.CooldownMs;
        };
        if (spent(a) != spent(b))
            return spent(a) < spent(b);
        return std::fabs(a.RangeYd - b.RangeYd) > 1.0f && a.RangeYd < b.RangeYd;
    }

    float CastCost(CastCostTerms const& terms)
    {
        constexpr double UNKNOWN_DAMAGE = 0.3;
        constexpr double UNKNOWN_HEAL = 0.5;
        constexpr double CONTROL = 0.5;
        constexpr double MOST = 10.0;
        double cost = terms.DamageHealths + double(terms.Deaths);
        if (terms.UnknownDamage && terms.DamageHealths <= 0.0)
            cost += UNKNOWN_DAMAGE;
        if (terms.Healed > 0.0)
            cost += terms.PartyDps > 0.0 && terms.LossPerSec > 0.0 ? terms.Healed / terms.PartyDps * std::max(terms.LossPerSec, LEAST_LOSS_PER_SEC)
                : UNKNOWN_HEAL;
        if (terms.Controls)
            cost += CONTROL;
        return float(std::min(cost, MOST));
    }

    /// Costs compared in steps of a tenth of a member's health: smaller differences are left to the danger rank and the end.
    static int64 CostStep(float cost) { return int64(std::lround(cost * 10.0f)); }

    double ChainHealths(double first, std::vector<double> const& hits, uint32 targets, float amplitude)
    {
        if (hits.empty() || !targets)
            return 0.0;
        double mean = 0.0;
        for (double const hit : hits)
            mean += std::min(1.0, hit) / double(hits.size());
        double healths = std::min(1.0, first);
        double kept = 1.0;
        for (std::size_t jump = 1; jump < std::min<std::size_t>(targets, hits.size()); ++jump)
        {
            kept *= double(amplitude);
            healths += mean * kept;
        }
        return healths;
    }

    double HealGain(double health, double maxHealth, double amount, double damagePerSec, double landSec, double lastsSec)
    {
        if (health <= damagePerSec * landSec)
            return 0.0;
        return std::clamp(maxHealth - health + damagePerSec * (landSec + lastsSec), 0.0, std::max(0.0, amount));
    }

    bool PurgeWorth(double healLeft, double damagePerGcd)
    {
        constexpr double MARGIN = 1.5;
        return healLeft > damagePerGcd * MARGIN;
    }

    bool StopSpared(float cost, uint32 ready, std::vector<float> const& unheld)
    {
        return ready > std::count_if(unheld.begin(), unheld.end(), [cost](float dearer) { return CostStep(dearer) > CostStep(cost); });
    }

    uint32 KickHoldMs(uint32 castMs, bool channel, bool moving)
    {
        constexpr uint32 HOLD_MS = 1500;
        constexpr uint32 LEFT_MS = 1300;
        return channel || moving || castMs <= LEFT_MS ? 0 : std::min({ HOLD_MS, castMs / 2, castMs - LEFT_MS });
    }

    uint32 NextRepeatWaitMs(uint32 dueMs, uint32 leftMs)
    {
        constexpr uint32 AFTER_MS = 2000;
        return std::max(dueMs, leftMs + AFTER_MS) - dueMs;
    }

    bool InterruptsShort(uint32 casters, std::vector<uint32> const& cooldownsMs)
    {
        // An interrupted caster starts its next cast after the lockout and is kicked in it after the hold.
        constexpr double CASTER_CYCLE_MS = 6200.0;
        // The part of the interrupts that meets a cast: the others come back between two casts.
        constexpr double USED = 0.8;
        double supply = 0.0;
        for (uint32 const cooldown : cooldownsMs)
            supply += CASTER_CYCLE_MS / double(std::max<uint32>(1000, cooldown));
        return casters >= 2 && double(casters) > supply * USED;
    }

    /// The kick should have come: the cast is nearly over and the order is not a fresh one.
    static bool Stalled(Snapshot const& snapshot, Order const& order, Config const& config)
    {
        return Diff(order.Kick.EndMs, snapshot.NowMs) < int64(config.StallMs) && Diff(snapshot.NowMs, order.IssuedMs) >= int64(config.StallAgeMs);
    }

    bool CanKickNow(Snapshot const& snapshot, Order const& order, Config const& config)
    {
        Kicker const* const kicker = snapshot.FindKicker(order.Bot);
        Reach const* const reach = snapshot.FindReach(order.Bot, order.Target);
        return kicker && kicker->Alive && !order.Kick.Blocked && !kicker->CooldownLeftMs && reach && reach->InRange && !Stalled(snapshot, order, config);
    }

    /// A member that was too far to walk in for the cast in time stands in reach of the caster now with its interrupt ready: it is asked again.
    static bool ReachesAgain(Snapshot const& snapshot, Order const& order, Config const& config)
    {
        Kicker const* const kicker = snapshot.FindKicker(order.Bot);
        Reach const* const reach = snapshot.FindReach(order.Bot, order.Target);
        return order.State == OrderState::Refused && order.Why == OrderReason::Range && order.Kick.StepIn && order.Attempt < config.MaxHandOvers
            && kicker && kicker->Alive && !kicker->CooldownLeftMs && reach && reach->InRange;
    }

    /// The kicker stands where it kicks the caster from, or walks there.
    static bool ReachesCaster(Snapshot const& snapshot, Order const& order)
    {
        Reach const* const reach = snapshot.FindReach(order.Bot, order.Target);
        return reach && (reach->InRange || StepsIn(*reach, order.Kick.Cost));
    }

    bool Near(Reach const* reach, float cost)
    {
        constexpr uint32 NEAR_WALK_MS = 1500;
        return reach && (reach->InRange || (StepsIn(*reach, cost) && reach->TravelMs <= NEAR_WALK_MS));
    }

    bool KicksInTime(Snapshot const& snapshot, Order const& order, Config const& config)
    {
        Kicker const* const kicker = snapshot.FindKicker(order.Bot);
        Reach const* const reach = snapshot.FindReach(order.Bot, order.Target);
        if (!kicker || !kicker->Alive || order.Kick.Blocked || !reach || (!reach->InRange && !StepsIn(*reach, order.Kick.Cost)))
            return false;
        uint32 const wait = std::max(kicker->CooldownLeftMs, reach->InRange ? 0u : reach->TravelMs);
        if (!wait)
            return !Stalled(snapshot, order, config);
        return Diff(order.Kick.EndMs, snapshot.NowMs) >= int64(wait) + int64(config.StallMs);
    }

    uint32 KickerAbleMs(Snapshot const& snapshot, Order const& order, Config const& config)
    {
        Kicker const* const kicker = snapshot.FindKicker(order.Bot);
        Reach const* const reach = snapshot.FindReach(order.Bot, order.Target);
        if (!kicker || !kicker->Alive || order.Kick.Blocked || !reach || (!reach->InRange && !StepsIn(*reach, order.Kick.Cost)))
            return UINT32_MAX;
        return std::max(kicker->CooldownLeftMs ? kicker->CooldownLeftMs + config.ReadyMarginMs : 0u, reach->InRange ? 0u : reach->TravelMs);
    }

    bool Approach::Stuck(float yd, bool moving, uint32 nowMs)
    {
        constexpr float NEARER_YD = 0.5f;
        if (Diff(nowMs, AskedMs) >= int64(AWAY_MS))
            NearestYd = -1.0f;
        AskedMs = nowMs;
        if (NearestYd < 0.0f || yd <= NearestYd - NEARER_YD || moving)
        {
            NearestYd = NearestYd < 0.0f ? yd : std::min(NearestYd, yd);
            NearerMs = nowMs;
        }
        return Diff(nowMs, NearerMs) >= int64(STUCK_MS);
    }

    bool LeftToStop(uint32 endMs, uint32 failedMs, Config const& config)
    {
        // The next pass of the plan, and the member's own next look at its orders.
        constexpr int64 ANSWER_MS = 250;
        return Diff(endMs, failedMs) >= int64(config.MinRemainingMs) + ANSWER_MS;
    }

    bool StopBeforeKick(float cost, uint32 leftMs, uint32 stopMs, uint32 ableMs, Config const& config)
    {
        uint32 const neededMs = stopMs + config.MinRemainingMs;
        return cost >= GRAVE_COST && ableMs && leftMs >= neededMs && ableMs > leftMs - neededMs;
    }

    float StopWorth(std::vector<StopCast> const& covers, bool area)
    {
        constexpr float ALONE_COST = 0.6f;
        constexpr float KEPT_INTERRUPT = 0.25f;
        float open = 0.0f;
        float held = 0.0f;
        for (StopCast const& cast : covers)
            (cast.Held ? held : open) += cast.Cost;
        if (std::all_of(covers.begin(), covers.end(), [](StopCast const& cast) { return cast.Held; }))
            return 0.0f;
        if (area && covers.size() < 2 && open < ALONE_COST)
            return 0.0f;
        return open + held * KEPT_INTERRUPT;
    }

    /// A predicted cast that costs this many times as much as an open one keeps its kicker from it.
    static constexpr float OVERDUE_COST = 2.0f;

    /// The ranks (`Need::Danger`) of a cast that kills a member and of one that heals the enemies.
    static constexpr uint8 DEADLY_DANGER = 1;
    static constexpr uint8 HEAL_DANGER = 2;

    /// Whether a predicted cast due at \a dueMs that costs \a cost gives its kicker to an open one that costs \a openCost: it is
    /// overdue, and it costs less than twice as much.
    /// A grave damage cast (\a danger 4 and more) is waited for longer: its caster's walk, lockout and lesser casts hold it back, and it
    /// comes next.
    static bool OverdueAgainst(uint32 dueMs, uint32 nowMs, uint8 danger, float cost, float openCost)
    {
        constexpr int64 OVERDUE_MS = 500;
        constexpr int64 GRAVE_OVERDUE_MS = 8000;
        return Diff(nowMs, dueMs) > (danger > 3 && cost >= GRAVE_COST ? GRAVE_OVERDUE_MS : OVERDUE_MS) && cost < openCost * OVERDUE_COST;
    }

    /// Whether a grave cast that is expected costs more than a deadly damage cast that runs (\a openDanger 1).
    static bool DearerThanDeadly(uint8 openDanger, float openCost, float expectedCost)
    {
        return openDanger == 1 && expectedCost >= GRAVE_COST && CostStep(expectedCost) > CostStep(openCost);
    }

    /// Whether an open heal or control (\a openDanger 1 to 3) of \a openCost goes before a damage cast that has not begun: that one may never come,
    /// or come when another interrupt is back. One that gives nothing back does not, nor does one before a cast that costs the party several
    /// members. A deadly damage cast (\a openDanger 1) goes by its cost against a grave one, and before every heal that has not begun.
    static bool OpenHealFirst(uint8 openDanger, float openCost, uint8 expectedDanger, float expectedCost, Config const& config)
    {
        constexpr float PARTY_COST = 3.0f;
        if (openDanger == DEADLY_DANGER && expectedDanger == HEAL_DANGER)
            return true;
        return openDanger && openDanger <= config.HealerMaxDanger && expectedDanger > config.HealerMaxDanger && CostStep(openCost) > 0
            && CostStep(expectedCost) < CostStep(PARTY_COST) && !DearerThanDeadly(openDanger, openCost, expectedCost);
    }

    bool BeganInstead(bool openAgainstExpected, bool sameCaster, uint8 openDanger, float openCost, float expectedCost, Config const& config)
    {
        return openAgainstExpected && sameCaster && openDanger && openDanger <= config.HealerMaxDanger
            && !DearerThanDeadly(openDanger, openCost, expectedCost);
    }

    float StepInYd(float cost, float usualYd, float graveYd) { return cost >= GRAVE_COST ? std::max(usualYd, graveYd) : usualYd; }

    bool LongWalkMade(bool wakes, bool endsInGround) { return !wakes && !endsInGround; }

    bool KeptAhead(bool scripted, int danger, float cost, bool open)
    {
        return (scripted || !open) && (danger <= 3 || cost >= GRAVE_COST);
    }

    /// Whether a cast that costs \a cost takes the interrupt of an order not carried out yet on one that costs \a otherCost: it costs at
    /// least twice as much.
    static bool TakesFrom(float cost, float otherCost)
    {
        constexpr int64 TAKEN_COST = 2;
        return CostStep(cost) > CostStep(otherCost) && CostStep(cost) >= CostStep(otherCost) * TAKEN_COST;
    }

    /// Whether a walk of \a reach ends in time for a kick on \a need's cast.
    static bool Arrives(Reach const& reach, Need const& need, uint32 nowMs, Config const& config)
    {
        return StepsIn(reach, need.Cost) && Diff(need.EndMs, nowMs) - int64(reach.TravelMs) >= int64(config.StepInMinLeftMs) + int64(config.StepInStartMs);
    }

    bool Before(Order const& a, Order const& b)
    {
        int64 const costA = CostStep(a.Kick.Cost);
        int64 const costB = CostStep(b.Kick.Cost);
        return costA != costB ? costA > costB : Diff(a.Kick.EndMs, b.Kick.EndMs) < 0;
    }

    /// Of two kickers an interrupt can be kept with for a cast that comes later, whether \a a is asked before \a b: a non-healer first, then one
    /// that reaches the caster now, then one that is near it (`Near`), then one that is not alone near another grave caster (\a Sole), then the one
    /// whose interrupt comes back later - it takes no cast before that anyway -, then the one that spent less interrupt time.
    struct KeepRank { bool Reaches = false; bool Near = false; bool Sole = false; };
    static bool KeptBefore(Kicker const& a, KeepRank const& atA, Kicker const& b, KeepRank const& atB, std::map<ObjectGuid, uint32> const& recent)
    {
        if (a.Healer != b.Healer)
            return !a.Healer;
        if (atA.Reaches != atB.Reaches)
            return atA.Reaches;
        if (atA.Near != atB.Near)
            return atA.Near;
        if (atA.Sole != atB.Sole)
            return !atA.Sole;
        if (a.CooldownLeftMs != b.CooldownLeftMs)
            return a.CooldownLeftMs > b.CooldownLeftMs;
        return InRangeBefore(a, b, recent, false);
    }

    std::vector<Order> PlanKicks(Snapshot const& snapshot, Lane const& lane, Config const& config,
        std::vector<Unassigned>* unassigned, std::vector<Need const*>* unheld, std::vector<Keep>* keeps)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Order> planned;

        // The ends of the casts each kicker is committed to and has not kicked yet.
        struct Commitment { ObjectGuid Bot; ObjectGuid Caster; uint32 EndMs; float Cost; uint8 Danger; bool Open; uint32 DueMs; uint64 Id = 0; };
        std::vector<Commitment> committed;
        std::map<ObjectGuid, uint32> recent;
        for (Order const& order : lane.Orders())
        {
            if (IsUnfired(order.State))
                committed.push_back({ order.Bot, order.Target, order.Kick.EndMs, order.Kick.Cost, order.Kick.Priority, !order.Kick.CastId.IsEmpty(),
                    lane.DueSince(order.Target, order.Spell, order.Kick.DueMs), order.Id });
            if (order.State == OrderState::Fired || order.State == OrderState::Landed)
                ++recent[order.Bot];
        }

        std::vector<Need const*> needs;
        for (Need const& need : snapshot.Needs)
            needs.push_back(&need);
        // A cast that runs and kills a member goes before every heal of the enemies.
        float healCost = -1.0f;
        for (Need const& need : snapshot.Needs)
            if (need.Danger == HEAL_DANGER)
                healCost = std::max(healCost, need.Cost);
        auto const priority = [healCost](Need const* need)
        {
            bool const kills = need->Danger == DEADLY_DANGER && !need->CastId.IsEmpty();
            return CostStep(need->Cost) > CostStep(healCost) || !kills ? CostStep(need->Cost) : CostStep(healCost) + 1;
        };
        std::stable_sort(needs.begin(), needs.end(), [&priority](Need const* a, Need const* b)
        {
            int64 const costA = priority(a);
            int64 const costB = priority(b);
            if (costA != costB)
                return costA > costB;
            return a->Danger != b->Danger ? a->Danger < b->Danger : Diff(a->EndMs, b->EndMs) < 0;
        });

        std::map<ObjectGuid, bool> keepLong;
        for (Kicker const& kicker : snapshot.Kickers)
            if (!keepLong.count(kicker.Group))
                keepLong[kicker.Group] = OnlyLongReaches(snapshot, kicker.Group);

        // Whether a kick on \a need by \a kicker and the kick it is committed to on \a other cannot both be made.
        auto const conflicts = [&config](Kicker const& kicker, Need const& need, Commitment const& other)
        {
            if (Diff(other.EndMs, need.EndMs) <= 0)
                return After(other.EndMs + kicker.CooldownMs, need.EndMs - config.MinRemainingMs);   // the earlier kick is not back in time
            return After(need.EndMs + kicker.CooldownMs, other.EndMs - config.MinRemainingMs);       // this kick would starve the later one
        };

        // The member other than \a holder that still kicks the predicted cast \a other: free, in reach or a walk away, its interrupt back.
        auto const coverOf = [&](Commitment const& other, Kicker const& holder)
        {
            auto const itr = std::find_if(snapshot.Kickers.begin(), snapshot.Kickers.end(), [&](Kicker const& kicker)
            {
                if (kicker.Bot == holder.Bot || kicker.Group != holder.Group || !kicker.Alive || !kicker.KickSpell
                    || (kicker.Healer && other.Danger > config.HealerMaxDanger)
                    || After(now + kicker.CooldownLeftMs + config.ReadyMarginMs, other.EndMs - config.MinRemainingMs))
                    return false;
                // Where a member stands now says little about a cast that comes later; but one that is near its caster is not exchanged for one
                // that is not, before a grave cast.
                constexpr int64 LATER_MS = 3000;
                Reach const* const reach = snapshot.FindReach(kicker.Bot, other.Caster);
                if (other.Cost >= GRAVE_COST && !Near(reach, other.Cost) && Near(snapshot.FindReach(holder.Bot, other.Caster), other.Cost))
                    return false;
                return (Diff(other.DueMs, now) > LATER_MS || (reach && (reach->InRange || StepsIn(*reach, other.Cost))))
                    && std::none_of(committed.begin(), committed.end(), [&](Commitment const& own) { return own.Bot == kicker.Bot; });
            });
            return itr == snapshot.Kickers.end() ? nullptr : &*itr;
        };

        // Whether the open order \a other took its interrupt from an order on \a need's cast, which has not become twice as dear since: the two would
        // take it from each other until neither cast is kicked.
        auto const gaveWay = [&lane](Commitment const& other, Need const& need)
        {
            auto const byId = [&lane](uint64 id) -> Order const*
            {
                for (Order const& order : lane.Orders())
                    if (order.Id == id)
                        return &order;
                return nullptr;
            };
            Order const* const open = other.Id ? byId(other.Id) : nullptr;
            Order const* const given = open && open->Kick.Preempts ? byId(open->Kick.Preempts) : nullptr;
            return given && given->Target == need.Caster && given->Spell == need.Spell && !TakesFrom(need.Cost, given->Kick.Cost);
        };

        // Whether \a kicker alone is near the caster of a grave cast other than \a need's that no interrupt is given yet, and has its own back in
        // time for one of the two only.
        auto const soleFor = [&](Kicker const& kicker, Need const& need)
        {
            return std::any_of(needs.begin(), needs.end(), [&](Need const* other)
            {
                auto const takes = [&](Kicker const& one)
                {
                    return one.Group == other->Group && one.Alive && one.KickSpell && !(one.Healer && other->Danger > config.HealerMaxDanger)
                        && !After(now + one.CooldownLeftMs, other->EndMs - config.MinRemainingMs) && Near(snapshot.FindReach(one.Bot, other->Caster), other->Cost);
                };
                return other->Group == need.Group && other->Caster != need.Caster && other->Cost >= GRAVE_COST
                    && std::none_of(committed.begin(), committed.end(), [&](Commitment const& given)
                        { return given.Caster == other->Caster && given.Bot != kicker.Bot && given.Cost >= GRAVE_COST; })
                    && conflicts(kicker, need, Commitment{ kicker.Bot, other->Caster, other->EndMs, other->Cost, other->Danger, false, other->StartMs })
                    && takes(kicker)
                    && std::none_of(snapshot.Kickers.begin(), snapshot.Kickers.end(), [&](Kicker const& one) { return one.Bot != kicker.Bot && takes(one); });
            });
        };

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

            bool answered = false;
            Order const* unable = nullptr;      // the cast's unfired order, whose kicker cannot kick now (a predicted one's: stands away)
            std::vector<ObjectGuid> tried;
            Order const* lastFailed = nullptr;
            for (Order const& order : lane.Orders())
            {
                if (!SameNeed(order, need))
                    continue;
                if (IsUnfired(order.State) && order.Attempt < config.MaxHandOvers
                    && (need.CastId.IsEmpty() ? !ReachesCaster(snapshot, order) : !CanKickNow(snapshot, order, config)))
                    unable = &order;
                else if (IsOpen(order.State) || order.State == OrderState::Landed)
                    answered = true;
                else if (IsFailed(order.State))
                {
                    if (!ReachesAgain(snapshot, order, config))
                        tried.push_back(order.Bot);
                    if (!lastFailed || order.Id > lastFailed->Id)
                        lastFailed = &order;
                }
            }
            for (Order const& order : planned)
                if (SameNeed(order, need))
                    answered = true;
            if (answered)
                continue;

            uint32 const latest = need.EndMs - config.MinRemainingMs;
            if (unable && Diff(need.EndMs, now) < int64(config.FreshMs))
                continue;       // too late for another member to read it
            if (unable)
            {
                tried.push_back(unable->Bot);
                lastFailed = unable;
            }
            // A tactic stun on the caster covers the cast: no kick is ordered for it.
            if (!need.Ahead && BotOrder::StunCoversKick(lane.Board(), need.Caster, latest, snapshot.CasterStunned(need.Caster)))
                continue;
            // A cast predicted from SmartAI timers is ordered shortly before it is due: an order issued earlier holds a
            // kicker for a cast the caster may never start (it dies first, its timer waits for its other casts). Until
            // then the kicker it would go to is held for it (no order), so the casts after it in this pass do not
            // spend that kicker's interrupt.
            // While the caster still casts the same spell, an order on its next one would be taken for the running cast's.
            bool const runs = need.Ahead && std::any_of(snapshot.Needs.begin(), snapshot.Needs.end(),
                [&need](Need const& other) { return !other.CastId.IsEmpty() && other.Caster == need.Caster && other.Spell == need.Spell; });
            bool const holdOnly = need.CastId.IsEmpty() && need.Timer
                && (runs || Diff(need.StartMs, now) > int64(config.PredictLeadMs) + int64(LeadWalkMs(snapshot, need)));
            Kicker const* inRange = nullptr;
            Kicker const* stepIn = nullptr;
            bool stepInFree = false;            // its walk is short and it is alone near no other grave caster
            bool stepInLast = false;            // a tank's long walk: anybody else goes before it
            bool stepInGround = false;          // its walk leads through lasting ground: one with a clear walk goes before it
            Kicker const* fallback = nullptr;
            bool fallbackInRange = false;
            Kicker const* kept = nullptr;
            KeepRank keptAt;
            bool inRangeSole = false;           // the one in range is alone near another grave caster
            Kicker const* taken = nullptr;      // committed to a cast it gives up for this one when no free kicker reaches it
            bool takenInRange = false;
            std::vector<Commitment> takenCovers;    // the predicted casts it gives up, with the members that take them
            // The planned kicker first, then the rank order. A planned kicker that can kick but stands out of its reach for
            // now (thrown back, stepping out of a hazard) is waited for while the cast leaves PlannedWaitMs past its last
            // window; a planned melee kicker that can step in steps in.
            bool waitForPlanned = false;
            std::vector<Kicker const*> asked = kickers;
            if (!need.Planned.IsEmpty())
                std::stable_partition(asked.begin(), asked.end(), [&need](Kicker const* k) { return k->Bot == need.Planned; });
            std::string why;
            auto const passed = [&why, &need, unassigned](Kicker const* kicker, char const* reason)
            {
                if (unassigned && !need.CastId.IsEmpty())
                    why += (why.empty() ? "" : ",") + kicker->Name + ":" + reason;
            };
            for (Kicker const* kicker : asked)
            {
                if (waitForPlanned)
                    break;
                if (kicker->Group != need.Group)
                    continue;
                if (!kicker->Alive || !kicker->KickSpell)
                {
                    passed(kicker, kicker->Alive ? "no_kick" : "dead");
                    continue;
                }
                // The healer's interrupt is kept for the casts that heal, crowd-control or kill (danger 1-3): retail healers
                // kick rarely, and a heal is what they kick.
                bool const healerFallback = kicker->Healer && need.Danger > config.HealerMaxDanger;
                // Handing over: only a member that can kick now, or one that walks in when the kicker will not be in time; the
                // healer a damage cast only near its end.
                if (unable)
                {
                    Reach const* const at = snapshot.FindReach(kicker->Bot, need.Caster);
                    if (kicker->CooldownLeftMs || !at || (!at->InRange && (!at->StepIn || KicksInTime(snapshot, *unable, config)))
                        || (healerFallback && Diff(need.EndMs, now) > int64(config.HealerHandOverMs)))
                        continue;
                }
                if (healerFallback && need.Danger > config.HealerFallbackDanger)
                {
                    passed(kicker, "healer_kept");
                    continue;
                }
                if (std::find(tried.begin(), tried.end(), kicker->Bot) != tried.end())
                {
                    passed(kicker, "tried");
                    continue;
                }
                if (After(now + kicker->CooldownLeftMs + (kicker->CooldownLeftMs ? config.ReadyMarginMs : 0), latest))
                {
                    passed(kicker, "cooldown");
                    continue;   // its interrupt is not back before the cast's last window
                }

                bool conflict = false;
                bool takes = false;
                std::vector<Commitment> covers;
                for (Commitment const& other : committed)
                {
                    if (other.Bot != kicker->Bot)
                        continue;
                    // A cast that runs now goes before a predicted one that costs no more (at the same cost: is no more dangerous),
                    // and before an overdue one unless that costs far more: its caster has not begun it when it was due.
                    if (!need.CastId.IsEmpty() && !other.Open && (OverdueAgainst(other.DueMs, now, other.Danger, other.Cost, need.Cost)
                        || CostStep(other.Cost) < CostStep(need.Cost)
                        || (CostStep(other.Cost) == CostStep(need.Cost) && other.Danger >= need.Danger)))
                        continue;
                    // A caster casts one spell at a time: the one it was expected to cast waits for the end of the heal, control or deadly cast it began.
                    if (BeganInstead(!need.CastId.IsEmpty() && !other.Open, need.Caster == other.Caster, need.Danger, need.Cost, other.Cost, config))
                        continue;
                    if (!conflicts(*kicker, need, other))
                        continue;
                    // An open cast is certain, a predicted one is not: one of its kind, or one another member covers, is given up.
                    bool gives = false;
                    if (!need.CastId.IsEmpty() && !other.Open)
                    {
                        Kicker const* const cover = coverOf(other, *kicker);
                        // A grave one that no other member covers keeps its kicker from a damage cast that is not grave.
                        gives = cover || OpenHealFirst(need.Danger, need.Cost, other.Danger, other.Cost, config) || (other.Danger > config.HealerMaxDanger
                            && other.Cost < need.Cost * OVERDUE_COST && (other.Cost < GRAVE_COST || need.Cost >= GRAVE_COST));
                        if (cover)
                        {
                            covers.push_back(other);
                            covers.back().Bot = cover->Bot;
                            covers.back().Id = 0;
                        }
                    }
                    // ... and one that has not begun does not take the interrupt back.
                    bool const keeps = need.CastId.IsEmpty() && other.Open
                        && (OpenHealFirst(other.Danger, other.Cost, need.Danger, need.Cost, config) || gaveWay(other, need));
                    conflict = holdOnly || unable || healerFallback || keeps || (!gives && (!other.Id || !TakesFrom(need.Cost, other.Cost)));
                    if (conflict)
                        break;
                    takes = true;
                }
                if (conflict)
                {
                    passed(kicker, "conflict");
                    continue;
                }

                Reach const* const reach = snapshot.FindReach(kicker->Bot, need.Caster);
                if (holdOnly && (need.Ahead || need.Cost >= GRAVE_COST))
                {
                    // Everybody walks on until the cast is due.
                    KeepRank const at{ reach && (reach->InRange || StepsIn(*reach, need.Cost)), Near(reach, need.Cost), soleFor(*kicker, need) };
                    if (!kept || kicker->Bot == need.Planned || KeptBefore(*kicker, at, *kept, keptAt, recent))
                    {
                        kept = kicker;
                        keptAt = at;
                    }
                    if (kicker->Bot == need.Planned)
                        break;
                    continue;
                }
                if (!reach)
                {
                    passed(kicker, "no_reach");
                    continue;
                }
                if (takes)
                {
                    bool const arrives = reach->InRange || Arrives(*reach, need, now, config);
                    if (arrives && (!taken || (reach->InRange && !takenInRange)))
                    {
                        taken = kicker;
                        takenInRange = reach->InRange;
                        takenCovers = covers;
                    }
                    passed(kicker, "cheaper_order");
                    continue;
                }
                if (healerFallback && (reach->InRange || Arrives(*reach, need, now, config)))
                {
                    // A damage cast: the healer's interrupt only when no other kicker takes the cast (decided after the loop).
                    if (!fallback || (reach->InRange && !fallbackInRange))
                    {
                        fallback = kicker;
                        fallbackInRange = reach->InRange;
                    }
                    passed(kicker, "healer_fallback");
                    continue;
                }
                if (reach->InRange)
                {
                    if (kicker->Bot == need.Planned)
                    {
                        inRange = kicker;
                        break;
                    }
                    bool const sole = soleFor(*kicker, need);
                    if (!inRange || (kicker->Healer == inRange->Healer && sole != inRangeSole ? !sole
                        : InRangeBefore(*kicker, *inRange, recent, keepLong[need.Group])))
                    {
                        inRange = kicker;
                        inRangeSole = sole;
                    }
                    continue;
                }
                bool const canStepIn = Arrives(*reach, need, now, config);
                if (kicker->Bot == need.Planned)
                {
                    if (canStepIn)
                    {
                        stepIn = kicker;
                        break;
                    }
                    waitForPlanned = Diff(latest, now) > int64(config.PlannedWaitMs);
                    passed(kicker, waitForPlanned ? "wait_planned" : "out_of_reach");
                    continue;
                }
                if (canStepIn && (!stepIn || (stepInLast && !reach->LastResort) || (stepInLast == reach->LastResort && stepInGround && !reach->Ground)))
                {
                    stepIn = kicker;
                    stepInGround = reach->Ground;
                    stepInLast = reach->LastResort;
                    stepInFree = Near(reach, need.Cost) && !soleFor(*kicker, need);
                }
                else if (!canStepIn)
                    passed(kicker, ("out_of_reach(" + std::to_string(int(reach->DistanceYd + 0.5f)) + (reach->Why.empty() ? "" : " " + reach->Why) + ")").c_str());
            }
            if (waitForPlanned)
                continue;
            // The one in range is left to the grave cast that only it is near.
            if (inRange && inRangeSole && stepIn && stepInFree && !stepInGround && !stepInLast && !inRange->Healer && inRange->Bot != need.Planned)
                inRange = nullptr;
            Kicker const* const instead = taken ? taken : fallback;
            Kicker const* const chosen = kept ? kept : inRange ? inRange : stepIn && !(stepInLast && instead) ? stepIn : instead;
            if (!chosen)
            {
                if (unable)
                    continue;       // its kicker keeps the order: nobody else can kick now
                if (unheld && need.CastId.IsEmpty())
                    unheld->push_back(&need);
                if (unassigned && !need.CastId.IsEmpty())
                    unassigned->push_back({ &need, why });
                continue;
            }
            if (holdOnly)
            {
                if (keeps && need.Cost >= GRAVE_COST)
                    keeps->push_back({ &need, chosen->Bot, chosen->Name, Near(snapshot.FindReach(chosen->Bot, need.Caster), need.Cost) });
                committed.push_back({ chosen->Bot, need.Caster, need.EndMs, need.Cost, need.Danger, false, lane.DueSince(need.Caster, need.Spell, need.StartMs) });
                continue;
            }

            Order order;
            order.Kind = OrderKind::Kick;
            order.Bot = chosen->Bot;
            order.BotName = chosen->Name;
            order.Party = need.Group;
            order.Target = need.Caster;
            order.TargetEntry = need.CasterEntry;
            order.Kick.CastId = need.CastId;
            order.Spell = need.Spell;
            order.Kick.KickSpell = chosen->KickSpell;
            order.Kick.DueMs = need.StartMs;
            order.Kick.EndMs = need.EndMs;
            order.Kick.DeadlineMs = latest;
            order.Kick.ExpireMs = need.EndMs + 500;
            order.Kick.Priority = need.Danger;
            order.Kick.Cost = need.Cost;
            if (Reach const* const reach = snapshot.FindReach(chosen->Bot, need.Caster))
                order.Kick.ReachCost = reach->Cost;
            order.Kick.StepIn = !inRange && (chosen == stepIn || (chosen == taken && !takenInRange) || (chosen == fallback && !fallbackInRange));
            order.State = OrderState::Issued;
            order.StateMs = now;
            order.Attempt = lastFailed ? uint8(std::min(255, lastFailed->Attempt + 1)) : 0;
            order.Replaces = lastFailed ? lastFailed->Id : 0;
            // The order this one takes the interrupt of is given up, so that its cast gets another kicker.
            if (!need.CastId.IsEmpty() || chosen == taken)
                for (Commitment const& other : committed)
                    if (other.Bot == chosen->Bot && (!other.Open || chosen == taken) && other.Id && conflicts(*chosen, need, other))
                    {
                        order.Kick.Preempts = other.Id;
                        break;
                    }
            planned.push_back(order);
            // The covering members are kept for the casts given up, so no later cast of this pass takes them.
            if (chosen == taken)
                committed.insert(committed.end(), takenCovers.begin(), takenCovers.end());
            committed.push_back({ chosen->Bot, need.Caster, need.EndMs, need.Cost, need.Danger, !need.CastId.IsEmpty(), lane.DueSince(need.Caster, need.Spell, need.StartMs) });
        }
        return planned;
    }
}
