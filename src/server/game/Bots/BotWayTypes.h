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

#ifndef TRINITYCORE_BOT_WAY_TYPES_H
#define TRINITYCORE_BOT_WAY_TYPES_H

#include "Define.h"
#include <cmath>

/// How long a way has been shut, as a member and a run keep it.
namespace BotWayRules
{
    /// How long a member far from its tank has had no way to it past the creatures nobody has pulled: they stand, and the party comes no nearer
    /// before it is whole, so waiting longer changes nothing. A gap in the notes or a walk away from the place starts it again.
    struct ShutClock
    {
        static constexpr uint32 GAP_MS = 5000;
        static constexpr float MOVED_YD = 20.0f;
        static constexpr uint32 STRANDED_MS = 30000;
        uint32 SinceMs = 0;
        uint32 SeenMs = 0;
        float X = 0.0f, Y = 0.0f;

        /// How long the member has stood shut off at \a now; 0 when it no longer does.
        uint32 ForMs(uint32 now) const { return SinceMs && now - SeenMs <= GAP_MS ? now - SinceMs : 0; }

        /// Noted at \a now where the member stands; true once it has been shut off for `STRANDED_MS`.
        bool Note(uint32 now, float x, float y)
        {
            now = now ? now : 1;
            if (!SinceMs || now - SeenMs > GAP_MS || std::hypot(x - X, y - Y) > MOVED_YD)
            {
                SinceMs = now;
                X = x;
                Y = y;
            }
            SeenMs = now;
            return now - SinceMs >= STRANDED_MS;
        }
    };
}

#endif
