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

#ifndef TRINITYCORE_FLURRY_STRIKE_RULES_H
#define TRINITYCORE_FLURRY_STRIKE_RULES_H

#include "Define.h"
#include "Duration.h"

/// What a Brewmaster's Flurry Charges become when Keg Smash launches them, as the logged Brewmasters' do: a strike on the target
/// for every second charge and a wave around it for every charge.
namespace FlurryStrikeRules
{
    inline constexpr int32 Strikes(int32 charges) { return charges / 2; }
    inline constexpr Milliseconds StrikeDelay(int32 index) { return Milliseconds(400 + 300 * index); }
    inline constexpr Milliseconds WaveDelay(int32 index) { return Milliseconds(550 + 150 * index); }
}

#endif
