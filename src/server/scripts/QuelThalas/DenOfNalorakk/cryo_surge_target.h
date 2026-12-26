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

#ifndef DEF_CRYO_SURGE_TARGET_H
#define DEF_CRYO_SURGE_TARGET_H

#include "Define.h"
#include <optional>

// Whom a Glacial Revenant's Cryo Surge picks and whom its bursts strike: the Revenants of a gather go round the party, one
// member after the other, and a burst strikes a player by its centre.
namespace CryoSurgeTarget
{
constexpr float RadiusYd = 4.0f;            // from the bearer to a player's centre, the combat reach not added
constexpr uint32 SpreadMs = 12000;          // another Revenant's pick counts in full this long
constexpr uint32 FadeMs = 25000;            // ... and in part this long
constexpr double RecentVictimWeight = 0.08; // a player another Revenant picked within SpreadMs
constexpr double FadingVictimWeight = 0.3;  // ... within FadeMs
constexpr double OwnVictimWeight = 0.1;     // the Revenant's own previous victim

constexpr bool Strikes(float centreYd) { return centreYd <= RadiusYd; }

/// The weight of a candidate in the random pick. `sinceOtherMs`: since the last pick of it by another Revenant, none without one.
constexpr double Weight(bool ownPreviousVictim, std::optional<uint32> sinceOtherMs)
{
    double const other = !sinceOtherMs || *sinceOtherMs >= FadeMs ? 1.0 : *sinceOtherMs < SpreadMs ? RecentVictimWeight : FadingVictimWeight;
    return ownPreviousVictim && other > OwnVictimWeight ? OwnVictimWeight : other;
}
}

#endif // DEF_CRYO_SURGE_TARGET_H
