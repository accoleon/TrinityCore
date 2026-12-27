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

#ifndef TRINITYCORE_BOT_CONE_STAND_H
#define TRINITYCORE_BOT_CONE_STAND_H

#include "Define.h"

/// Where a party's healer and ranged damage dealers stand at a boss that strikes a wide cone ahead of it (`BotAI::UpdateConeBossStand`),
/// without the game world: close to it and outside its melee range, beside the cone or behind it as the cone comes.
namespace BotConeStand
{
    /// The boss begins the cone within this: its cast leaves the time for the walk that is still missing.
    constexpr uint32 LEAD_MS = 3000;
    /// How far out from the edge of the melee range the stand is as the cone comes ...
    constexpr float RING_YD = 5.0f;
    /// ... and until then: from there the boss is in reach of every cast, and the walk to its side takes no longer than the cone's cast.
    constexpr float WAIT_RING_YD = 22.0f;
    /// The cone's edge is kept this far off.
    constexpr float EDGE_RAD = 0.35f;

    /// The cone strikes up to this long after its cast has ended.
    constexpr uint32 STRIKE_MS = 1000;

    inline bool Due(uint32 coneInMs) { return coneInMs <= LEAD_MS; }

    /// Whether a member's cast is finished before it walks to its place: any cast until the cone is due (the walk is a matter of reach, and a
    /// knocked away healer that breaks its heals for it heals nobody), and as the cone comes while the boss, \a bossYd away, is still near.
    constexpr bool FinishesCast(bool due, float bossYd, float nearYd) { return !due || bossYd < nearYd + 3.0f * RING_YD; }

    /// Whether a member \a bossYd from the boss and \a offFrontRad off its front keeps its place: a boss that leaves for another place
    /// and comes back is not followed while it stays in reach and strikes no cone from there.
    inline bool Keeps(float bossYd, float offFrontRad, float nearYd, float halfConeRad, bool due, float slackYd)
    {
        // A boss that comes to the member is left as its cone comes, not before.
        if (!due)
            return bossYd <= nearYd + WAIT_RING_YD + slackYd;
        if (bossYd < nearYd - slackYd || bossYd > nearYd + RING_YD + slackYd)
            return false;
        return offFrontRad >= halfConeRad + EDGE_RAD - slackYd * 0.15f;
    }
}

#endif
