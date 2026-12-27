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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef AuraClock_h__
#define AuraClock_h__

#include "Define.h"
#include "Duration.h"
#include <algorithm>

namespace Trinity
{
/// The time a unit has given its owned auras, in ms of its updates, and the first moment at which one of them has something to do.
/// An aura keeps its timers as they were at a moment of this clock and reads them with the time since, so an update in which no
/// aura has something to do only moves the clock.
class AuraClock
{
public:
    static constexpr uint32 MAX_WAIT = 1u << 30;

    /// What a reader sees: while the auras are updated, the moment before that update.
    uint32 GetNow() const { return _now; }
    /// The moment the running update reaches, the same as GetNow() outside of one.
    uint32 GetEnd() const { return _end; }

    uint32 GetElapsedSince(uint32 moment) const { return uint32(std::max<int32>(int32(_now - moment), 0)); }
    bool HasReached(uint32 moment) const { return int32(_end - moment) >= 0; }

    void BeginUpdate(uint32 diff) { _end += diff; }
    void EndUpdate() { _now = _end; }

    /// An aura came or a timer of one was written: the next update looks at all of them.
    void MarkChanged() { _changed = true; }

    /// \a now is compared with the moments at which stacks drop, which are kept in game time.
    bool IsLookDue(TimePoint now) const { return _changed || HasReached(_next) || now >= _nextStackDrop; }
    void BeginLook()
    {
        _changed = false;
        _next = _end + MAX_WAIT;
        _nextStackDrop = TimePoint::max();
    }
    void AddMoment(uint32 moment) { if (int32(moment - _next) < 0) _next = moment; }
    void AddStackDrop(TimePoint dropTime) { _nextStackDrop = std::min(_nextStackDrop, dropTime); }

    /// The wait from \a moment to the next beat of \a period. Auras of a unit that repeat something do it on one beat; \a phase sets
    /// the beats of different units apart.
    static constexpr uint32 GetWaitForBeat(uint32 moment, uint32 phase, uint32 period) { return period - (moment % period + phase % period) % period; }

private:
    uint32 _now = 0;
    uint32 _end = 0;
    uint32 _next = 0;
    bool _changed = true;
    TimePoint _nextStackDrop = TimePoint::max();
};
}

#endif // AuraClock_h__
