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

#ifndef TRINITY_FROST_DEATH_KNIGHT_RULES_H
#define TRINITY_FROST_DEATH_KNIGHT_RULES_H

#include "Define.h"
#include <algorithm>

/// Frost Death Knight numbers the client data does not hold.
namespace FrostDeathKnightRules
{
    /// Killing Machine 51128 with one-handed weapons: the percent chance of the \a criticalStrikes th auto attack critical strike since the
    /// last grant. Logged fights fit 30 percent per critical strike (one, two, three and four between grants).
    constexpr float KillingMachineChance(uint32 criticalStrikes)
    {
        return std::min(30.0f * float(criticalStrikes), 100.0f);
    }
}

#endif // TRINITY_FROST_DEATH_KNIGHT_RULES_H
