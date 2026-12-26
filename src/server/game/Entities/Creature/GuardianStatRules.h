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

#ifndef TRINITYCORE_GUARDIAN_STAT_RULES_H
#define TRINITYCORE_GUARDIAN_STAT_RULES_H

#include <algorithm>

/// What a player's guardian takes from its owner, on plain values.
namespace GuardianStatRules
{
    // Shares of the owner's attack power (SimulationCraft owner coefficients). The logged swings of the Blood Beast and the Rune Weapon stand to
    // the Risen Ghoul's as these shares times the swing times do.
    constexpr float BLOOD_BEAST_ATTACK_POWER = 3.0f;
    constexpr float RUNE_WEAPON_ATTACK_POWER = 1.0f / 3.0f;
    /// Share of the owner's spell power an Earth Elemental has as attack power (SimulationCraft).
    constexpr float EARTH_ELEMENTAL_SPELL_POWER = 0.25f;
    /// Share of the owner's spell power a Mirror Image has, from its logged Frostbolts 59638 (SimulationCraft has 0.55).
    constexpr float MIRROR_IMAGE_SPELL_POWER = 0.65f;

    // Swing times in milliseconds before haste (SimulationCraft, and the logged gaps at the owner's haste).
    constexpr unsigned int BLOOD_BEAST_SWING = 1000;
    constexpr unsigned int RUNE_WEAPON_SWING = 3500;

    /// The haste percent behind an attack time multiplier.
    inline float HastePct(float attackTimeMultiplier)
    {
        return std::max((1.0f / std::max(attackTimeMultiplier, 0.1f) - 1.0f) * 100.0f, 0.0f);
    }

    /// The mean hit of a guardian whose weapon has no damage of its own.
    inline float SwingDamage(float attackPower, unsigned int swingMs)
    {
        return attackPower / 6.0f * float(swingMs) / 1000.0f;
    }

    /// An Earth Elemental's attack power; \a primalElementalistPct is the talent's percent for a primal one.
    inline float EarthElementalAttackPower(float ownerSpellPower, float primalElementalistPct)
    {
        return ownerSpellPower * EARTH_ELEMENTAL_SPELL_POWER * (1.0f + primalElementalistPct / 100.0f);
    }

    /// The bonus to hit of a player's summon: it has none of its own and hits as its owner does. A logged summon never misses.
    inline float HitBonus(float own, float owner)
    {
        return std::max(own, owner);
    }
}

#endif // TRINITYCORE_GUARDIAN_STAT_RULES_H
