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

#ifndef TRINITYCORE_SPELL_PALADIN_SACRIFICE_H
#define TRINITYCORE_SPELL_PALADIN_SACRIFICE_H

#include "Define.h"

namespace BlessingOfSacrifice
{
    /// Whether a redirected hit ends the blessing: what \a absorb leaves of \a redirected would take the paladin below \a endPct percent of its
    /// maximum health. The blessed member keeps the reduction of that hit, the paladin takes none of it.
    inline bool Ends(uint64 health, uint64 maxHealth, uint64 redirected, uint64 absorb, float endPct)
    {
        if (redirected <= absorb)
            return false;
        uint64 const loss = redirected - absorb;
        return loss >= health || double(health - loss) * 100.0 < double(maxHealth) * endPct;
    }
}

#endif
