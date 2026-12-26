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

#ifndef DEN_OF_NALORAKK_SEARING_MAGMA_TARGET_H
#define DEN_OF_NALORAKK_SEARING_MAGMA_TARGET_H

#include <algorithm>
#include <cstddef>
#include <ranges>
#include <span>

/// Whom a Magma Totem's Searing Magma strikes next, on plain values so it is tested offline.
namespace SearingMagmaTarget
{
    /// In the logs a totem spares the last two players it struck.
    constexpr std::size_t SPARED = 2;

    /// Takes the players of \a last (the most recent first) out of \a candidates. With nobody left but them the longest spared count again.
    template<typename Candidates, typename Key, typename Projection>
    void Spare(Candidates& candidates, std::span<Key const> last, Projection const& key)
    {
        for (std::size_t spared = last.size(); spared; --spared)
        {
            auto const isSpared = [&](auto const& candidate) { return std::ranges::contains(last.first(spared), key(candidate)); };
            if (std::ranges::all_of(candidates, isSpared))
                continue;
            std::erase_if(candidates, isSpared);
            return;
        }
    }
}

#endif // DEN_OF_NALORAKK_SEARING_MAGMA_TARGET_H
