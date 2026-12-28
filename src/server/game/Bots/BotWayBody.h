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

#ifndef TRINITYCORE_BOT_WAY_BODY_H
#define TRINITYCORE_BOT_WAY_BODY_H

#include "BotPatrolRules.h"
#include "Define.h"
#include <algorithm>
#include <vector>

/// A body the way keeps clear of, as a run keeps it.
namespace BotWayRules
{
    using Track = std::vector<BotPatrolRules::TrackPoint>;

    /// The yards every walk of the bots keeps beyond the aggro radius of a standing creature and of a patrol (its place at a time is an
    /// estimate): what the walk strays from its line and the creature steps.
    constexpr float MARGIN_YD = 2.0f;

    constexpr float PATROL_MARGIN_YD = 3.0f;

    /// The yards past a creature's own reach that no margin taken off a radius goes below.
    constexpr float PASSED_YD = 0.5f;

    /// A creature nobody has pulled: its aggro radius with the margin and its walk from now on (one point when it stands).
    struct Body
    {
        uint64 Id = 0;
        float Radius = 0.0f;
        Track Places;
        float KeepYd = 0.0f;                    // the puller keeps this far from it (its radius at least)
        bool Unplanned = false;                 // on no pull of a route with a corridor
        bool Kept = false;                      // the corridor's table names the yards kept from it
        float ReachYd = 0.0f;                   // its aggro radius alone: no walk is led nearer, whatever is taken off the margins

        bool Walks() const { return Places.size() > 1; }
        /// `Radius` with \a lessYd taken off, `PASSED_YD` past the creature's own reach at least.
        float Less(float lessYd) const { return std::max(Radius - lessYd, std::min(Radius, ReachYd > 0.0f ? ReachYd + PASSED_YD : 0.0f)); }
        float Margin() const { return Walks() ? PATROL_MARGIN_YD : MARGIN_YD; }
    };
}

#endif
