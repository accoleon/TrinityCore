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

#ifndef TRINITY_SIMULATION_REACH_H
#define TRINITY_SIMULATION_REACH_H

#include "Define.h"
#include "Position.h"
#include <vector>

namespace Trinity
{
    // The places players of a dungeon act from (themselves and what they look through). A creature or game object further
    // from every one of them than ACTION_DISTANCE is out of reach of anything a player does or notices, so it is updated
    // once per DISTANT_UPDATE_PERIOD with the whole time that has passed. Visibility and grid loading do not use this.
    class SimulationReach
    {
    public:
        // The longest notice distance (45 yd) with both combat reaches, and the longest call for assistance (30 yd) on top.
        static constexpr float ACTION_DISTANCE = 80.0f;
        static constexpr uint32 DISTANT_UPDATE_PERIOD = 200;
        // A creature in reach that has nothing going on is updated this often; a server that updates its maps no more often
        // than this updates it every time.
        static constexpr uint32 IDLE_UPDATE_PERIOD = 50;

        void Clear() { _points.clear(); }
        void AddPoint(Position const& point) { _points.push_back(point); }

        bool Covers(Position const& position) const
        {
            for (Position const& point : _points)
                if (point.GetExactDistSq(position) <= ACTION_DISTANCE * ACTION_DISTANCE)
                    return true;
            return false;
        }

    private:
        std::vector<Position> _points;
    };

    // The time a distant object has not been given yet.
    class HeldUpdateTime
    {
    public:
        // Adds the time of one map update. True when the object is updated in it, with `diff` set to everything held.
        bool Take(uint32& diff, bool updatedNow)
        {
            _held += diff;
            if (!updatedNow)
                return false;

            diff = _held;
            _held = 0;
            return true;
        }

        uint32 GetHeld() const { return _held; }

    private:
        uint32 _held = 0;
    };
}

#endif
