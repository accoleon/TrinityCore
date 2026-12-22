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

#ifndef DEF_ENEMY_RECAST_H
#define DEF_ENEMY_RECAST_H

#include "Define.h"

// When an enemy that casts one spell over and over looks for its next cast: every 1214 ms from the begin of its last one. In the Mythic+
// logs a 2.5 s cast that ends is followed by the next 3.64 s after its begin, and a kicked one by the next 6.07, 7.28 or 8.50 s after its
// begin, the first of these times past the end of the school lockout.
namespace DenOfNalorakkRecast
{
constexpr uint32 STEP_MS = 1214;

/// The first time to look after \a nowMs, for a cast begun at \a beginMs.
constexpr uint32 NextTry(uint32 beginMs, uint32 nowMs)
{
    return beginMs + ((nowMs - beginMs) / STEP_MS + 1) * STEP_MS;
}
}

#endif // DEF_ENEMY_RECAST_H
