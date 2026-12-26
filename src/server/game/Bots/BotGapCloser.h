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

#ifndef TRINITYCORE_BOT_GAP_CLOSER_H
#define TRINITYCORE_BOT_GAP_CLOSER_H

#include "Define.h"

/// Where a member's gap closer (a charge, a leap, a dash) may end, and how a member that fell into water off the fight's floor gets back.
namespace BotGapCloser
{
    /// The reach of the healer's heals.
    constexpr float HEAL_YD = 40.0f;

    struct Landing
    {
        bool InFight = false;           // a member that is neither the tank nor the healer, in a dungeon fight
        bool Escapes = false;           // it leaves an area or runs to cover: only the water counts
        float HealerYd = -1.0f;         // from the landing to the party's healer; below 0: none alive
        float HealerNowYd = -1.0f;      // ... and from where the member stands
        bool VictimComes = false;       // the victim walks to the tank and would be met away from it
        bool Swims = false;             // a unit at the landing swims
        bool SwimsNow = false;          // the member swims already
    };

    /// Why the gap closer is not pressed; null when it is.
    constexpr char const* Refuses(Landing const& landing)
    {
        if (landing.Swims && !landing.SwimsNow)
            return "landing_water";
        if (!landing.InFight || landing.Escapes)
            return nullptr;
        if (landing.VictimComes)
            return "comes_to_stand";
        // One that is out of reach already may come nearer.
        return landing.HealerYd > HEAL_YD && landing.HealerYd >= landing.HealerNowYd ? "beyond_healer" : nullptr;
    }

    /// The farthest the last dry place lies from a swimmer that goes straight back to it, and the highest it lies above the water.
    constexpr float SWIM_BACK_YD = 15.0f;
    constexpr float CLIMB_YD = 2.0f;
    /// Whether a member that swims where no walk leads to the fight swims back to the last dry place it stood at.
    constexpr bool SwimsBack(bool swims, float placeYd, float placeZ, float waterZ) { return swims && placeYd <= SWIM_BACK_YD && placeZ - waterZ <= CLIMB_YD; }
}

#endif // TRINITYCORE_BOT_GAP_CLOSER_H
