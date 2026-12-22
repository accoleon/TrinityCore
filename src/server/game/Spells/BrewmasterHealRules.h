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

#ifndef TRINITYCORE_BREWMASTER_HEAL_RULES_H
#define TRINITYCORE_BREWMASTER_HEAL_RULES_H

/// Which of the Brewmaster's hits heal it, and what empties its Stagger pool.
namespace BrewmasterHealRules
{
    struct FlameHit
    {
        bool FireOrNature = false;
        bool MonkSpell = false;         ///< the hit's spell belongs to the monk's spell family; an item's or a rune's does not
        bool PurifiedSpirit = false;    ///< 450820
        double Damage = 0.0;
    };

    /// Vital Flame 1262659
    inline bool VitalFlameHeals(FlameHit const& hit)
    {
        return hit.Damage > 0.0 && hit.FireOrNature && hit.MonkSpell && !hit.PurifiedSpirit;
    }

    /// Touch of Death 325095: the Stagger pool after a Touch of Death that dealt this damage. The tooltip's 200% of the damage
    /// is less than the logged Brewmasters' pools lose: every damaging Touch of Death leaves them empty, whatever it dealt.
    inline double PoolAfterTouchOfDeath(double pool, double damage)
    {
        return damage > 0.0 ? 0.0 : pool;
    }
}

#endif
