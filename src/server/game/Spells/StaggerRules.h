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

/// The share of a hit the Brewmaster's Stagger 115069 delays.
namespace StaggerRules
{
    /// Zen State 1241136: the Stagger rating rises by this much times the missing share of health. The client data
    /// holds only the tooltip's 15%, the gain in the staggered share at almost no health.
    inline constexpr double ZenStateRatingPerMissingHealth = 0.8;

    struct Hit
    {
        double Agility = 0.0;
        double RatingPct = 0.0;          ///< 115069 EFFECT_0, with Shuffle's and High Tolerance's modifiers of it
        double ArmorConstant = 0.0;      ///< the attacker's
        bool ZenState = false;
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
        if (rating <= 0.0)
            return 0.0;

        double share = rating / (rating + std::max(hit.ArmorConstant, 0.0));
        if (!hit.ReducedByArmor)
            share *= hit.UnarmoredPct / 100.0;
        return std::min(share, 0.99);
    }
}

#endif
