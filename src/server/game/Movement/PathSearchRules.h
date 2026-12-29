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

#ifndef TRINITYCORE_PATH_SEARCH_RULES_H
#define TRINITYCORE_PATH_SEARCH_RULES_H

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <unordered_set>
#include <vector>

/// When a path search is not run because its answer is known, on plain values so it is tested offline (`PathGenerator`).
namespace PathSearchRules
{
    struct Spot
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

    /// A polygon's bounds seen from above.
    struct Box
    {
        float MinX = 0.0f;
        float MinY = 0.0f;
        float MaxX = 0.0f;
        float MaxY = 0.0f;
    };

    inline float YardsTo(Box const& box, Spot at)
    {
        return std::hypot(std::max({ box.MinX - at.X, at.X - box.MaxX, 0.0f }), std::max({ box.MinY - at.Y, at.Y - box.MaxY, 0.0f }));
    }

    /// No way from \a from to \a to through \a box is shorter than this.
    inline float LeastWayYd(Box const& box, Spot from, Spot to)
    {
        return YardsTo(box, from) + YardsTo(box, to);
    }

    /// A part of an older corridor: \a Count polygons from \a First on, none when \a Count is 0.
    struct Kept
    {
        std::size_t First = 0;
        std::size_t Count = 0;
    };

    /// The part of an older corridor that leads from \a start to \a end. None when one of them is not on it, or the end lies before the start.
    template <typename Poly>
    constexpr Kept KeptCorridor(std::span<Poly const> corridor, Poly start, Poly end)
    {
        auto const from = std::find(corridor.begin(), corridor.end(), start);
        auto const to = std::find(from, corridor.end(), end);
        if (to == corridor.end())
            return {};
        return { std::size_t(from - corridor.begin()), std::size_t(to - from) + 1 };
    }

    /// Whether a second search, which differs from the first only in what it does with liquid polygons, can answer otherwise: the first
    /// one asked about a liquid polygon, or it kept a part of an older corridor.
    constexpr bool LiquidSearchDiffers(bool liquidMet, bool fromNothing)
    {
        return liquidMet || !fromNothing;
    }

    /// Whether the search without the closed doors' cost can reach an end the search with it did not. The cost closes no way, so a
    /// search that stopped short with nodes to spare has seen every polygon the start is joined to.
    constexpr bool PlainSearchDiffers(bool failed, bool partial, bool outOfNodes)
    {
        return failed || (partial && outOfNodes);
    }

    enum class Reach : unsigned char
    {
        Yes,
        No,
        Unknown,    // more than the budget's polygons
    };

    /// Whether a way of at most \a maxYd can lead from \a start to \a end: the polygons joined to \a start that such a way can touch.
    /// \a boxOf gives a polygon's Box, \a eachNext calls its second argument with every polygon the first one leads to.
    template <typename Ref, typename BoxOf, typename EachNext>
    Reach ReachesWithin(Ref start, Ref end, Spot from, Spot to, float maxYd, std::size_t maxPolys, BoxOf&& boxOf, EachNext&& eachNext)
    {
        if (start == end)
            return Reach::Yes;
        std::unordered_set<Ref> seen{ start };
        std::vector<Ref> open{ start };
        for (std::size_t i = 0; i < open.size(); ++i)
        {
            Ref const at = open[i];     // a copy: the vector grows below
            eachNext(at, [&](Ref next)
            {
                if (seen.insert(next).second && (next == end || LeastWayYd(boxOf(next), from, to) <= maxYd))
                    open.push_back(next);
            });
            if (seen.contains(end))
                return Reach::Yes;
            if (open.size() > maxPolys)
                return Reach::Unknown;
        }
        return Reach::No;
    }

    /// The polygons joined to \a start by ways that go no farther than \a maxYd from \a from; none when there are more than \a maxPolys.
    /// No way of at most \a maxYd leads to a polygon outside them.
    template <typename Ref, typename BoxOf, typename EachNext>
    std::unordered_set<Ref> JoinedWithin(Ref start, Spot from, float maxYd, std::size_t maxPolys, BoxOf&& boxOf, EachNext&& eachNext)
    {
        std::unordered_set<Ref> joined{ start };
        std::vector<Ref> open{ start };
        for (std::size_t i = 0; i < open.size(); ++i)
        {
            Ref const at = open[i];     // a copy: the vector grows below
            eachNext(at, [&](Ref next)
            {
                if (!joined.contains(next) && YardsTo(boxOf(next), from) <= maxYd)
                {
                    joined.insert(next);
                    open.push_back(next);
                }
            });
            if (open.size() > maxPolys)
                return {};
        }
        return joined;
    }

    /// Whether \a start is joined to \a end, asked from \a end: No when \a end lies on a part of at most \a maxPolys polygons without \a start.
    /// \a whole answers whether everything that leads to a polygon is known (no tile beside it is missing, no one-way link lands on it).
    template <typename Ref, typename Whole, typename EachNext>
    Reach JoinedFromEnd(Ref start, Ref end, std::size_t maxPolys, Whole&& whole, EachNext&& eachNext)
    {
        if (start == end)
            return Reach::Yes;
        std::unordered_set<Ref> seen{ end };
        std::vector<Ref> open{ end };
        for (std::size_t i = 0; i < open.size(); ++i)
        {
            Ref const at = open[i];
            if (!whole(at))
                return Reach::Unknown;
            eachNext(at, [&](Ref next)
            {
                if (seen.insert(next).second)
                    open.push_back(next);
            });
            if (seen.contains(start))
                return Reach::Yes;
            if (open.size() > maxPolys)
                return Reach::Unknown;
        }
        return Reach::No;
    }

    /// Whether a body at (\a x, \a y, \a z) whose own point reads no floor stands over a crack narrower than itself: a point
    /// \a aroundYd away in any of eight bearings reads a floor (\a floorAt(x, y)) within \a dropYd of its feet and above
    /// \a above (the surface of the liquid under it: a bed holds nobody up).
    template <typename FloorAt>
    bool StandsOverCrack(float x, float y, float z, float aroundYd, float dropYd, float above, FloorAt&& floorAt)
    {
        for (int i = 0; i < 8; ++i)
        {
            float const bearing = float(i) * 0.78539816f;
            float const floor = floorAt(x + std::cos(bearing) * aroundYd, y + std::sin(bearing) * aroundYd);
            if (floor > above && std::fabs(floor - z) <= dropYd)
                return true;
        }
        return false;
    }

    /// The floor a body carries over a crack at (\a x, \a y) narrower than itself: the higher of two floors (\a floorAt(x, y))
    /// at opposite points \a aroundYd away, both within \a stepYd of \a z. NaN at the edge of a drop, where no floor lies opposite.
    template <typename FloorAt>
    float FloorAcrossCrack(float x, float y, float z, float aroundYd, float stepYd, FloorAt&& floorAt)
    {
        for (int i = 0; i < 4; ++i)
        {
            float const bearing = float(i) * 0.78539816f;
            float const dx = std::cos(bearing) * aroundYd, dy = std::sin(bearing) * aroundYd;
            float const one = floorAt(x + dx, y + dy);
            if (!(std::fabs(one - z) <= stepYd))
                continue;
            float const other = floorAt(x - dx, y - dy);
            if (std::fabs(other - z) <= stepYd)
                return std::max(one, other);
        }
        return std::numeric_limits<float>::quiet_NaN();
    }

    /// How far from the middle of a crack the floors beside it are read.
    inline constexpr float CRACK_REACH_YD = 0.6f;
}

#endif // TRINITYCORE_PATH_SEARCH_RULES_H
