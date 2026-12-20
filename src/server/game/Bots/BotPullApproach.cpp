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

#include "BotPullApproach.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float TwoPi = 6.28318530718f;
    constexpr float RimStep = TwoPi / 12.0f;    // 30 degrees
    constexpr float AheadMin = 0.17f;           // the next rim point lies at least 10 degrees ahead
    constexpr float GrazeYd = 0.25f;            // a segment that grazes a rim by this much needs no way round
    /// A plan whose walk is longer than this many times the straight walk (plus a margin) is no way round.
    constexpr float MaxStretch = 3.0f;
    constexpr float StretchMarginYd = 20.0f;

    float Wrap(float angle)
    {
        angle = std::fmod(angle, TwoPi);
        return angle < 0.0f ? angle + TwoPi : angle;
    }

    float Dist(BotPullApproach::Point a, BotPullApproach::Point b)
    {
        return std::hypot(a.first - b.first, a.second - b.second);
    }

    bool Inside(BotPullApproach::Threat const& threat, BotPullApproach::Point p)
    {
        return std::hypot(p.first - threat.X, p.second - threat.Y) < threat.Radius;
    }

    /// The next rim point round \a threat from \a from toward \a to on side \a sign (+1 counter-clockwise).
    BotPullApproach::Point RimPoint(BotPullApproach::Threat const& threat, BotPullApproach::Point from, BotPullApproach::Point to, float sign)
    {
        float const fromAngle = std::atan2(from.second - threat.Y, from.first - threat.X);
        float const toAngle = std::atan2(to.second - threat.Y, to.first - threat.X);
        float const span = sign > 0.0f ? Wrap(toAngle - fromAngle) : Wrap(fromAngle - toAngle);
        float const ahead = fromAngle + sign * AheadMin;
        float next = sign > 0.0f ? std::ceil(ahead / RimStep) * RimStep : std::floor(ahead / RimStep) * RimStep;
        float const travel = sign > 0.0f ? Wrap(next - fromAngle) : Wrap(fromAngle - next);
        if (travel > span)
            next = toAngle;
        float const ring = threat.Radius / std::cos(RimStep / 2.0f) + 1.0f;
        return { threat.X + std::cos(next) * ring, threat.Y + std::sin(next) * ring };
    }

    /// The side round \a threat that turns the least from \a from to \a to.
    float ShorterSide(BotPullApproach::Threat const& threat, BotPullApproach::Point from, BotPullApproach::Point to)
    {
        float const fromAngle = std::atan2(from.second - threat.Y, from.first - threat.X);
        float const toAngle = std::atan2(to.second - threat.Y, to.first - threat.X);
        return std::remainder(toAngle - fromAngle, TwoPi) < 0.0f ? -1.0f : 1.0f;
    }
}

namespace BotPullApproach
{
    int32 FirstOnSegment(Point from, Point to, std::vector<Threat> const& threats, float* along)
    {
        float const dx = to.first - from.first;
        float const dy = to.second - from.second;
        float const lengthSq = dx * dx + dy * dy;
        int32 best = -1;
        float bestAlong = 0.0f;
        for (std::size_t i = 0; i < threats.size(); ++i)
        {
            Threat const& threat = threats[i];
            if (Inside(threat, from))
                continue;
            float t = lengthSq > 0.0f ? ((threat.X - from.first) * dx + (threat.Y - from.second) * dy) / lengthSq : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            float const nearX = from.first + t * dx;
            float const nearY = from.second + t * dy;
            if (std::hypot(nearX - threat.X, nearY - threat.Y) >= threat.Radius - GrazeYd)
                continue;
            float const at = t * std::sqrt(lengthSq);
            if (best < 0 || at < bestAlong)
            {
                best = int32(i);
                bestAlong = at;
            }
        }
        if (along)
            *along = bestAlong;
        return best;
    }

    std::vector<Plan> Plans(Point from, Point to, std::vector<Threat> const& threats, uint32 maxWaypoints)
    {
        std::vector<Plan> out;
        int32 const first = FirstOnSegment(from, to, threats);
        if (first < 0)
        {
            Plan straight;
            straight.Length = Dist(from, to);
            out.push_back(straight);
            return out;
        }

        float const direct = Dist(from, to);
        for (float const side : { 1.0f, -1.0f })
        {
            Plan plan;
            plan.Side = int32(side);
            Point cur = from;
            for (uint32 guard = 0;; ++guard)
            {
                int32 const k = FirstOnSegment(cur, to, threats);
                if (k < 0)
                    break;
                if (guard >= maxWaypoints || Inside(threats[k], to))
                {
                    plan.Blocked = true;
                    plan.Blocker = k;
                    break;
                }
                float const sign = plan.Waypoints.empty() ? side : ShorterSide(threats[k], cur, to);
                Point const w = RimPoint(threats[k], cur, to, sign);
                auto const holder = std::find_if(threats.begin(), threats.end(), [&w](Threat const& t) { return Inside(t, w); });
                if (holder != threats.end())
                {
                    plan.Blocked = true;
                    plan.Blocker = int32(holder - threats.begin());
                    break;
                }
                plan.Length += Dist(cur, w);
                plan.Waypoints.push_back(w);
                cur = w;
            }
            plan.Length += Dist(cur, to);
            if (!plan.Blocked && plan.Length > direct * MaxStretch + StretchMarginYd)
            {
                plan.Blocked = true;
                plan.Blocker = first;
            }
            out.push_back(std::move(plan));
        }
        std::stable_sort(out.begin(), out.end(), [](Plan const& a, Plan const& b)
        {
            if (a.Blocked != b.Blocked)
                return !a.Blocked;
            return a.Length < b.Length;
        });
        return out;
    }

    std::vector<uint32> GatherOrder(Point from, std::vector<Stop> const& stops)
    {
        std::vector<uint32> order;
        std::vector<bool> taken(stops.size(), false);
        Point cur = from;
        while (order.size() < stops.size())
        {
            int64 best = -1;
            float bestYd = 0.0f;
            for (std::size_t i = 0; i < stops.size(); ++i)
            {
                if (taken[i])
                    continue;
                float const yd = Dist(cur, { stops[i].X, stops[i].Y });
                if (best < 0 || stops[i].Group < stops[best].Group || (stops[i].Group == stops[best].Group && yd < bestYd))
                {
                    best = int64(i);
                    bestYd = yd;
                }
            }
            taken[best] = true;
            order.push_back(uint32(best));
            cur = { stops[best].X, stops[best].Y };
        }
        return order;
    }

    std::vector<std::vector<uint32>> GatherPacks(Point from, std::vector<Stop> const& stops, float linkYd)
    {
        // Union of the stops of one group within linkYd of each other or sharing a link.
        std::vector<uint32> root(stops.size());
        for (std::size_t i = 0; i < stops.size(); ++i)
            root[i] = uint32(i);
        auto find = [&](uint32 i)
        {
            while (root[i] != i)
                i = root[i] = root[root[i]];
            return i;
        };
        for (std::size_t i = 0; i < stops.size(); ++i)
            for (std::size_t j = i + 1; j < stops.size(); ++j)
                if (stops[i].Group == stops[j].Group && ((stops[i].Link && stops[i].Link == stops[j].Link)
                    || Dist({ stops[i].X, stops[i].Y }, { stops[j].X, stops[j].Y }) <= linkYd))
                    root[find(uint32(i))] = find(uint32(j));
        std::vector<std::vector<uint32>> packs;
        std::vector<int32> packOf(stops.size(), -1);
        for (std::size_t i = 0; i < stops.size(); ++i)
        {
            uint32 const r = find(uint32(i));
            if (packOf[r] < 0)
            {
                packOf[r] = int32(packs.size());
                packs.emplace_back();
            }
            packs[packOf[r]].push_back(uint32(i));
        }
        std::vector<std::vector<uint32>> order;
        std::vector<bool> taken(packs.size(), false);
        Point cur = from;
        while (order.size() < packs.size())
        {
            int64 best = -1;
            float bestYd = 0.0f;
            uint32 bestGroup = 0;
            for (std::size_t p = 0; p < packs.size(); ++p)
            {
                if (taken[p])
                    continue;
                uint32 const group = stops[packs[p].front()].Group;
                float yd = -1.0f;
                for (uint32 const i : packs[p])
                {
                    float const d = Dist(cur, { stops[i].X, stops[i].Y });
                    if (yd < 0.0f || d < yd)
                        yd = d;
                }
                if (best < 0 || group < bestGroup || (group == bestGroup && yd < bestYd))
                {
                    best = int64(p);
                    bestYd = yd;
                    bestGroup = group;
                }
            }
            taken[best] = true;
            std::vector<Stop> members;
            for (uint32 const i : packs[best])
                members.push_back({ stops[i].X, stops[i].Y, 0, 0 });
            std::vector<uint32> pack;
            for (uint32 const k : GatherOrder(cur, members))
                pack.push_back(packs[best][k]);
            cur = { stops[pack.front()].X, stops[pack.front()].Y };
            order.push_back(std::move(pack));
        }
        return order;
    }

    int32 FirstOnWalk(Point from, std::vector<Point> const& points, std::vector<Threat> const& threats)
    {
        Point cur = from;
        for (Point const& p : points)
        {
            if (int32 const k = FirstOnSegment(cur, p, threats); k >= 0)
                return k;
            cur = p;
        }
        return -1;
    }
}
