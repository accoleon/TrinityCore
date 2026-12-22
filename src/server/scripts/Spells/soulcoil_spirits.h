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

#ifndef TRINITYCORE_SOULCOIL_SPIRITS_H
#define TRINITYCORE_SOULCOIL_SPIRITS_H

#include "Define.h"
#include <unordered_set>
#include <vector>

/// Which ally a Soulcoiler Cultist spirit of Soulcoiler Ritual Vessel shields. No server types, so the offline tests read it.
namespace SoulcoilSpirits
{
    /// The members one use of the vessel has shielded.
    using Served = std::unordered_set<uint64>;

    /// The allies the next spirit may shield, one of them at random: those the use has not shielded yet, all of them once
    /// every one has had a barrier.
    inline std::vector<uint64> Candidates(std::vector<uint64> const& allies, Served const& served)
    {
        std::vector<uint64> open;
        for (uint64 ally : allies)
            if (!served.contains(ally))
                open.push_back(ally);
        return open.empty() ? allies : open;
    }
}

#endif // TRINITYCORE_SOULCOIL_SPIRITS_H
