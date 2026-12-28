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

#ifndef TRINITYCORE_BOT_TRAVEL_MGR_INTERNAL_H
#define TRINITYCORE_BOT_TRAVEL_MGR_INTERNAL_H

#include "Define.h"
#include <cmath>

/// What the sources of `BotTravelMgr` share.
namespace BotTravelDetail
{
    /// Fallback run speed (yd/s) when the bot's own speed is unusable (rooted,
    /// deeply slowed). The core's own player base run speed is 7 yd/s.
    constexpr float MIN_RUN_SPEED = 0.5f;

    /// Level from which a mount is reachable (Apprentice Riding).
    constexpr uint8 MOUNT_MIN_LEVEL = 10;
    constexpr uint32 SKYRIDING_BASICS_SPELL = 376777;
    // A flight leg that ends farther than this (2D) from its target was cut short, not flown (TryFlyTo).
    constexpr float FLIGHT_CUT_SHORT_YD = 20.0f;

    /// Horizontal distance between two points (the height of a taxi node's
    /// position is not what makes it the node next to the bot, and a node's Z can
    /// differ from the terrain the destination was sampled at).
    inline float Dist2D(float ax, float ay, float bx, float by)
    {
        float const dx = ax - bx;
        float const dy = ay - by;
        return std::sqrt(dx * dx + dy * dy);
    }
}

#endif // TRINITYCORE_BOT_TRAVEL_MGR_INTERNAL_H
