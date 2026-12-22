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

#ifndef TRINITYCORE_CREATURE_MISS_CHANCE_H
#define TRINITYCORE_CREATURE_MISS_CHANCE_H

#include <algorithm>
#include <cstdint>

/// The base chance, in percent, that a melee or ranged attack of a creature no player controls misses a player:
/// 3 at the player's level or below, 1.5 less for each level the creature is above it.
inline float GetCreatureMissChance(int32_t levelsAboveVictim)
{
    return std::max(3.0f - 1.5f * std::max(levelsAboveVictim, 0), 0.0f);
}

#endif
