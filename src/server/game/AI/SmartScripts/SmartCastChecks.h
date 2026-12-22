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

#ifndef TRINITY_SMART_CAST_CHECKS_H
#define TRINITY_SMART_CAST_CHECKS_H

#include "Define.h"

// The cast checks of a creature in combat: retail creatures of Den of Nalorakk start their casts on a 1.215 s beat, so a
// cast that comes off cooldown or out of a school lockout waits up to one beat.
class SmartCastChecks
{
public:
    static constexpr uint32 PERIOD_MS = 1215;

    // One AI update. The first one in combat is a check.
    void Update(uint32 diff, bool engaged)
    {
        if (!engaged)
        {
            _leftMs = 0;
            _due = false;
            return;
        }
        _due = _leftMs <= diff;
        if (_due)
        {
            uint32 const late = diff - _leftMs;
            _leftMs = PERIOD_MS - late % PERIOD_MS;
        }
        else
            _leftMs -= diff;
    }

    bool IsDue() const { return _due; }

private:
    uint32 _leftMs = 0;
    bool _due = false;
};

#endif // TRINITY_SMART_CAST_CHECKS_H
