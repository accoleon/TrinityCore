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

#ifndef TRINITYCORE_BOT_PULL_TYPES_H
#define TRINITYCORE_BOT_PULL_TYPES_H

#include "Define.h"
#include <utility>

/// The plain types of a pull's way that a run and an order keep.
namespace BotPullApproach
{
    using Point = std::pair<float, float>;

    /// A waypoint of a planned walk, with its floor height.
    struct WalkPoint
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    /// For how long creatures the logs leave alone close every way of the puller. The time runs on from leg to leg and from pull to pull: each
    /// leg is given up before the wait for them is over. A way that is open for `OPEN_MS` ends it.
    struct ClosedFor
    {
        static constexpr uint32 OPEN_MS = 12000;
        uint32 SinceMs = 0;
        uint32 SeenMs = 0;

        /// Closed at \a now, too: the time so far.
        uint32 Seen(uint32 now)
        {
            if (!SinceMs || now - SeenMs > OPEN_MS)
                SinceMs = now ? now : 1;
            SeenMs = now;
            return now - SinceMs;
        }
    };

    /// A place where the way leads off an edge down to a lower floor: from the edge to the landing, never back up.
    struct Drop
    {
        WalkPoint From;
        WalkPoint To;
    };
}

#endif
