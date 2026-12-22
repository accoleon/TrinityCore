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

#ifndef TRINITYCORE_BOT_FLOOR_H
#define TRINITYCORE_BOT_FLOOR_H

#include "Define.h"

class Player;

/// The navmesh side of `BotFloorRules`: the one test every layer that moves a bot by small steps asks for the spot it picked
/// (the tank's stand and ground steps, the hazard escape, the spacing steps, the kick's step-in, a leap's landing).
namespace BotFloor
{
    /// Why \a bot may not step to (\a x, \a y, \a z) (`BotFloorRules::StepName`), or null when it may. Judged on instance maps
    /// with a navmesh; anywhere else every step is allowed.
    TC_GAME_API char const* StepRefused(Player* bot, float x, float y, float z);

    /// The navmesh part under a position: none within reach, a closed one or an open one.
    enum class Ground { None, Closed, Open };
    TC_GAME_API Ground GroundAt(Player* bot, float x, float y, float z);
    /// Whether the two positions stand on one part, asked for a start on a closed part.
    TC_GAME_API bool SamePart(Player* bot, float ax, float ay, float az, float bx, float by, float bz);
}

#endif // TRINITYCORE_BOT_FLOOR_H
