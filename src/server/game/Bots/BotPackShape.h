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

#ifndef TRINITYCORE_BOT_PACK_SHAPE_H
#define TRINITYCORE_BOT_PACK_SHAPE_H

#include "Define.h"

/// The shape of a tank's own area, as the facing counts it.
namespace BotPackFacing
{
    struct Shape
    {
        float HalfCone = 0.0f;    // radians; 0 for a line
        float LineWidth = 0.0f;   // yd; 0 for a cone
        float Radius = 0.0f;      // yd from the caster's centre
        float Weight = 1.0f;
    };
}

#endif
