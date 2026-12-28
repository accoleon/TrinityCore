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

#ifndef TRINITYCORE_BOT_AREA_HOLD_H
#define TRINITYCORE_BOT_AREA_HOLD_H

#include "Define.h"

/// What a run keeps of an area held back, and the margin of a lasting one.
namespace BotAreaReach
{
    /// The yards an area that lands later or lasts (a cast time, a projectile, an area trigger, a periodic trigger, a script that strikes
    /// again) is widened by: the caster, its pet or the creature moves before it strikes.
    inline constexpr float LASTING_MARGIN_YD = 5.0f;

    /// The hold of one member: since when a creature nobody has pulled is in its proc's strike, and when it was last seen there.
    struct Hold
    {
        uint32 SinceMs = 0;
        uint32 LastMs = 0;
    };
}

#endif
