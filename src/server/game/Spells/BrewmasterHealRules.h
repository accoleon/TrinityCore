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

#include <algorithm>
#include <cstddef>
#include <vector>

/// Which of the Brewmaster's hits heal it, and what empties its Stagger pool.
namespace BrewmasterHealRules
{
    struct FlameHit
    {
        bool FireOrNature = false;
        bool MonkSpell = false;         ///< the hit's spell belongs to the monk's spell family; an item's or a rune's does not
        bool PurifiedSpirit = false;    ///< 450820
        bool FuelOnTheFire = false;     ///< 1262159
        double Damage = 0.0;
    };

    /// Vital Flame 1262659
    inline bool VitalFlameHeals(FlameHit const& hit)
    {
        return hit.Damage > 0.0 && hit.FireOrNature && hit.MonkSpell && !hit.PurifiedSpirit && !hit.FuelOnTheFire;
    }

    /// Gift of the Ox 124502: how many Healing Spheres lie at a time, and how near the monk's position a sphere is taken: the
    /// logged Brewmasters' share of spheres taken by a sixth one falls between the replays at 1.0 and 1.25 yards.
    inline constexpr std::size_t MaxHealingSpheres = 5;
    inline constexpr float HealingSphereReach = 1.15f;

    /// How many of the oldest spheres are taken when this many would lie.
    inline constexpr std::size_t SpheresOverLimit(std::size_t spheres)
    {
        return spheres > MaxHealingSpheres ? spheres - MaxHealingSpheres : 0;
    }

    /// Niuzao's Resolve 1241109: the healing ticks each taken sphere has left. All spheres heal on the same ticks.
    class SphereTicks
    {
    public:
        void Add(int ticks) { _left.push_back(ticks); }
        std::size_t Count() const { return _left.size(); }

        void Tick()
        {
            for (int& left : _left)
                --left;
            std::erase_if(_left, [](int left) { return left <= 0; });
        }

    private:
        std::vector<int> _left;
    };

    /// Elixir of Determination 455139: the shield before the monk's versatility and absorb bonuses. It takes its share of what the last
    /// Purifying Brew cleared, however long ago that was, not of the sum of several.
    inline double ElixirOfDeterminationAbsorb(double lastPurified, double sharePct, double maxHealth, double leastPct)
    {
        return std::max(lastPurified * sharePct, maxHealth * leastPct) / 100.0;
    }

    /// Touch of Death 325095: the Stagger pool after a Touch of Death that dealt this damage. The tooltip's 200% of the damage
    /// is less than the logged Brewmasters' pools lose: every damaging Touch of Death leaves them empty, whatever it dealt.
    inline double PoolAfterTouchOfDeath(double pool, double damage)
    {
        return damage > 0.0 ? 0.0 : pool;
    }
}

#endif
