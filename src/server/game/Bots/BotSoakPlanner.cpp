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

#include "BotSoakPlanner.h"
#include <algorithm>
#include <cmath>

namespace BotSoakPlan
{
    Member const* Snapshot::FindMember(ObjectGuid guid) const
    {
        for (Member const& member : Members)
            if (member.Guid == guid)
                return &member;
        return nullptr;
    }

    uint32 Member::StacksOf(uint32 aura) const
    {
        for (auto const& [id, stacks] : AuraStacks)
            if (id == aura)
                return stacks;
        return 0;
    }

    Cast const* Snapshot::FindCast(ObjectGuid caster, ObjectGuid castId) const
    {
        for (Cast const& cast : Casts)
            if (cast.Caster == caster && cast.CastId == castId)
                return &cast;
        return nullptr;
    }

    uint32 HitsFor(Cast const& cast, uint32 alive, Config const& config)
    {
        if (cast.AtCaster)
            return cast.RuleSoakers;
        uint32 hits = uint32(std::ceil(float(alive) * config.MarkedShare));
        hits = std::max(hits, std::min<uint32>(config.MinHits, alive));
        return std::min<uint32>(hits, uint32(cast.RuleSoakers) + 1);
    }

    // ---- Lane --------------------------------------------------------------------------------------------------------

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && order->Kind == OrderKind::Soak ? order : nullptr;
    }

    Order const* Lane::OpenOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && IsOpen(order.State))
                return &order;
        return nullptr;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    Tracked* Lane::FindTracked(ObjectGuid caster, ObjectGuid castId)
    {
        for (Tracked& cast : _state.Casts)
            if (cast.Caster == caster && cast.CastId == castId)
                return &cast;
        return nullptr;
    }

    Tracked const* Lane::FindTracked(ObjectGuid caster, ObjectGuid castId) const
    {
        for (Tracked const& cast : _state.Casts)
            if (cast.Caster == caster && cast.CastId == castId)
                return &cast;
        return nullptr;
    }

    bool Lane::Tracks(ObjectGuid caster, ObjectGuid castId) const
    {
        Tracked const* const cast = FindTracked(caster, castId);
        return cast && !cast->Resolved;
    }

    bool Lane::Fire(uint64 id, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order || order->State != OrderState::Accepted)
            return false;
        _board.SetState(*order, OrderState::Fired, Reason::None, nowMs);
        return true;
    }

    LandResult Lane::Land(ObjectGuid caster, ObjectGuid castId, std::vector<ObjectGuid> const& hit, uint32 nowMs)
    {
        LandResult result;
        Tracked* const cast = FindTracked(caster, castId);
        if (!cast || cast->Resolved)
            return result;
        result.Tracked = true;
        result.Planned = cast->Planned;
        cast->Resolved = true;
        cast->ResolvedMs = nowMs;

        std::vector<ObjectGuid> ordered;
        for (Order& order : _board.Of(OrderKind::Soak))
        {
            if (order.Soak.Caster != caster || order.Soak.CastId != castId || !IsOpen(order.State))
                continue;
            ++result.Ordered;
            ordered.push_back(order.Bot);
            if (std::find(hit.begin(), hit.end(), order.Bot) != hit.end())
            {
                ++result.Landed;
                _board.SetState(order, OrderState::Landed, Reason::None, nowMs);
            }
            else
            {
                ++result.Missed;
                _board.SetState(order, OrderState::Missed, Reason::Range, nowMs);
            }
        }
        for (ObjectGuid const& guid : hit)
            if (std::find(ordered.begin(), ordered.end(), guid) == ordered.end())
                ++result.Unordered;
        return result;
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<uint64> ids;
        for (Order const& order : Orders())
            if (IsOpen(order.State))
                ids.push_back(order.Id);
        for (uint64 const id : ids)
        {
            Order* const order = Find(id);
            Tracked const* const cast = FindTracked(order->Soak.Caster, order->Soak.CastId);
            Member const* const member = snapshot.FindMember(order->Bot);
            if (!member || !member->Alive)
            {
                if (IsUnfired(order->State))
                    _board.SetState(*order, OrderState::Refused, Reason::Dead, now);
                else
                    _board.SetState(*order, OrderState::Missed, Reason::Dead, now);
                continue;
            }
            if (!snapshot.FindCast(order->Soak.Caster, order->Soak.CastId))
            {
                // The cast is no longer being cast and its hit was not reported: it stopped before its end, or it ended
                // and nothing reported the hit.
                uint32 const landMs = cast ? cast->LandMs : order->Soak.LandMs;
                if (Diff(landMs, now) > 300)
                    _board.SetState(*order, OrderState::Cancelled, Reason::CastEnded, now);
                else if (Diff(now, landMs) > int64(config.OutcomeMs))
                    _board.SetState(*order, OrderState::Expired, Reason::NoOutcome, now);
                continue;
            }
            if (order->State == OrderState::Issued && Diff(now, order->IssuedMs) > int64(config.AckTimeoutMs))
                _board.SetState(*order, OrderState::Refused, Reason::Unknown, now);
        }

        // A human who walked into a circle after its plan is a hit the plan counts on: the bots still walking in beyond the
        // planned hits stand down (covered), the farthest first. A member already in the circle keeps its spot.
        for (Cast const& cast : snapshot.Casts)
        {
            Tracked const* const tracked = FindTracked(cast.Caster, cast.CastId);
            if (!tracked || !tracked->Planned || tracked->Resolved)
                continue;
            auto const distance = [&cast](Member const& member) { return std::hypot(member.X - cast.X, member.Y - cast.Y); };
            uint32 humans = 0;
            uint32 present = 0;
            for (Member const& member : snapshot.Members)
            {
                if (member.Party != cast.Party || !member.Alive)
                    continue;
                bool const marked = !cast.AtCaster && member.Guid == cast.Marked;
                bool const inside = marked || distance(member) <= cast.Radius;
                if (inside && !member.Bot)
                {
                    ++humans;
                    ++present;
                }
                else if (inside && member.Tank && !marked)
                    ++present;
            }
            if (!humans)
                continue;
            uint32 open = 0;
            std::vector<std::pair<float, uint64>> walking;
            for (Order const& order : Orders())
            {
                if (order.Soak.Caster != cast.Caster || order.Soak.CastId != cast.CastId || !IsOpen(order.State))
                    continue;
                Member const* const member = snapshot.FindMember(order.Bot);
                // A tank in the circle is counted as present already.
                if (member && member->Tank && distance(*member) <= cast.Radius && !order.Soak.Marked)
                    continue;
                ++open;
                if (!order.Soak.Marked && IsUnfired(order.State) && member && distance(*member) > cast.Radius)
                    walking.emplace_back(distance(*member), order.Id);
            }
            if (open + present <= tracked->Planned)
                continue;
            std::sort(walking.begin(), walking.end(), [](auto const& a, auto const& b) { return a.first > b.first; });
            uint32 const extra = std::min<uint32>(open + present - tracked->Planned, uint32(walking.size()));
            for (uint32 i = 0; i < extra; ++i)
                if (Order* const order = Find(walking[i].second))
                    _board.SetState(*order, OrderState::Cancelled, Reason::Covered, now);
        }

        std::erase_if(_state.Casts, [&](Tracked const& cast)
        {
            uint32 const end = cast.Resolved ? cast.ResolvedMs : cast.LandMs + config.OutcomeMs;
            return Diff(now, end) > int64(config.KeepMs);
        });
        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::Soak && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders)
    {
        _state.Parties = snapshot.Parties;
        for (Cast const& cast : snapshot.Casts)
        {
            if (FindTracked(cast.Caster, cast.CastId))
                continue;
            Tracked tracked;
            tracked.Party = cast.Party;
            tracked.Caster = cast.Caster;
            tracked.CastId = cast.CastId;
            tracked.Spell = cast.Spell;
            tracked.LandMs = snapshot.NowMs + uint32(std::max(cast.RemainingMs, 0));
            _state.Casts.push_back(tracked);
        }
        for (Order& order : orders)
        {
            if (Tracked* const tracked = FindTracked(order.Soak.Caster, order.Soak.CastId))
                tracked->Planned = order.Soak.Planned;
            _board.Issue(std::move(order), snapshot.NowMs);
        }
    }

    // ---- the planner -------------------------------------------------------------------------------------------------

    namespace
    {
        float DistanceTo(Member const& member, Cast const& cast)
        {
            return std::hypot(member.X - cast.X, member.Y - cast.Y);
        }

        /// How well \a member reaches the circle of \a cast before it lands: 0 = not at all, 1 = only at its full run speed
        /// (or, in a cast's first plan, within `MaxWalkYd`), 2 = at `TravelSlack` of its run speed, with time to spare.
        /// A healer is never walked beyond `MaxWalkYd`.
        int ReachTier(Member const& member, Cast const& cast, float distance, Config const& config, bool replacement)
        {
            if (distance <= cast.Radius)
                return 2;
            if (!member.CanMove)
                return 0;
            float const runSeconds = float(std::max<int32>(cast.RemainingMs - int32(config.ReactionMs), 0)) / 1000.0f;
            float const reach = member.RunSpeed * runSeconds;
            bool const runReaches = distance <= cast.Radius + reach;
            if (member.Healer && distance > config.MaxWalkYd)
                return 0;
            if (distance <= cast.Radius + reach * TravelSlack)
                return 2;
            if (runReaches)
                return 1;
            return !replacement && distance <= config.MaxWalkYd ? 1 : 0;
        }

        Order MakeOrder(Member const& member, Cast const& cast, uint32 planned, uint8 rank, bool marked, float distance, uint32 now)
        {
            Order order;
            order.Kind = OrderKind::Soak;
            order.Bot = member.Guid;
            order.BotName = member.Name;
            order.Party = cast.Party;
            order.Target = cast.AtCaster ? cast.Caster : cast.Marked;
            order.TargetEntry = cast.CasterEntry;
            order.Spell = cast.Spell;
            order.Soak.Caster = cast.Caster;
            order.Soak.CastId = cast.CastId;
            order.Soak.X = cast.X;
            order.Soak.Y = cast.Y;
            order.Soak.Radius = cast.Radius;
            order.Soak.LandMs = now + uint32(std::max(cast.RemainingMs, 0));
            order.Soak.Rank = rank;
            order.Soak.Planned = uint8(std::min<uint32>(planned, 255));
            order.Soak.Marked = marked;
            order.Soak.DistanceYd = distance;
            return order;
        }
    }

    std::vector<Order> PlanSoaks(Snapshot const& snapshot, Lane const& lane, Config const& config)
    {
        std::vector<Order> out;
        uint32 const now = snapshot.NowMs;
        // A member holds one soak at a time: an open order on an earlier cast, or one given in this plan, keeps it.
        std::vector<ObjectGuid> busy;
        for (Order const& order : lane.Orders())
            if (IsOpen(order.State))
                busy.push_back(order.Bot);

        std::vector<Cast const*> casts;
        for (Cast const& cast : snapshot.Casts)
            casts.push_back(&cast);
        // Circles that overlap in time are planned in the order they land.
        std::sort(casts.begin(), casts.end(), [](Cast const* a, Cast const* b)
        {
            return a->RemainingMs != b->RemainingMs ? a->RemainingMs < b->RemainingMs : a->Caster < b->Caster;
        });

        for (Cast const* const castPtr : casts)
        {
            Cast const& cast = *castPtr;
            if (std::find(snapshot.Parties.begin(), snapshot.Parties.end(), cast.Party) == snapshot.Parties.end())
                continue;
            bool const known = lane.Tracks(cast.Caster, cast.CastId);
            bool resolved = false;
            for (Tracked const& tracked : lane.Casts())
                if (tracked.Caster == cast.Caster && tracked.CastId == cast.CastId && tracked.Resolved)
                    resolved = true;
            if (resolved)
                continue;

            uint32 alive = 0;
            for (Member const& member : snapshot.Members)
                if (member.Party == cast.Party && member.Alive)
                    ++alive;
            uint32 const planned = HitsFor(cast, alive, config);

            // The orders this cast holds: open ones count toward the plan; failed ones are replaced once each and keep
            // their bot out of it.
            uint32 open = 0;
            uint32 openSoakers = 0;
            std::vector<ObjectGuid> failedBots;
            std::vector<Order const*> toReplace;
            for (Order const& order : lane.Orders())
            {
                if (order.Soak.Caster != cast.Caster || order.Soak.CastId != cast.CastId)
                    continue;
                if (IsOpen(order.State))
                {
                    ++open;
                    if (!order.Soak.Marked)
                        ++openSoakers;
                }
                else
                {
                    failedBots.push_back(order.Bot);
                    if (IsFailed(order.State) && !order.Soak.Marked)
                    {
                        bool replaced = false;
                        for (Order const& other : lane.Orders())
                            if (other.Replaces == order.Id)
                                replaced = true;
                        if (!replaced)
                            toReplace.push_back(&order);
                    }
                }
            }

            // The marked member is hit wherever it stands: it is ordered to hold still (a human is counted, not ordered).
            uint32 present = 0;
            if (!cast.AtCaster)
                if (Member const* const marked = snapshot.FindMember(cast.Marked); marked && marked->Alive)
                {
                    if (!marked->Bot)
                        ++present;
                    else if (!known && std::find(busy.begin(), busy.end(), marked->Guid) == busy.end()
                        && std::find(failedBots.begin(), failedBots.end(), marked->Guid) == failedBots.end())
                    {
                        out.push_back(MakeOrder(*marked, cast, planned, 0, true, 0.0f, now));
                        busy.push_back(marked->Guid);
                        ++open;
                    }
                }

            // The candidates: living members that reach the circle in time: those with time to spare first, a tank last.
            struct Candidate { int Tier; float Distance; Member const* Who; };
            std::vector<Candidate> candidates;
            for (Member const& member : snapshot.Members)
            {
                if (member.Party != cast.Party || !member.Alive || member.Guid == cast.Marked)
                    continue;
                float const distance = DistanceTo(member, cast);
                if (!member.Bot)
                {
                    // A human is not ordered; one standing in the circle is a hit the plan counts on.
                    if (distance <= cast.Radius)
                        ++present;
                    continue;
                }
                if (member.Tank && distance <= cast.Radius)
                {
                    // A tank keeps its spot: one already in the circle is a hit the plan counts on.
                    ++present;
                    continue;
                }
                if (std::find(busy.begin(), busy.end(), member.Guid) != busy.end()
                    || std::find(failedBots.begin(), failedBots.end(), member.Guid) != failedBots.end())
                    continue;
                int const tier = ReachTier(member, cast, distance, config, known);
                if (!tier)
                    continue;
                // A tank outside the circle is a last resort and only where it can run there in time.
                candidates.push_back({ member.Tank ? 0 : tier, distance, &member });
            }
            auto const isPlanned = [&cast](Member const* member)
            {
                return std::find(cast.Planned.begin(), cast.Planned.end(), member->Guid) != cast.Planned.end();
            };
            std::sort(candidates.begin(), candidates.end(), [&](auto const& a, auto const& b)
            {
                if (a.Tier != b.Tier)
                    return a.Tier > b.Tier;
                bool const aPlanned = isPlanned(a.Who), bPlanned = isPlanned(b.Who);
                if (aPlanned != bPlanned)
                    return aPlanned;
                if (cast.PreferLowAura)
                {
                    uint32 const aStacks = a.Who->StacksOf(cast.PreferLowAura), bStacks = b.Who->StacksOf(cast.PreferLowAura);
                    if (aStacks != bStacks)
                        return aStacks < bStacks;
                }
                return a.Distance != b.Distance ? a.Distance < b.Distance : a.Who->Guid < b.Who->Guid;
            });

            uint32 const have = open + present;
            if (have >= planned)
                continue;
            // Late in the cast no new soaker is walked in; the first plan of a cast always orders.
            if (known && cast.RemainingMs < int32(config.LateMs))
                continue;
            // An areatrigger circle under impacts still landing waits for them while it has time.
            if (open == 0 && failedBots.empty() && cast.UnderImpact && cast.RemainingMs > int32(config.ImpactHoldMs))
                continue;
            uint32 rank = openSoakers;
            std::size_t next = 0;
            for (uint32 n = have; n < planned && next < candidates.size(); ++n, ++next)
            {
                float const distance = candidates[next].Distance;
                Member const* const member = candidates[next].Who;
                Order order = MakeOrder(*member, cast, planned, uint8(std::min<uint32>(++rank, 255)), false, distance, now);
                if (!toReplace.empty())
                {
                    order.Replaces = toReplace.front()->Id;
                    order.Attempt = uint8(std::min<uint32>(toReplace.front()->Attempt + 1u, 255));
                    toReplace.erase(toReplace.begin());
                }
                out.push_back(std::move(order));
                busy.push_back(member->Guid);
            }
        }
        return out;
    }
}
