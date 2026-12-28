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

#ifndef TRINITYCORE_RAY_BOX_H
#define TRINITYCORE_RAY_BOX_H

#include <G3D/AABox.h>
#include <G3D/Ray.h>

namespace VMAP
{
    /// How far behind the end of a ray its entry into a box still counts, for rounding.
    inline constexpr float ENTRY_MARGIN_YD = 0.01f;

    /// Whether \a ray starts in \a box or enters it before \a maxDist: the test of `G3D::Ray::intersectionTime` without the distance.
    inline bool EntersBox(G3D::Ray const& ray, G3D::AABox const& box, float maxDist)
    {
        G3D::Vector3 const& origin = ray.origin();
        G3D::Vector3 const& direction = ray.direction();
        G3D::Vector3 const& low = box.low();
        G3D::Vector3 const& high = box.high();
        float reach[3] = { -1.0f, -1.0f, -1.0f };
        bool inside = true;
        for (int axis = 0; axis < 3; ++axis)
        {
            if (origin[axis] >= low[axis] && origin[axis] <= high[axis])
                continue;

            inside = false;
            float const side = origin[axis] < low[axis] ? low[axis] : high[axis];
            // The ray leads away from this side: it meets the box nowhere.
            if (!((side - origin[axis]) * direction[axis] > 0.0f))
                return false;
            reach[axis] = (side - origin[axis]) / direction[axis];
        }

        if (inside)
            return true;

        int last = reach[1] > reach[0] ? 1 : 0;
        if (reach[2] > reach[last])
            last = 2;
        if (reach[last] > maxDist + ENTRY_MARGIN_YD)
            return false;
        for (int axis = 0; axis < 3; ++axis)
        {
            if (axis == last)
                continue;
            float const at = origin[axis] + reach[last] * direction[axis];
            if (at < low[axis] || at > high[axis])
                return false;
        }
        return true;
    }
}

#endif
