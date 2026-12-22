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

#ifndef TRINITYCORE_DEATH_PENALTY_AFFIX_H
#define TRINITYCORE_DEATH_PENALTY_AFFIX_H

#include "Define.h"
#include <algorithm>

// the affix that sets the seconds a death adds to a keystone run: Lindormi's Guidance (no penalty) before the season's final
// affix, 0 when the run carries neither (the base penalty). finalAffix is 0 in a season without one
template <typename Affixes>
constexpr int32 SelectDeathPenaltyAffix(Affixes const& affixes, int32 finalAffix, int32 lindormisGuidance)
{
    auto const has = [&affixes](int32 affix) { return std::find(affixes.begin(), affixes.end(), affix) != affixes.end(); };
    if (has(lindormisGuidance))
        return lindormisGuidance;
    if (finalAffix && has(finalAffix))
        return finalAffix;
    return 0;
}

#endif // TRINITYCORE_DEATH_PENALTY_AFFIX_H
