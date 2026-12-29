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

#ifndef TRINITYCORE_BOT_SLOW_GROUND_H
#define TRINITYCORE_BOT_SLOW_GROUND_H

#include "Define.h"
#include <vector>

class Player;

namespace BotHazard
{
    /// An areatrigger of a `ground_hold` row whose area slows: a member whose centre is within Radius of (X, Y) runs at RunShare of its speed.
    struct SlowArea
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        uint32 AuraSpellId = 0;
        float RunShare = 1.0f;
    };
    /// Those that reach within \a radius of \a bot.
    std::vector<SlowArea> SlowingGround(Player const* bot, float radius);
}

#endif
