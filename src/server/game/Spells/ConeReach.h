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

#ifndef TRINITY_CONE_REACH_H
#define TRINITY_CONE_REACH_H

#include <algorithm>
#include <cmath>

/// A cone meets a body, not a point: a target whose centre lies outside the cone is struck while its combat reach touches it.
namespace ConeReach
{
    /// The angle, in radians, a body of \a reach yards fills to each side of its centre's bearing at \a dist yards; a quarter circle once the
    /// body covers the cone's source.
    inline float HalfAngle(float dist, float reach)
    {
        constexpr float HalfPi = 1.57079632679489661923f;
        if (reach <= 0.0f)
            return 0.0f;
        return dist > reach ? std::asin(reach / dist) : HalfPi;
    }

    /// \a coneAngle (the full cone, radians) with the body's angle added on both sides, below a full circle (which `HasInArc` folds to none).
    inline float Widened(float coneAngle, float dist, float reach)
    {
        constexpr float FullCircle = 6.28318530717958647693f;
        return std::min(coneAngle + 2.0f * HalfAngle(dist, reach), FullCircle - 0.001f);
    }
}

#endif // TRINITY_CONE_REACH_H
