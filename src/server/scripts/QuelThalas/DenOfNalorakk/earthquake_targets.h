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

#ifndef DEF_EARTHQUAKE_TARGETS_H
#define DEF_EARTHQUAKE_TARGETS_H

#include "ObjectGuid.h"
#include <algorithm>
#include <vector>

// Whom Loa Speaker Nanea's Earthquake lands on: two players picked as the cast begins, not the tank, and the two of the last
// cast only when too few others are left, so with four others alive the casts go to one pair and then to the other.
namespace DenOfNalorakkEarthquake
{
struct Candidate
{
    ObjectGuid Guid;
    bool Tank = false;
    bool Last = false;      // the last cast landed on it
};

/// Up to \a count of \a candidates, which are in random order.
inline GuidVector Choose(std::vector<Candidate> candidates, std::size_t count)
{
    std::erase_if(candidates, [](Candidate const& candidate) { return candidate.Tank; });
    std::stable_partition(candidates.begin(), candidates.end(), [](Candidate const& candidate) { return !candidate.Last; });
    GuidVector chosen;
    for (std::size_t i = 0; i < std::min(count, candidates.size()); ++i)
        chosen.push_back(candidates[i].Guid);
    return chosen;
}
}

#endif // DEF_EARTHQUAKE_TARGETS_H
