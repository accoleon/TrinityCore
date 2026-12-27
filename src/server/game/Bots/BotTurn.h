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

#ifndef TRINITY_BOTTURN_H
#define TRINITY_BOTTURN_H

#include "Define.h"
#include <atomic>

/// What decides whether a dungeon bot runs its layers in a map update (Bot.AI.IntervalMs, BotAI::WaitsForTurn).
struct BotTurn
{
    uint32 Slot = 0;            // the interval the update falls in, the same for every bot of a map
    uint32 Wakes = 0;           // the map's count of enemy casts begun or landed and members struck low
    uint32 Ms = 0;              // getMSTime
    uint32 NextActionMs = 0;    // when the rotation walks its rules again (getMSTime)
    bool Casting = false;
    bool OnGcd = false;
    bool Alive = false;

    /// One turn: what passes at most between a change on the server and a dungeon bot's answer to it, whose walk begins in the same map update.
    /// Set from Bot.AI.IntervalMs and the map update's own interval as the configuration loads (`BotConfig`).
    static uint32 LengthMs() { return _lengthMs.load(std::memory_order_relaxed); }
    static float LengthSec() { return float(LengthMs()) / 1000.0f; }
    static void SetLength(uint32 ms) { _lengthMs.store(ms, std::memory_order_relaxed); }

    /// Whether the layers run at \a now, \a last being their last run.
    static constexpr bool Due(BotTurn const& last, BotTurn const& now)
    {
        return now.Slot != last.Slot || now.Wakes != last.Wakes || now.Alive != last.Alive || now.Casting != last.Casting
            || (last.OnGcd && !now.OnGcd) || (now.NextActionMs > last.Ms && now.NextActionMs <= now.Ms);
    }

private:
    inline static std::atomic<uint32> _lengthMs = 25;
};

#endif
