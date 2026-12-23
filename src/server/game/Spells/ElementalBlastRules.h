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

#ifndef TRINITYCORE_ELEMENTAL_BLAST_RULES_H
#define TRINITYCORE_ELEMENTAL_BLAST_RULES_H

#include <array>
#include <cstddef>

/// The buff an Elemental Blast leaves (Critical Strike, Haste or Mastery): the parts that need no world.
namespace ElementalBlastRules
{
    /// Who gets the buff: the shaman for its own blast and Overload, the \a summoner for a blast of a \a summon (an Ancestor's 465717).
    /// Null when that shaman is gone.
    template <class T>
    constexpr T* BuffTaker(T* caster, bool summon, T* summoner)
    {
        return summon ? summoner : caster;
    }

    /// The weights the buff is picked with: a buff that is not \a up goes first, with all of them up any is refreshed.
    template <std::size_t N>
    constexpr std::array<double, N> PickWeights(std::array<bool, N> const& up)
    {
        std::array<double, N> weights{};
        bool missing = false;
        for (std::size_t i = 0; i < N; ++i)
            if (!up[i])
            {
                weights[i] = 1.0;
                missing = true;
            }
        if (!missing)
            weights.fill(1.0);
        return weights;
    }
}

#endif // TRINITYCORE_ELEMENTAL_BLAST_RULES_H
