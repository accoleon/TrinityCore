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

#ifndef TRINITY_RELOCATION_NOTIFY_SCHEDULE_H
#define TRINITY_RELOCATION_NOTIFY_SCHEDULE_H

#include "Define.h"

namespace Trinity
{
    // Spreads a map's delayed relocation notifies over the visibility notify period. Each object has a fixed phase in
    // the period (from its GUID counter); the map clock advances by each update's diff, and an update processes the
    // flagged objects whose phase lies in the clock window the update covered, so each object is due exactly once per
    // period of clock time and a flagged object waits at most one period, as with a timer per grid.
    class RelocationNotifySchedule
    {
    public:
        // Moves the clock over the window (clock, clock + diff]; a diff of a whole period or more makes every phase due.
        void Advance(uint32 diff, uint32 period)
        {
            if (period == 0)
                period = 1;

            _period = period;
            _from = _to % period;
            _to = uint32((uint64(_from) + diff) % period);
            _all = diff >= period;
            _empty = diff == 0;
        }

        bool IsDue(uint32 phase) const
        {
            if (_all)
                return true;
            if (_empty)
                return false;
            if (_from < _to)
                return phase > _from && phase <= _to;
            return phase > _from || phase <= _to;
        }

        // A phase in [0, period) spread uniformly over consecutive counters.
        static uint32 PhaseOf(uint64 counter, uint32 period)
        {
            if (period == 0)
                return 0;
            uint64 mixed = counter * UI64LIT(0x9E3779B97F4A7C15);
            mixed ^= mixed >> 32;
            return uint32(mixed % period);
        }

        uint32 PhaseOfCounter(uint64 counter) const { return PhaseOf(counter, _period); }

    private:
        uint32 _period = 1;
        uint32 _from = 0;
        uint32 _to = 0;
        bool _all = false;
        bool _empty = true;
    };
}

#endif
