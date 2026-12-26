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

#ifndef TRINITYCORE_REFRACTION_RULES_H
#define TRINITYCORE_REFRACTION_RULES_H

#include <algorithm>
#include <cmath>

/// The mage's Refractive Images 1309497: a part of every hit is prevented, and the same part of what is left is dealt later
/// by Refraction 1309786.
namespace RefractionRules
{
    /// The ticks that deal the pool, one a second; a new hit starts the count again.
    inline constexpr int Ticks = 8;

    struct Split
    {
        double Prevented = 0.0;
        double Delayed = 0.0;
    };

    inline Split SplitHit(double damage, double pct)
    {
        double const share = std::clamp(pct, 0.0, 100.0) / 100.0;
        double const prevented = std::max(damage, 0.0) * share;
        return { prevented, (std::max(damage, 0.0) - prevented) * share };
    }

    /// Rounded up, so that the last tick empties the pool.
    inline double TickOf(double pool)
    {
        return std::ceil(std::max(pool, 0.0) / Ticks);
    }
}

#endif
