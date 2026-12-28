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

#ifndef TRINITYCORE_STAGGER_RULES_H
#define TRINITYCORE_STAGGER_RULES_H

#include <algorithm>
#include <cstdint>
#include <deque>
#include <utility>

/// The share of a hit the Brewmaster's Stagger 115069 delays.
namespace StaggerRules
{
    /// Zen State 1241136: the Stagger rating rises by this much times the missing share of health. The client data
    /// holds only the tooltip's 15%, the gain in the staggered share at almost no health.
    inline constexpr double ZenStateRatingPerMissingHealth = 0.8;

    /// What an Ox Stance charge multiplies the Stagger rating by; the client data names no amount, SimulationCraft holds this one.
    inline constexpr double OxStanceRating = 1.4;

    struct Hit
    {
        double Agility = 0.0;
        double RatingPct = 0.0;          ///< 115069 EFFECT_0, with Shuffle's and High Tolerance's modifiers of it
        double ArmorConstant = 0.0;      ///< the attacker's
        bool ZenState = false;
        bool OxStance = false;          ///< a charge of Ox Stance 455071 is spent on this hit
        double MissingHealth = 0.0;      ///< 0..1
        bool ReducedByArmor = true;
        double UnarmoredPct = 100.0;     ///< 115069 EFFECT_4: magic, and physical damage that ignores armor
    };

    /// 0..0.99
    inline double Share(Hit const& hit)
    {
        double rating = hit.Agility * hit.RatingPct / 100.0;
        if (hit.ZenState)
            rating *= 1.0 + ZenStateRatingPerMissingHealth * std::clamp(hit.MissingHealth, 0.0, 1.0);
        if (hit.OxStance)
            rating *= OxStanceRating;
        if (rating <= 0.0)
            return 0.0;

        double share = rating / (rating + std::max(hit.ArmorConstant, 0.0));
        if (!hit.ReducedByArmor)
            share *= hit.UnarmoredPct / 100.0;
        return std::min(share, 0.99);
    }

    /// Staggering Strikes 387625: what one struck enemy clears from the pool.
    inline double StaggeringStrikes(double attackPower, double attackPowerPct, double byMissingHealthPct, double missingHealth)
    {
        return attackPower * attackPowerPct / 100.0 * (1.0 + byMissingHealthPct / 100.0 * std::clamp(missingHealth, 0.0, 1.0));
    }

    /// Shuffle 215479: a grant adds to what is left, up to three times the aura's own duration.
    inline std::int32_t ShuffleAfterGrant(std::int32_t leftMs, std::int32_t grantMs, std::int32_t auraDurationMs)
    {
        return std::min(std::max(leftMs, 0) + grantMs, 3 * auraDurationMs);
    }

    /// Elevated Stagger 1260619 ("A significant amount of damage is being Staggered", 5 s). The client data names no amount. A
    /// staggered hit applies it when it leaves the pool at ElevatedRatio or more of the pool's average over the last
    /// ElevatedWindowMs: the rule closest to a logged Brewmaster, whose pool at the applications is no fixed share of maximum
    /// health. Purifying Brew ends it; with that, the share of brews cast with it up is the logged one.
    struct PoolHistory
    {
        static constexpr std::uint32_t ElevatedWindowMs = 5000;
        static constexpr double ElevatedRatio = 1.4;

        /// The pool at each tick of the drain; times are a millisecond clock that may wrap.
        std::deque<std::pair<std::uint32_t, double>> Ticks;

        void NoteTick(std::uint32_t now, double pool)
        {
            Ticks.emplace_back(now, pool);
            while (now - Ticks.front().first > ElevatedWindowMs)
                Ticks.pop_front();
        }

        bool IsElevated(std::uint32_t now, double pool) const
        {
            double sum = 0.0;
            std::uint32_t count = 0;
            for (auto const& [ms, amount] : Ticks)
                if (now - ms <= ElevatedWindowMs)
                {
                    sum += amount;
                    ++count;
                }
            return count && pool * count >= sum * ElevatedRatio;
        }
    };
}

#endif
