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

#ifndef TRINITYCORE_BOT_ROOT_BREAK_H
#define TRINITYCORE_BOT_ROOT_BREAK_H

#include "Define.h"

/// When a member held by an enemy root ends it with a spell that has a cooldown, on plain values. The party usually breaks a prison
/// in time, so the spell waits until the walk out of the strike has to begin.
namespace BotRootBreak
{
    /// The cast's own delay: the rotation's next step and the end of a running global cooldown.
    constexpr uint32 REACTION_MS = 600;
    /// A strike this near lands before the member has taken a step.
    constexpr int32 TOO_LATE_MS = 300;

    /// Whether the root has to end now for the walk to beat the strike. \a strikeInMs is -1 with no strike coming at the member's
    /// spot, \a walkMs the time its walk to the strike's edge takes, \a rootLeftMs what is left of the root (-1: it has no end).
    inline bool Due(bool held, int32 strikeInMs, uint32 walkMs, int32 rootLeftMs)
    {
        if (!held || strikeInMs < TOO_LATE_MS || strikeInMs > int32(walkMs + REACTION_MS))
            return false;
        return rootLeftMs < 0 || rootLeftMs + int32(walkMs) > strikeInMs;
    }

    /// The freeing spell is another member's: a cast it has just begun comes first.
    constexpr uint32 HELPER_MS = 1000;
    /// Whether the root of a member outside its shelter has to end now: the hazard comes in \a untilHazardMs, the walk to the shelter takes
    /// \a walkMs. While the hazard is \a here every second outside costs health: any root longer than the cast to end it is ended.
    inline bool DueForShelter(bool here, uint32 untilHazardMs, uint32 walkMs, int32 rootLeftMs)
    {
        if (here)
            return rootLeftMs < 0 || rootLeftMs > int32(HELPER_MS + REACTION_MS);
        return Due(true, int32(untilHazardMs), walkMs + HELPER_MS, rootLeftMs);
    }
}

#endif // TRINITYCORE_BOT_ROOT_BREAK_H
