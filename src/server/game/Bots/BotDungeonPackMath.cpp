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

#include "BotDungeonPackMath.h"

namespace BotDungeonPackMath
{
    SegmentPoint NearestOnSegment2D(float ax, float ay, float az, float bx, float by, float bz, float x, float y)
    {
        float const dx = bx - ax;
        float const dy = by - ay;
        float const lenSq = dx * dx + dy * dy;
        float const t = lenSq > 0.0f ? std::clamp(((x - ax) * dx + (y - ay) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
        SegmentPoint point;
        point.X = ax + t * dx;
        point.Y = ay + t * dy;
        point.Z = az + t * (bz - az);
        point.T = t;
        return point;
    }

    float SegmentDistance2D(float ax, float ay, float bx, float by, float x, float y)
    {
        float const dx = bx - ax;
        float const dy = by - ay;
        float const lenSq = dx * dx + dy * dy;
        float const t = lenSq > 0.0f ? std::clamp(((x - ax) * dx + (y - ay) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
        return std::hypot(ax + t * dx - x, ay + t * dy - y);
    }

    bool InRadius2D(float x, float y, float cx, float cy, float radiusSq)
    {
        float const dx = x - cx;
        float const dy = y - cy;
        return dx * dx + dy * dy <= radiusSq;
    }

    float RoamSpotMargin(std::vector<RoamSpot> const& spots, float aggro, float margin, float height, float px, float py, float pz)
    {
        float best = std::numeric_limits<float>::max();
        for (RoamSpot const& spot : spots)
        {
            if (std::fabs(pz - spot.Z) > height)
                continue;
            best = std::min(best, std::hypot(px - spot.X, py - spot.Y) - (aggro + margin + spot.ExtraYd));
        }
        return best;
    }

    size_t CourseStep(size_t i, int& direction, size_t count, bool backAndForth)
    {
        if (!backAndForth)
            return (i + 1) % count;
        if (direction > 0 && i + 1 >= count)
            direction = -1;
        else if (direction < 0 && i == 0)
            direction = 1;
        return direction > 0 ? i + 1 : i - 1;
    }

    PullGate PullGateBeforeNearby(float minHealthPct, float healthPct, uint32 maxEngaged, uint32 engaged, uint32 maxNearby,
        float radius)
    {
        if (minHealthPct > 0.0f && healthPct < minHealthPct)
            return PullGate::Health;
        if (maxEngaged && engaged >= maxEngaged)
            return PullGate::Engaged;
        if (!maxNearby || radius <= 0.0f)
            return PullGate::Open;
        return PullGate::CountNearby;
    }
}
