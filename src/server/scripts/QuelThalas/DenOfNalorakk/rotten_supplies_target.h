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

#ifndef DEF_ROTTEN_SUPPLIES_TARGET_H
#define DEF_ROTTEN_SUPPLIES_TARGET_H

#include "Define.h"
#include <optional>

// Whom a Thornclaw Gatherer's Rotten Supplies picks (docs/evidence/i1903gl/rule_fit.txt): the Gatherers of a gather spread
// their throws over the party, and each keeps its own previous victim more often than chance.
namespace RottenSuppliesTarget
{
constexpr uint32 SpreadMs = 15000;          // another Gatherer's throw at a player counts this long
constexpr double RecentVictimWeight = 0.13; // a player another Gatherer threw at within SpreadMs
constexpr double OwnVictimWeight = 2.0;     // the Gatherer's own previous victim

/// The weight of a candidate in the random pick. `sinceOtherMs`: since the last throw of another Gatherer at it, none without one.
constexpr double Weight(bool ownPreviousVictim, std::optional<uint32> sinceOtherMs)
{
    return (ownPreviousVictim ? OwnVictimWeight : 1.0) * (sinceOtherMs && *sinceOtherMs < SpreadMs ? RecentVictimWeight : 1.0);
}
}

#endif // DEF_ROTTEN_SUPPLIES_TARGET_H
