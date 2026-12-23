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

#include "BotPositionPlanner.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace BotPositionPlan
{
    Member const* Snapshot::FindMember(ObjectGuid guid) const
    {
        for (Member const& member : Members)
            if (member.Guid == guid)
                return &member;
        return nullptr;
    }

    WalkOutNeed const* Snapshot::FindWalkOut(ObjectGuid caster, ObjectGuid castId) const
    {
        for (WalkOutNeed const& need : WalkOuts)
            if (need.Caster == caster && need.CastId == castId)
                return &need;
        return nullptr;
    }

    StandNeed const* Snapshot::FindStand(ObjectGuid party) const
    {
        for (StandNeed const& need : Stands)
            if (need.Party == party)
                return &need;
        return nullptr;
    }

    SpreadNeed const* Snapshot::FindSpread(ObjectGuid bearer, ObjectGuid castId) const
    {
        for (SpreadNeed const& need : Spreads)
            if (need.Bearer == bearer && need.CastId == castId)
                return &need;
        return nullptr;
    }

    namespace
    {
        constexpr float Pi = 3.14159265358979323846f;

        /// Whether the segment from (ax, ay) to (bx, by) passes within \a radius of (cx, cy).
        bool SegmentCrossesDisk(float ax, float ay, float bx, float by, float cx, float cy, float radius)
        {
            float const dx = bx - ax;
            float const dy = by - ay;
            float const len2 = dx * dx + dy * dy;
            float t = len2 > 0.0f ? ((cx - ax) * dx + (cy - ay) * dy) / len2 : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            return std::hypot(ax + t * dx - cx, ay + t * dy - cy) < radius;
        }

        bool IsPositionKind(OrderKind kind)
        {
            return kind == OrderKind::WalkOut || kind == OrderKind::Stand || kind == OrderKind::Spread || kind == OrderKind::Stack;
        }

        float NearestOther(std::vector<Member> const& others, float x, float y)
        {
            float nearest = -1.0f;
            for (Member const& other : others)
                if (float const yd = std::hypot(other.X - x, other.Y - y); nearest < 0.0f || yd < nearest)
                    nearest = yd;
            return nearest;
        }

        uint32 StandDeadline(uint32 now, float travel, float speed, Config const& config)
        {
            uint32 const walkMs = uint32(travel / std::max(speed, 1.0f) * 1000.0f) + config.StandSlackMs;
            return now + std::clamp(walkMs, config.StandMinMs, config.StandMaxMs);
        }
    }

    Spot ChooseWalkOutSpot(WalkOutNeed const& need, Member const& member, std::vector<Member> const& others,
        std::vector<std::pair<float, float>> const& avoid, Config const& config, UsableFn const& usable)
    {
        struct Candidate
        {
            float X;
            float Y;
            float Score;
            float Clear;
            float Travel;
            bool Edge;
        };
        std::vector<Candidate> candidates;
        float const clearance = member.CombatReach + 1.0f;
        float maxTravel = std::max(config.MinWalkYd, member.RunSpeed * 5.0f);
        bool const edgeWalk = need.RuleYd >= config.FullWalkOutYd && need.HasArena && need.ArenaRadius > 0.0f;
        if (edgeWalk)
            maxTravel = std::max(maxTravel, member.RunSpeed * float(std::max(need.RemainingMs, 0) + int32(config.WalkOutGraceMs)) / 1000.0f);

        auto consider = [&](float x, float y, bool edge)
        {
            if (need.HasNoGo && std::hypot(x - need.NoGoX, y - need.NoGoY) < need.NoGoRadius + clearance)
                return;
            // With a stand, the spot is on the stand's side of the disk.
            if (need.HasNoGo && need.HasStand
                && (x - need.NoGoX) * std::cos(need.StandBearing) + (y - need.NoGoY) * std::sin(need.StandBearing) < need.NoGoRadius)
                return;
            for (auto const& [ax, ay] : avoid)
                if (std::hypot(x - ax, y - ay) < config.RefusedSpotYd)
                    return;
            float travel = std::hypot(x - member.X, y - member.Y);
            // A walk across the disk goes round it: about its radius more.
            if (need.HasNoGo && SegmentCrossesDisk(member.X, member.Y, x, y, need.NoGoX, need.NoGoY, need.NoGoRadius + clearance))
                travel += need.NoGoRadius + clearance;
            if (travel > maxTravel)
                return;
            float const clear = NearestOther(others, x, y);
            if (edge)
                // An edge spot farther from every member wins; the walk breaks a tie. Every edge spot ranks first.
                candidates.push_back({ x, y, -1000.0f - clear + 0.1f * travel, clear, travel, true });
            else
            {
                float const ringClear = clear < 0.0f ? need.RuleYd : std::min(clear, need.RuleYd);
                candidates.push_back({ x, y, travel + 3.0f * (need.RuleYd - ringClear), clear, travel, false });
            }
        };
        if (edgeWalk)
        {
            float const edge = need.ArenaRadius - config.EdgeMarginYd;
            for (uint32 i = 0; i < config.EdgeSpots; ++i)
            {
                float const angle = 2.0f * Pi * float(i) / float(config.EdgeSpots);
                consider(need.ArenaX + std::cos(angle) * edge, need.ArenaY + std::sin(angle) * edge, true);
            }
        }
        // The rings round the member and round the other members' centre, starting away from the centre.
        float centreX = member.X;
        float centreY = member.Y;
        if (!others.empty())
        {
            float sumX = 0.0f;
            float sumY = 0.0f;
            for (Member const& other : others)
            {
                sumX += other.X;
                sumY += other.Y;
            }
            centreX = sumX / float(others.size());
            centreY = sumY / float(others.size());
        }
        float away = std::atan2(member.Y - centreY, member.X - centreX);
        if (std::hypot(member.X - centreX, member.Y - centreY) < 2.0f)
            away = need.HasStand ? need.StandBearing : 0.0f;
        for (float const distance : { need.RuleYd * 0.6f, need.RuleYd, need.RuleYd * 1.3f })
            for (uint32 i = 0; i < 24; ++i)
            {
                float const angle = away + 2.0f * Pi * float(i) / 24.0f;
                consider(member.X + std::cos(angle) * distance, member.Y + std::sin(angle) * distance, false);
                consider(centreX + std::cos(angle) * (distance + 2.0f), centreY + std::sin(angle) * (distance + 2.0f), false);
            }
        std::stable_sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Score < b.Score; });

        Spot spot;
        uint32 queries = 0;
        for (Candidate const& candidate : candidates)
        {
            if (queries++ >= config.UsableQueries)
                break;
            if (usable && !usable(member.Guid, candidate.X, candidate.Y))
                continue;
            spot.X = candidate.X;
            spot.Y = candidate.Y;
            spot.TravelYd = candidate.Travel;
            spot.ClearYd = candidate.Clear;
            spot.Edge = candidate.Edge;
            spot.Found = true;
            break;
        }
        return spot;
    }

    float TankStandYd(StandNeed const& need, Member const& tank)
    {
        return need.BossYd + std::max(tank.MeleeReachYd - 1.0f, 2.0f);
    }

    Spot ChooseSpreadSpot(SpreadNeed const& need, Member const& member, std::vector<Member> const& others,
        std::vector<std::pair<float, float>> const& taken, std::vector<std::pair<float, float>> const& avoid, Config const& config,
        UsableFn const& usable)
    {
        struct Candidate
        {
            float X;
            float Y;
            float Score;
            float Margin;       // the least distance past the area's reach of a member or a taken spot (< 0: inside)
            uint32 Inside;      // the members and taken spots the area would hit
            float Travel;
            bool Reaches;       // the bearer still reaches its victim (and a ranged one the boss) from here
            bool Edge;          // a drop_edge spot on the outer edge of the floor
        };
        std::vector<Candidate> candidates;
        float const reach = member.RunSpeed * float(std::max<int32>(need.RemainingMs - int32(config.SpreadReactionMs), 0)) / 1000.0f;

        auto consider = [&](float x, float y, bool edge = false)
        {
            if (need.HasNoGo && std::hypot(x - need.NoGoX, y - need.NoGoY) < need.NoGoRadius + member.CombatReach)
                return;
            // A drop_edge bearer's drop lands clear of every live drop.
            for (SpreadNeed::Drop const& drop : need.Drops)
                if (std::hypot(x - drop.X, y - drop.Y) < 2.0f * drop.Radius + config.DropGapYd)
                    return;
            if (need.HasArena && std::hypot(x - need.ArenaX, y - need.ArenaY) > need.ArenaRadius - member.CombatReach)
                return;
            for (auto const& [ax, ay] : avoid)
                if (std::hypot(x - ax, y - ay) < config.RefusedSpotYd)
                    return;
            float const travel = std::hypot(x - member.X, y - member.Y);
            if (travel > reach)
                return;
            float const centreYd = need.HasCentre ? std::hypot(x - need.CentreX, y - need.CentreY) : 0.0f;
            // A walk ends within the outer ring round the boss (its casters keep it in reach); the bearer's own place stays.
            if (!edge && travel > 0.5f && centreYd > config.SpreadMaxCentreYd)
                return;
            float margin = 1000.0f;
            uint32 inside = 0;
            for (Member const& other : others)
            {
                float const hit = need.AreaYd + member.CombatReach + other.CombatReach;
                float const yd = std::hypot(other.X - x, other.Y - y) - hit;
                margin = std::min(margin, yd);
                if (yd < 0.0f)
                    ++inside;
            }
            for (auto const& [tx, ty] : taken)
            {
                float const yd = std::hypot(tx - x, ty - y) - (need.AreaYd + 2.0f * member.CombatReach);
                margin = std::min(margin, yd);
                if (yd < 0.0f)
                    ++inside;
            }
            bool const reaches = (!member.HasVictim || std::hypot(x - member.VictimX, y - member.VictimY) <= member.VictimReachYd)
                && (member.CentreReachYd <= 0.0f || !need.HasCentre || centreYd <= member.CentreReachYd);
            float const score = edge ? travel : travel + config.SpreadCentreWeight * centreYd;
            candidates.push_back({ x, y, score, margin, inside, travel, reaches, edge });
        };

        if (need.DropEdge)
            for (auto const& [ex, ey] : need.Edge)
                consider(ex, ey, true);
        consider(member.X, member.Y);
        // A ring round the bearer's victim inside its reach: a spot from which it keeps dealing damage.
        if (member.HasVictim && member.VictimReachYd > 0.0f)
            for (float const share : { 0.85f, 0.65f })
                for (uint32 i = 0; i < 40; ++i)
                {
                    float const angle = 2.0f * Pi * float(i) / 40.0f;
                    consider(member.VictimX + std::cos(angle) * member.VictimReachYd * share,
                        member.VictimY + std::sin(angle) * member.VictimReachYd * share);
                }
        if (need.HasCentre)
            for (float radius = std::max(need.AreaYd + 4.0f, 6.0f); radius <= config.SpreadMaxCentreYd; radius += 3.0f)
                for (uint32 i = 0; i < 40; ++i)
                {
                    float const angle = 2.0f * Pi * float(i) / 40.0f;
                    consider(need.CentreX + std::cos(angle) * radius, need.CentreY + std::sin(angle) * radius);
                }
        for (float const distance : { need.AreaYd * 0.5f, need.AreaYd + 3.0f, 2.0f * need.AreaYd + 3.0f, 3.0f * need.AreaYd + 3.0f })
            for (uint32 i = 0; i < 24; ++i)
            {
                float const angle = 2.0f * Pi * float(i) / 24.0f;
                consider(member.X + std::cos(angle) * distance, member.Y + std::sin(angle) * distance);
            }

        // The clear spots first, those from which the bearer still reaches its victim first among them, by their score; then,
        // when none is clear, the fewest members inside, the widest margin.
        std::stable_sort(candidates.begin(), candidates.end(), [&config](Candidate const& a, Candidate const& b)
        {
            bool const aClear = a.Margin >= config.SpreadClearYd;
            bool const bClear = b.Margin >= config.SpreadClearYd;
            if (aClear != bClear)
                return aClear;
            if (aClear)
            {
                if (a.Edge != b.Edge)
                    return a.Edge;
                if (a.Reaches != b.Reaches)
                    return a.Reaches;
                return a.Score < b.Score;
            }
            if (a.Inside != b.Inside)
                return a.Inside < b.Inside;
            if (std::abs(a.Margin - b.Margin) > 0.5f)
                return a.Margin > b.Margin;
            return a.Score < b.Score;
        });

        Spot spot;
        uint32 queries = 0;
        for (Candidate const& candidate : candidates)
        {
            if (queries++ >= config.UsableQueries)
                break;
            // The bot's own place needs no walk.
            if (candidate.Travel > 0.5f && usable && !usable(member.Guid, candidate.X, candidate.Y))
                continue;
            spot.X = candidate.X;
            spot.Y = candidate.Y;
            spot.TravelYd = candidate.Travel;
            spot.ClearYd = candidate.Margin;
            spot.Edge = candidate.Edge;
            spot.Found = true;
            break;
        }
        return spot;
    }

    // ---- Lane --------------------------------------------------------------------------------------------------------

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && IsPositionKind(order->Kind) ? order : nullptr;
    }

    Order const* Lane::AreaOrderOf(ObjectGuid bot, ObjectGuid bearer, ObjectGuid castId) const
    {
        Order const* found = nullptr;
        for (Order const& order : _board.All())
            if ((order.Kind == OrderKind::Spread || order.Kind == OrderKind::Stack) && order.Bot == bot && order.Target == bearer
                && order.Position.CastId == castId)
                found = &order;
        return found;
    }

    Order const* Lane::OpenStackOf(ObjectGuid bot) const
    {
        Order const* found = nullptr;
        for (Order const& order : Stacks())
            if (order.Bot == bot && order.Target != bot && IsOpen(order.State))
                found = &order;
        return found;
    }

    bool Lane::HoldsMoveOrder(ObjectGuid bot) const
    {
        for (Order const& order : _board.All())
            if ((order.Kind == OrderKind::WalkOut || order.Kind == OrderKind::Spread || order.Kind == OrderKind::Stack) && order.Bot == bot
                && IsOpen(order.State))
                return true;
        return false;
    }

    void Lane::NoteLanding(uint64 id, bool onBot, float x, float y)
    {
        Order* const order = Find(id);
        if (!order)
            return;
        if (order->Position.Hits < 0xFFFF)
            ++order->Position.Hits;
        if (onBot)
        {
            order->Position.LandSeen = true;
            order->Position.LandX = x;
            order->Position.LandY = y;
        }
        else if (order->Position.OtherHits < 0xFFFF)
            ++order->Position.OtherHits;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    Order const* Lane::WalkOutOf(ObjectGuid bot, ObjectGuid caster, ObjectGuid castId) const
    {
        Order const* found = nullptr;
        for (Order const& order : WalkOuts())
            if (order.Bot == bot && order.Target == caster && order.Position.CastId == castId)
                found = &order;
        return found;
    }

    Order const* Lane::OpenWalkOutOf(ObjectGuid bot) const
    {
        Order const* found = nullptr;
        for (Order const& order : WalkOuts())
            if (order.Bot == bot && IsOpen(order.State))
                found = &order;
        return found;
    }

    Order const* Lane::StandOf(ObjectGuid bot) const
    {
        Order const* found = nullptr;
        for (Order const& order : Stands())
            if (order.Bot == bot)
                found = &order;
        if (found && (found->State == OrderState::Refused || found->State == OrderState::Cancelled))
            return nullptr;
        return found;
    }

    bool Lane::Fire(uint64 id, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order || order->State != OrderState::Accepted)
            return false;
        _board.SetState(*order, OrderState::Fired, Reason::None, nowMs);
        return true;
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<uint64> ids;
        for (Order const& order : _board.All())
            if (IsPositionKind(order.Kind) && IsOpen(order.State))
                ids.push_back(order.Id);
        for (uint64 const id : ids)
        {
            Order* const order = Find(id);
            if (order->Kind == OrderKind::Spread || order->Kind == OrderKind::Stack)
            {
                SweepArea(*order, snapshot, config);
                continue;
            }
            bool const walkOut = order->Kind == OrderKind::WalkOut;
            if (std::find(snapshot.Parties.begin(), snapshot.Parties.end(), order->Party) == snapshot.Parties.end())
            {
                // The encounter is over for the party (or its controller no longer plans it).
                if (!walkOut || Diff(order->Position.DeadlineMs - config.WalkOutGraceMs, now) > int64(config.OutcomeGraceMs))
                {
                    _board.SetState(*order, OrderState::Cancelled, walkOut ? Reason::CastEnded : Reason::WindowClosed, now);
                    continue;
                }
            }
            Member const* const member = snapshot.FindMember(order->Bot);
            if (!member || !member->Alive)
            {
                _board.SetState(*order, IsUnfired(order->State) ? OrderState::Refused : OrderState::Missed, Reason::Dead, now);
                continue;
            }
            if (order->State == OrderState::Issued && Diff(now, order->IssuedMs) > int64(config.AckTimeoutMs))
            {
                _board.SetState(*order, OrderState::Refused, Reason::Unknown, now);
                continue;
            }
            bool const due = !After(order->Position.DeadlineMs, now);
            if (walkOut && !due && !snapshot.FindWalkOut(order->Target, order->Position.CastId)
                && Diff(order->Position.DeadlineMs - config.WalkOutGraceMs, now) > int64(config.OutcomeGraceMs))
            {
                // The cast stopped before its end (its caster died, or it was interrupted).
                _board.SetState(*order, OrderState::Cancelled, Reason::CastEnded, now);
                continue;
            }
            if (!due || order->State == OrderState::Issued)
                continue;
            // The outcome: where the member stands at the deadline.
            float reachedYd = std::hypot(member->X - order->Position.X, member->Y - order->Position.Y);
            float tolerance = order->Position.ToleranceYd;
            if (!walkOut && order->Position.Role == PositionRole::Melee)
                if (StandNeed const* const stand = snapshot.FindStand(order->Party))
                {
                    // A melee slot turns with the boss: reached within the member's melee reach of the boss.
                    reachedYd = std::hypot(member->X - stand->BossX, member->Y - stand->BossY);
                    tolerance = member->MeleeReachYd + 1.0f;
                }
            if (reachedYd <= tolerance)
                _board.SetState(*order, OrderState::Landed, Reason::None, now);
            else
                _board.SetState(*order, OrderState::Missed, Reason::Range, now);
        }

        // Closed records go after KeepMs, except a bot's newest stand while its party is planned (its current slot).
        _board.EraseIf([&](Order const& order)
        {
            if (!IsPositionKind(order.Kind) || IsOpen(order.State)
                || Diff(now, order.StateMs) <= int64(config.KeepMs))
                return false;
            if (order.Kind == OrderKind::Stand
                && std::find(snapshot.Parties.begin(), snapshot.Parties.end(), order.Party) != snapshot.Parties.end())
                for (Order const& newer : _board.Of(OrderKind::Stand))
                    if (newer.Bot == order.Bot && newer.Id >= order.Id)
                        return newer.Id != order.Id;
            return true;
        });
    }

    void Lane::SweepArea(Order& order, Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        int64 const toLand = Diff(order.Position.DeadlineMs, now);
        bool const early = !order.Position.LandSeen && toLand > int64(config.OutcomeGraceMs);
        if (std::find(snapshot.Parties.begin(), snapshot.Parties.end(), order.Party) == snapshot.Parties.end() && early)
        {
            // The encounter is over for the party before the area landed.
            _board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
            return;
        }
        Member const* const member = snapshot.FindMember(order.Bot);
        if (!member || !member->Alive)
        {
            _board.SetState(order, IsUnfired(order.State) ? OrderState::Refused : OrderState::Missed, Reason::Dead, now);
            return;
        }
        if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) > int64(config.AckTimeoutMs))
        {
            _board.SetState(order, OrderState::Refused, Reason::Unknown, now);
            return;
        }
        if (early && !snapshot.FindSpread(order.Target, order.Position.CastId))
        {
            // The aura ended before its time (dispelled, or its bearer left): nothing lands.
            _board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
            return;
        }
        if (Diff(now, order.Position.DeadlineMs) < int64(config.SpreadOutcomeMs) || order.State == OrderState::Issued)
            return;
        // The outcome: where the bot stood when the area landed (else now).
        float const x = order.Position.LandSeen ? order.Position.LandX : member->X;
        float const y = order.Position.LandSeen ? order.Position.LandY : member->Y;
        bool const reached = std::hypot(x - order.Position.X, y - order.Position.Y) <= order.Position.ToleranceYd
            // A stack member the area hit stood inside it.
            || (order.Kind == OrderKind::Stack && order.Target != order.Bot && order.Position.LandSeen);
        _board.SetState(order, reached ? OrderState::Landed : OrderState::Missed, reached ? Reason::None : Reason::Range, now);
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders)
    {
        _state.Parties = snapshot.Parties;
        for (Order& order : orders)
        {
            // A new order replaces the bot's open stand: a new slot, or a walk-out that takes the bot off its stand.
            std::vector<uint64> superseded;
            for (Order const& old : _board.Of(OrderKind::Stand))
                if (old.Bot == order.Bot && IsOpen(old.State))
                    superseded.push_back(old.Id);
            for (uint64 const id : superseded)
                if (Order* const old = Find(id))
                    _board.SetState(*old, OrderState::Cancelled, Reason::OtherOrder, snapshot.NowMs);
            _board.Issue(std::move(order), snapshot.NowMs);
        }
    }

    // ---- the planner -------------------------------------------------------------------------------------------------

    std::vector<Order> PlanWalkOuts(Snapshot const& snapshot, Lane const& lane, Config const& config, UsableFn const& usable)
    {
        std::vector<Order> out;
        uint32 const now = snapshot.NowMs;
        for (WalkOutNeed const& need : snapshot.WalkOuts)
        {
            if (std::find(snapshot.Parties.begin(), snapshot.Parties.end(), need.Party) == snapshot.Parties.end())
                continue;
            Member const* const member = snapshot.FindMember(need.Target);
            if (!member || !member->Bot || !member->Alive || member->Party != need.Party)
                continue;
            // The orders this cast holds: an open one stands; a failed one is given again while the cast leaves time (a
            // stunned refusal once the member moves again), a dead member's not.
            Order const* last = nullptr;
            std::vector<std::pair<float, float>> avoid;
            for (Order const& order : lane.WalkOuts())
                if (order.Target == need.Caster && order.Position.CastId == need.CastId && order.Bot == member->Guid)
                {
                    last = &order;
                    if (IsFailed(order.State))
                        avoid.emplace_back(order.Position.X, order.Position.Y);
                }
            if (last)
            {
                if (!IsFailed(last->State) || last->Why == Reason::Dead || (last->Why == Reason::Stunned && !member->CanMove))
                    continue;
                if (need.RemainingMs < int32(config.LateMs) || last->Attempt + 1 >= config.MaxAttempts)
                    continue;
            }
            std::vector<Member> others;
            for (Member const& other : snapshot.Members)
                if (other.Party == need.Party && other.Alive && other.Guid != member->Guid)
                    others.push_back(other);
            Spot const spot = ChooseWalkOutSpot(need, *member, others, avoid, config, usable);
            if (!spot.Found)
                continue;
            Order order;
            order.Kind = OrderKind::WalkOut;
            order.Bot = member->Guid;
            order.BotName = member->Name;
            order.Party = need.Party;
            order.Target = need.Caster;
            order.TargetEntry = need.CasterEntry;
            order.Spell = need.Spell;
            order.Position.Role = PositionRole::WalkOut;
            order.Position.CastId = need.CastId;
            order.Position.X = spot.X;
            order.Position.Y = spot.Y;
            order.Position.ToleranceYd = config.WalkOutToleranceYd;
            order.Position.DeadlineMs = now + uint32(std::max(need.RemainingMs, 0)) + config.WalkOutGraceMs;
            order.Position.Edge = spot.Edge;
            order.Position.TravelYd = spot.TravelYd;
            order.Position.ClearYd = spot.ClearYd;
            if (last)
            {
                order.Replaces = last->Id;
                order.Attempt = uint8(std::min<uint32>(last->Attempt + 1u, 255));
            }
            out.push_back(std::move(order));
        }
        return out;
    }

    std::vector<Order> PlanStands(Snapshot const& snapshot, Lane const& lane, Config const& config)
    {
        std::vector<Order> out;
        uint32 const now = snapshot.NowMs;
        for (StandNeed const& need : snapshot.Stands)
        {
            if (std::find(snapshot.Parties.begin(), snapshot.Parties.end(), need.Party) == snapshot.Parties.end())
                continue;
            // The living members by their place: the tank the boss is on, the melee (the other tanks with them), the
            // ranged and the healers, each in guid order. Humans hold a place and are not ordered.
            std::vector<Member const*> tank;
            std::vector<Member const*> melee;
            std::vector<Member const*> ranged;
            std::vector<Member const*> healers;
            for (Member const& member : snapshot.Members)
            {
                if (member.Party != need.Party || !member.Alive)
                    continue;
                switch (member.Role)
                {
                    case PositionRole::Tank:
                        (member.Guid == need.BossVictim ? tank : melee).push_back(&member);
                        break;
                    case PositionRole::Melee:  melee.push_back(&member); break;
                    case PositionRole::Healer: healers.push_back(&member); break;
                    default:                   ranged.push_back(&member); break;
                }
            }
            auto byGuid = [](Member const* a, Member const* b) { return a->Guid < b->Guid; };
            std::sort(melee.begin(), melee.end(), byGuid);
            std::sort(ranged.begin(), ranged.end(), byGuid);
            std::sort(healers.begin(), healers.end(), byGuid);

            auto plan = [&](Member const& member, PositionRole role, uint8 slot, uint8 of, float bearing, float radius, float x, float y,
                float tolerance)
            {
                if (!member.Bot)
                    return;
                // A bot walking out (or taking an area away, or into a stack) holds no stand until that order closes.
                if (lane.HoldsMoveOrder(member.Guid))
                    return;
                Order const* newest = nullptr;
                for (Order const& order : lane.Stands())
                    if (order.Bot == member.Guid)
                        newest = &order;
                bool const same = newest && newest->Position.Role == role && newest->Position.Slot == slot && newest->Position.Of == of
                    && newest->Target == need.Boss;
                uint64 replaces = 0;
                uint8 attempt = 0;
                if (same)
                {
                    if (IsOpen(newest->State) || newest->State == OrderState::Landed)
                        return;
                    // A missed or refused stand is given again after StandRetryMs (a dead member's when it lives again); a
                    // cancelled one (a walk-out took the bot off it, or the encounter ended) at once.
                    if (newest->State != OrderState::Cancelled && Diff(now, newest->StateMs) < int64(config.StandRetryMs))
                        return;
                    if (newest->State != OrderState::Cancelled)
                    {
                        replaces = newest->Id;
                        attempt = uint8(std::min<uint32>(newest->Attempt + 1u, 255));
                    }
                }
                float const travel = std::hypot(x - member.X, y - member.Y);
                Order order;
                order.Kind = OrderKind::Stand;
                order.Bot = member.Guid;
                order.BotName = member.Name;
                order.Party = need.Party;
                order.Target = need.Boss;
                order.TargetEntry = need.BossEntry;
                order.Position.Role = role;
                order.Position.X = x;
                order.Position.Y = y;
                order.Position.ToleranceYd = tolerance;
                order.Position.DeadlineMs = StandDeadline(now, travel, member.RunSpeed, config);
                order.Position.Bearing = bearing;
                order.Position.RadiusYd = radius;
                order.Position.Slot = slot;
                order.Position.Of = of;
                order.Position.TravelYd = travel;
                order.Replaces = replaces;
                order.Attempt = attempt;
                out.push_back(std::move(order));
            };

            for (Member const* const member : tank)
            {
                float const radius = TankStandYd(need, *member);
                plan(*member, PositionRole::Tank, 0, 1, need.Bearing, radius, need.NoGoX + std::cos(need.Bearing) * radius,
                    need.NoGoY + std::sin(need.Bearing) * radius, config.TankToleranceYd);
            }
            for (std::size_t i = 0; i < melee.size(); ++i)
            {
                Member const& member = *melee[i];
                float const turn = (float(i % 5) - 2.0f) * config.MeleeSlotTurn;
                float const radius = std::min(std::max(member.MeleeReachYd - 1.0f, 1.5f) * 0.8f, config.MeleeStandYd);
                float const angle = need.BossOrientation + Pi + turn;
                plan(member, PositionRole::Melee, uint8(std::min<std::size_t>(i, 255)), uint8(std::min<std::size_t>(melee.size(), 255)), turn,
                    radius, need.BossX + std::cos(angle) * radius, need.BossY + std::sin(angle) * radius, config.MeleeToleranceYd);
            }
            auto arc = [&](std::vector<Member const*> const& members, PositionRole role, float radius, float half)
            {
                if (radius <= 0.0f)
                    return;
                for (std::size_t i = 0; i < members.size(); ++i)
                {
                    float const offset = members.size() > 1 ? -half + 2.0f * half * float(i) / float(members.size() - 1) : 0.0f;
                    float const bearing = need.Bearing + offset;
                    plan(*members[i], role, uint8(std::min<std::size_t>(i, 255)), uint8(std::min<std::size_t>(members.size(), 255)), bearing,
                        radius, need.NoGoX + std::cos(bearing) * radius, need.NoGoY + std::sin(bearing) * radius, config.RangedToleranceYd);
                }
            };
            arc(ranged, PositionRole::Ranged, need.RangedYd, need.RangedArc);
            arc(healers, PositionRole::Healer, need.HealerYd, need.HealerArc);
        }
        return out;
    }

    std::vector<Order> PlanGathers(Snapshot const& snapshot, Lane const& lane, Config const& config, UsableFn const& usable)
    {
        // The spots of a gather: on the member's side of the place first, then a turn to either side; the edge first, then nearer in.
        constexpr float Turns[] = { 0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.6f, -1.6f };
        constexpr float Shares[] = { 1.0f, 0.5f };
        std::vector<Order> out;
        uint32 const now = snapshot.NowMs;
        for (GatherNeed const& need : snapshot.Gathers)
        {
            if (std::find(snapshot.Parties.begin(), snapshot.Parties.end(), need.Party) == snapshot.Parties.end())
                continue;
            for (Member const& member : snapshot.Members)
            {
                if (member.Party != need.Party || !member.Bot || !member.Alive || !member.CanMove
                    || (member.Role != PositionRole::Ranged && member.Role != PositionRole::Healer) || lane.HoldsMoveOrder(member.Guid))
                    continue;
                float const awayYd = std::hypot(member.X - need.X, member.Y - need.Y);
                float const spotYd = std::max(need.RadiusYd - config.GatherInsetYd, 0.0f);
                if (awayYd <= need.RadiusYd)
                    continue;
                uint32 const walkMs = uint32((awayYd - spotYd) / std::max(member.RunSpeed, 1.0f) * 1000.0f);
                if (need.InMs > walkMs + config.GatherSpareMs)
                    continue;
                // A member asked already walks on; one that refused is asked again a little later.
                bool const asked = std::any_of(lane.Stands().begin(), lane.Stands().end(), [&](Order const& order)
                {
                    return order.Bot == member.Guid && order.Position.Role == PositionRole::Gather && order.Spell == need.Spell
                        && (IsOpen(order.State) || Diff(now, order.StateMs) < int64(config.GatherRetryMs));
                });
                if (asked)
                    continue;
                float const side = std::atan2(member.Y - need.Y, member.X - need.X);
                std::optional<std::pair<float, float>> spot;
                for (float const share : Shares)
                    for (float const turn : Turns)
                        if (!spot)
                        {
                            float const x = need.X + std::cos(side + turn) * spotYd * share;
                            float const y = need.Y + std::sin(side + turn) * spotYd * share;
                            if (usable(member.Guid, x, y))
                                spot = std::pair{ x, y };
                        }
                if (!spot)
                    continue;
                Order order;
                order.Kind = OrderKind::Stand;
                order.Bot = member.Guid;
                order.BotName = member.Name;
                order.Party = need.Party;
                order.Target = need.Boss;
                order.TargetEntry = need.BossEntry;
                order.Spell = need.Spell;
                order.Position.Role = PositionRole::Gather;
                order.Position.X = spot->first;
                order.Position.Y = spot->second;
                order.Position.ToleranceYd = config.GatherToleranceYd;
                order.Position.TravelYd = std::hypot(member.X - spot->first, member.Y - spot->second);
                order.Position.DeadlineMs = now + need.InMs;
                out.push_back(std::move(order));
            }
        }
        return out;
    }

    std::vector<Order> PlanSpreads(Snapshot const& snapshot, Lane const& lane, Config const& config, UsableFn const& usable)
    {
        std::vector<Order> out;
        uint32 const now = snapshot.NowMs;
        for (ObjectGuid const& party : snapshot.Parties)
        {
            std::vector<SpreadNeed const*> spreads;
            std::vector<SpreadNeed const*> stacks;
            for (SpreadNeed const& need : snapshot.Spreads)
                if (need.Party == party)
                    (need.Stack ? stacks : spreads).push_back(&need);
            if (spreads.empty() && stacks.empty())
                continue;

            auto base = [&](SpreadNeed const& need, Member const& member, OrderKind kind)
            {
                Order order;
                order.Kind = kind;
                order.Bot = member.Guid;
                order.BotName = member.Name;
                order.Party = party;
                order.Target = need.Bearer;
                order.TargetEntry = need.AuraCasterEntry;
                order.Spell = need.Spell;
                order.Position.Role = kind == OrderKind::Spread ? PositionRole::Spread : PositionRole::Stack;
                order.Position.CastId = need.CastId;
                order.Position.DeadlineMs = now + uint32(std::max(need.RemainingMs, 0));
                order.Position.AreaSpell = need.AreaSpell;
                order.Position.AreaYd = need.AreaYd;
                return order;
            };

            // Spread: the spots already given stand; the bearers still to place, the least reach first.
            std::vector<std::pair<float, float>> taken;
            std::vector<std::pair<SpreadNeed const*, Order const*>> todo;
            std::vector<ObjectGuid> bearers;
            for (SpreadNeed const* const need : spreads)
            {
                Member const* const member = snapshot.FindMember(need->Bearer);
                if (!member || !member->Alive || member->Party != party)
                    continue;
                bearers.push_back(member->Guid);
                if (!member->Bot)
                {
                    taken.emplace_back(member->X, member->Y);
                    continue;
                }
                Order const* const last = lane.AreaOrderOf(member->Guid, need->Bearer, need->CastId);
                if (last && IsOpen(last->State))
                {
                    taken.emplace_back(last->Position.X, last->Position.Y);
                    continue;
                }
                if (need->Together && (last || !need->HasPlace))
                    continue;
                if (last)
                {
                    // A refusal for the walk or an unanswered order is given again; a stunned one once the bearer moves.
                    if (last->State != OrderState::Refused || last->Why == Reason::Dead || (last->Why == Reason::Stunned && !member->CanMove))
                        continue;
                    if (need->RemainingMs < int32(config.SpreadLateMs) || last->Attempt + 1 >= config.MaxAttempts)
                        continue;
                }
                todo.emplace_back(need, last);
            }
            std::stable_sort(todo.begin(), todo.end(), [&snapshot](auto const& a, auto const& b)
            {
                Member const* const ma = snapshot.FindMember(a.first->Bearer);
                Member const* const mb = snapshot.FindMember(b.first->Bearer);
                float const ra = ma->RunSpeed * float(a.first->RemainingMs);
                float const rb = mb->RunSpeed * float(b.first->RemainingMs);
                if (std::abs(ra - rb) > 1.0f)
                    return ra < rb;
                return a.first->Bearer < b.first->Bearer;
            });
            std::vector<Member> stay;
            for (Member const& member : snapshot.Members)
                if (member.Party == party && member.Alive && std::find(bearers.begin(), bearers.end(), member.Guid) == bearers.end())
                    stay.push_back(member);
            uint8 slot = 0;
            for (auto const& [need, last] : todo)
            {
                Member const& member = *snapshot.FindMember(need->Bearer);
                std::vector<std::pair<float, float>> avoid;
                for (Order const& order : lane.Spreads())
                    if (order.Bot == member.Guid && order.Position.CastId == need->CastId && IsFailed(order.State))
                        avoid.emplace_back(order.Position.X, order.Position.Y);
                Spot spot;
                if (need->Together)
                {
                    spot = { need->PlaceX, need->PlaceY, std::hypot(need->PlaceX - member.X, need->PlaceY - member.Y), 0.0f, false, true };
                    spot.ClearYd = need->AreaYd;
                    for (Member const& other : stay)
                        spot.ClearYd = std::min(spot.ClearYd, std::hypot(spot.X - other.X, spot.Y - other.Y) - need->AreaYd);
                }
                else
                    spot = ChooseSpreadSpot(*need, member, stay, taken, avoid, config, usable);
                if (!spot.Found)
                    continue;
                taken.emplace_back(spot.X, spot.Y);
                Order order = base(*need, member, OrderKind::Spread);
                order.Position.X = spot.X;
                order.Position.Y = spot.Y;
                order.Position.ToleranceYd = need->Together ? config.DropToleranceYd : config.SpreadToleranceYd;
                order.Position.TravelYd = spot.TravelYd;
                order.Position.ClearYd = spot.ClearYd;
                order.Position.Slot = slot++;
                order.Position.Of = uint8(std::min<std::size_t>(bearers.size(), 255));
                if (last)
                {
                    order.Replaces = last->Id;
                    order.Attempt = uint8(std::min<uint32>(last->Attempt + 1u, 255));
                }
                out.push_back(std::move(order));
            }

            // Stack: the bearer holds still and the nearest members that reach it gather on it.
            for (SpreadNeed const* const need : stacks)
            {
                Member const* const bearer = snapshot.FindMember(need->Bearer);
                if (!bearer || !bearer->Alive || bearer->Party != party)
                    continue;
                Order const* const marked = lane.AreaOrderOf(bearer->Guid, bearer->Guid, need->CastId);
                float const pointX = marked ? marked->Position.X : bearer->X;
                float const pointY = marked ? marked->Position.Y : bearer->Y;
                if (bearer->Bot && !marked)
                {
                    Order order = base(*need, *bearer, OrderKind::Stack);
                    order.Position.X = pointX;
                    order.Position.Y = pointY;
                    order.Position.ToleranceYd = config.SpreadToleranceYd;
                    out.push_back(std::move(order));
                }
                // The member orders of this stack so far, and the failed ones no later order replaces.
                std::vector<ObjectGuid> asked;
                std::vector<Order const*> unreplaced;
                for (Order const& order : lane.Stacks())
                    if (order.Target == bearer->Guid && order.Position.CastId == need->CastId && order.Bot != bearer->Guid)
                        asked.push_back(order.Bot);
                for (Order const& order : lane.Stacks())
                {
                    if (order.Target != bearer->Guid || order.Position.CastId != need->CastId || order.Bot == bearer->Guid
                        || order.State != OrderState::Refused)
                        continue;
                    bool replaced = false;
                    for (Order const& later : lane.Stacks())
                        if (later.Replaces == order.Id)
                            replaced = true;
                    if (!replaced)
                        unreplaced.push_back(&order);
                }
                float const tolerance = std::max(need->AreaYd - 1.0f, 1.0f);
                std::vector<std::pair<float, Member const*>> candidates;
                for (Member const& member : snapshot.Members)
                {
                    if (member.Party != party || !member.Alive || !member.Bot || member.Guid == bearer->Guid || member.Role == PositionRole::Tank
                        || std::find(asked.begin(), asked.end(), member.Guid) != asked.end()
                        || std::find(bearers.begin(), bearers.end(), member.Guid) != bearers.end())
                        continue;
                    float const yd = std::hypot(member.X - pointX, member.Y - pointY);
                    float const reach = member.RunSpeed * float(std::max<int32>(need->RemainingMs - int32(config.SpreadReactionMs), 0)) / 1000.0f;
                    if (yd > tolerance + reach)
                        continue;
                    candidates.emplace_back(yd, &member);
                }
                std::stable_sort(candidates.begin(), candidates.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
                auto issue = [&](Member const& member, float yd, Order const* replaces)
                {
                    Order order = base(*need, member, OrderKind::Stack);
                    order.Position.X = pointX;
                    order.Position.Y = pointY;
                    order.Position.ToleranceYd = tolerance;
                    order.Position.TravelYd = yd;
                    if (replaces)
                    {
                        order.Replaces = replaces->Id;
                        order.Attempt = uint8(std::min<uint32>(replaces->Attempt + 1u, 255));
                    }
                    out.push_back(std::move(order));
                };
                std::size_t next = 0;
                if (asked.empty())
                {
                    std::size_t const wanted = config.StackMax ? std::min<std::size_t>(config.StackMax, candidates.size()) : candidates.size();
                    for (; next < wanted; ++next)
                        issue(*candidates[next].second, candidates[next].first, nullptr);
                }
                else if (need->RemainingMs >= int32(config.SpreadLateMs))
                    for (Order const* const failed : unreplaced)
                    {
                        if (next >= candidates.size())
                            break;
                        issue(*candidates[next].second, candidates[next].first, failed);
                        ++next;
                    }
            }
        }
        return out;
    }
}
