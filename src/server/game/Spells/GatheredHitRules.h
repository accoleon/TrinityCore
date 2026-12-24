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

#ifndef TRINITY_GATHERED_HIT_RULES_H
#define TRINITY_GATHERED_HIT_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>

/// Limits a talent sets on the hits of one cast.
namespace GatheredHitRules
{
    /// Cryogenic Chamber 456237: whether one more hit of a Rime empowered Howling Blast is gathered, with \a before hits stored by earlier
    /// casts and \a thisCast by this one, of \a limit.
    constexpr bool GathersHit(uint32 before, uint32 thisCast, int32 limit)
    {
        return limit > 0 && before + thisCast < uint32(limit);
    }

    /// The factor that gives one target of an area back the damage the diminishing beyond \a maxTargets takes from it, with \a targets struck
    /// and the damage falling no further after \a targetCap; 1 without a diminishing.
    inline float FullDamageFactor(int32 maxTargets, int64 targets, int64 targetCap)
    {
        return maxTargets > 0 && targets > maxTargets ? std::sqrt(float(std::min(targets, targetCap)) / float(maxTargets)) : 1.0f;
    }

    /// Blessed Champion 403010: how many of the enemies near Hammer of Wrath's target it strikes too; none without the talent.
    constexpr uint32 SecondaryTargets(uint32 near, int32 talentTargets)
    {
        return std::min(near, uint32(std::max(talentTargets, 0)));
    }
}

#endif // TRINITY_GATHERED_HIT_RULES_H
