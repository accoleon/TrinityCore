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

#ifndef TRINITYCORE_BOT_GROUND_CROSS_H
#define TRINITYCORE_BOT_GROUND_CROSS_H

#include "BotGroundWalk.h"
#include "BotHazardMgr.h"

class Player;
class WorldObject;

/// Straight through lasting ground: what it takes from the walker, and when it is better than the way round. Ground that ticks takes nothing
/// from one that is out of it before the first tick.
namespace BotGroundCross
{
    /// A crossing that nobody makes: ground whose damage no data tells, or that strikes at once.
    constexpr float DEADLY_PCT = 1000.0f;
    /// The health a member keeps after a crossing that costs some, percent.
    constexpr float KEEP_PCT = 40.0f;
    /// The yards of a longer way that a percent of health is worth.
    constexpr float YARDS_PER_PCT = 0.25f;
    /// The walk is this much slower than its yards say: the turn, the start and the server's step between two looks at who stands in an area.
    constexpr uint32 WALK_LAG_MS = 150;

    /// The ticks that fall on a walker who leaves the ground \a leaveMs from now, the first at \a firstMs and one each \a periodMs after it.
    constexpr uint32 Ticks(uint32 leaveMs, uint32 firstMs, uint32 periodMs)
    {
        return leaveMs + WALK_LAG_MS < firstMs ? 0 : 1 + (periodMs ? (leaveMs + WALK_LAG_MS - firstMs) / periodMs : 0);
    }

    /// When the first tick falls on a walker that steps into the ground \a enterMs from now (0: it stands inside).
    inline uint32 FirstTickMs(BotHazard::GroundTicks const& ticks, uint32 enterMs)
    {
        return !enterMs && ticks.DueMs >= 0 ? uint32(ticks.DueMs) : std::max(enterMs + ticks.FirstMs, ticks.ArmsMs);
    }

    /// Whether a member with \a healthPct left has the health for a crossing that takes \a lossPct.
    constexpr bool Survives(float lossPct, float healthPct) { return lossPct <= 0.0f || healthPct - lossPct >= KEEP_PCT; }

    /// A leap into lasting ground whose tick takes more than this ends beside its target instead: the way out again costs a tick and the strikes it saved.
    constexpr float LANDING_TICK_PCT = 25.0f;
    /// Whether a member with \a healthPct left leaps to a place where a tick takes \a tickPct.
    constexpr bool LandsIn(float tickPct, float healthPct) { return tickPct <= LANDING_TICK_PCT && Survives(tickPct, healthPct); }

    /// Whether it goes straight through rather than round, \a extraYd longer.
    constexpr bool Through(float lossPct, float healthPct, float extraYd)
    {
        return Survives(lossPct, healthPct) && extraYd > lossPct * YARDS_PER_PCT;
    }

    /// The percent of its health that \a bot loses to lasting ground on the straight walk to (\a x, \a y); \a except is no ground.
    float LossPct(Player* bot, float x, float y, WorldObject const* except);

    /// The percent of its health that one tick of the lasting ground at (\a x, \a y) takes from \a bot; 0 where none lies or no data tells what it does.
    float TickPctAt(Player* bot, float x, float y);

    /// The next leg along the circle of \a ringYd round (\a centreX, \a centreY) from the walker to the point of it at \a bearing, the shorter side
    /// that is clear of \a disks first; none when both are covered. The walker stays within the circle all the way.
    std::optional<std::pair<float, float>> AlongRing(float centreX, float centreY, float ringYd, float fromX, float fromY, float bearing,
        std::vector<BotGroundWalk::Disk> const& disks);
}

#endif // TRINITYCORE_BOT_GROUND_CROSS_H
