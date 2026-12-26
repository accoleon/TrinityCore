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

#ifndef TRINITY_CREATURE_MELEE_PLACE_H
#define TRINITY_CREATURE_MELEE_PLACE_H

#include "Define.h"

// How creatures that fight one victim in melee swing and stand.
namespace CreatureMeleePlace
{
    // A swing whose victim is out of reach is tried again after this. A creature that nobody controls waits half a second,
    // so each one that lost its victim's reach falls behind the others by whole steps.
    constexpr uint32 SWING_RETRY_MS = 100;
    constexpr uint32 CREATURE_SWING_RETRY_MS = 500;
    constexpr uint32 SwingRetryMs(bool ownCreature) { return ownCreature ? CREATURE_SWING_RETRY_MS : SWING_RETRY_MS; }

    // A creature that stands in reach of its victim looks this often for another attacker of the same victim beside it.
    constexpr uint32 LOOK_MS = 1000;
    // With one this near it steps apart at the first chance, with one this far at the second.
    constexpr float ON_TOP_YD = 0.5f;
    constexpr float BESIDE_YD = 1.5f;
    constexpr float ON_TOP_CHANCE_PCT = 33.0f;
    constexpr float BESIDE_CHANCE_PCT = 11.0f;
    // It walks this far round the victim, to either side, and keeps its distance.
    constexpr float STEP_RADIANS = 0.52f;
    // A way longer than this many times the straight one leads round something: it stays.
    constexpr float WAY_FACTOR = 1.5f;

    constexpr float StepChancePct(float nearestYd)
    {
        return nearestYd < ON_TOP_YD ? ON_TOP_CHANCE_PCT : nearestYd < BESIDE_YD ? BESIDE_CHANCE_PCT : 0.0f;
    }
}

#endif // TRINITY_CREATURE_MELEE_PLACE_H
