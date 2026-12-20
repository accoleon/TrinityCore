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

#ifndef TRINITYCORE_BOT_ENCOUNTER_COVER_H
#define TRINITYCORE_BOT_ENCOUNTER_COVER_H

#include "Define.h"
#include <algorithm>
#include <cmath>

/// The geometry of an encounter's cover rule (`BotEncounter::CoverRule`, `BotAI::UpdateEncounterCover`): where a member
/// stands behind a covering unit against a caster, and whether a point is behind it.
namespace BotEncounter
{
    /// A member's spot behind a covering unit at (coverX, coverY) against the caster at (casterX, casterY): `yd` from the
    /// cover on the bearing pointing away from the caster, turned by an even share of `halfArc` each side of it for member
    /// `index` of `count` (one member stands on the line; an index past the count takes the last slot).
    inline void CoverSpot(float coverX, float coverY, float casterX, float casterY, float yd, float halfArc, uint32 index, uint32 count,
        float& x, float& y)
    {
        float bearing = std::atan2(coverY - casterY, coverX - casterX);
        if (count > 1)
            bearing += -halfArc + 2.0f * halfArc * float(std::min(index, count - 1)) / float(count - 1);
        x = coverX + std::cos(bearing) * yd;
        y = coverY + std::sin(bearing) * yd;
    }

    /// Whether (x, y) stands behind the cover: within `maxYd` and at least `minYd` of it, inside `halfArc` of the bearing
    /// pointing away from the caster.
    inline bool InCover(float coverX, float coverY, float casterX, float casterY, float x, float y, float minYd, float maxYd, float halfArc)
    {
        float const yd = std::hypot(x - coverX, y - coverY);
        if (yd < minYd || yd > maxYd)
            return false;
        float const away = std::atan2(coverY - casterY, coverX - casterX);
        float const off = std::remainder(std::atan2(y - coverY, x - coverX) - away, 2.0f * float(M_PI));
        return std::fabs(off) <= halfArc;
    }

    /// Whether an announced cast due in `dueMs` opens the window: within the lead time `leadMs`.
    inline bool CoverWindowOpens(uint32 dueMs, uint32 leadMs) { return dueMs <= leadMs; }

    /// When the window an announcement opens at `nowMs` ends: the cast starts `dueMs` later, runs `castMs`, and the window
    /// holds `slackMs` past it.
    inline uint32 CoverWindowEnd(uint32 nowMs, uint32 dueMs, uint32 castMs, uint32 slackMs) { return nowMs + dueMs + castMs + slackMs; }

    /// Whether the window ending at `endMs` still holds at `nowMs` (a wrapping millisecond clock).
    inline bool CoverWindowHolds(uint32 nowMs, uint32 endMs) { return endMs != 0 && int32(endMs - nowMs) > 0; }
}

#endif
