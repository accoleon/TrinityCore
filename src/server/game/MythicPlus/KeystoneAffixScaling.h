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

#ifndef TRINITY_KEYSTONE_AFFIX_SCALING_H
#define TRINITY_KEYSTONE_AFFIX_SCALING_H

#include "Define.h"

// The health and damage multipliers of the Tyrannical and Fortified keystone affixes, per kind of enemy.
namespace KeystoneAffixScaling
{
    // KeystoneAffix.db2 text. Tyrannical: bosses +25% health, bosses and their minions +15% damage.
    // Fortified: non-boss enemies +20% health, +20% damage. A boss's minion counts as part of the boss: it takes Tyrannical's
    // damage and nothing of Fortified.
    constexpr double TYRANNICAL_HEALTH = 1.25;
    constexpr double TYRANNICAL_DAMAGE = 1.15;
    constexpr double FORTIFIED_HEALTH  = 1.20;
    constexpr double FORTIFIED_DAMAGE  = 1.20;

    enum class EnemyKind : uint8
    {
        Boss,
        BossMinion,
        Other,
        Unaffected  // scales with the keystone level only
    };

    struct Multipliers
    {
        double Health = 1.0;
        double Damage = 1.0;
    };

    constexpr Multipliers Get(EnemyKind kind, bool tyrannical, bool fortified)
    {
        Multipliers result;
        if (tyrannical && kind == EnemyKind::Boss)
            result.Health *= TYRANNICAL_HEALTH;
        if (tyrannical && (kind == EnemyKind::Boss || kind == EnemyKind::BossMinion))
            result.Damage *= TYRANNICAL_DAMAGE;
        if (fortified && kind == EnemyKind::Other)
        {
            result.Health *= FORTIFIED_HEALTH;
            result.Damage *= FORTIFIED_DAMAGE;
        }
        return result;
    }

    // Where a creature's damage on a player comes from, as the core computes it.
    enum class DamageSource : uint8
    {
        SpellPoints,    // an effect's points through Unit::SpellDamageBonusDone (school damage, health leech, their periodic auras)
        Weapon,         // the creature's weapon damage (melee, weapon damage effects)
        Other           // a share of the target's health, an amount a script sets: no damage-done percent is applied
    };

    // Whether a hit takes the caster's damage-done percent auras, Challenger's Might and Xal'atath's Gift among them.
    constexpr bool TakesDamageDone(DamageSource source, bool ignoreCasterModifiers, bool ignoreCasterDamageModifiers)
    {
        switch (source)
        {
            case DamageSource::SpellPoints:
                return !ignoreCasterModifiers && !ignoreCasterDamageModifiers;
            case DamageSource::Weapon:
                return !ignoreCasterDamageModifiers;
            default:
                return false;
        }
    }
}

#endif // TRINITY_KEYSTONE_AFFIX_SCALING_H
