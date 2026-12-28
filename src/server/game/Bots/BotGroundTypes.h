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

#ifndef TRINITYCORE_BOT_GROUND_TYPES_H
#define TRINITYCORE_BOT_GROUND_TYPES_H

#include "Define.h"

/// The plain types of a walk past ground areas.
namespace BotGroundWalk
{
    /// One area as the walker's own position sees it: inside when its distance to the centre is at most \a Radius.
    struct Disk
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        float Slack = 0.0f;             // the outer yards of Radius that hurt nobody: a way with no other choice may lead through them
    };

    /// What a walk does about lasting ground on its way.
    enum class GroundLeg : uint8
    {
        Clear,      // nothing in the way: to its end
        Round,      // to the leg's point, round the ground
        Hold,       // no way round: it waits at the rim
        Cross       // it has waited long enough: straight through, once
    };
}

#endif
