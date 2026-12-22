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

#ifndef TRINITY_CREATURE_MELEE_ROLL_H
#define TRINITY_CREATURE_MELEE_ROLL_H

#include <utility>

// The weapon damage a creature rolls per second of swing time, from its level's CreatureAutoAttackDps.
namespace CreatureMeleeRoll
{
    // The average roll. creature_template_difficulty.DamageModifier values are relative to it: a retail swing is
    // CreatureAutoAttackDps x swing time x modifier, so a retail modifier is stored divided by this mean.
    constexpr float MEAN = 1.25f;
    // Retail swings of one creature lie within 2.5% of their average.
    constexpr float SPREAD = 0.025f;

    constexpr std::pair<float, float> GetWeaponDamage(float autoAttackDps)
    {
        return { autoAttackDps * MEAN * (1.0f - SPREAD), autoAttackDps * MEAN * (1.0f + SPREAD) };
    }
}

#endif // TRINITY_CREATURE_MELEE_ROLL_H
