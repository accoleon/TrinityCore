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
#ifndef TRINITYCORE_EXTRA_ATTACK_RULES_H
#define TRINITYCORE_EXTRA_ATTACK_RULES_H

/// The swings SPELL_EFFECT_ADD_EXTRA_ATTACKS grants, kept by target until the attacker's next update that has one granted.
namespace ExtraAttackRules
{
    /// Whether a kept swing is struck: a normal swing in between leaves it kept, so by then its target may be dead, no enemy, or out of reach.
    constexpr bool Lands(bool alive, bool attackable, bool inMeleeRange)
    {
        return alive && attackable && inMeleeRange;
    }
}

#endif // TRINITYCORE_EXTRA_ATTACK_RULES_H
