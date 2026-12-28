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

#ifndef DEF_VOLATILE_TOTEM_SPOTS_H
#define DEF_VOLATILE_TOTEM_SPOTS_H

#include <algorithm>
#include <cmath>
#include <iterator>
#include <span>
#include <vector>

// Where Loa Speaker Nanea's Volatile Totems stand: every totem of the stored Mythic+ logs is on one of the places of her summon group 0
// (`creature_summon_groups`), to the hundredth of a yard. The three of one cast are at least 20 yd apart, and the places near her come more often.
namespace DenOfNalorakkVolatileTotem
{
struct Spot
{
    float X;
    float Y;
    float Z = 0.0f;
};

constexpr float SPOTS_APART = 20.0f;
constexpr float LEAST_YD = 7.0f;        // no logged totem is nearer to her

inline float Yards(Spot const& a, Spot const& b) { return std::hypot(a.X - b.X, a.Y - b.Y); }

/// \a count of \a spots for a caster at \a from, one after the other with the weight 1 / distance; \a roll gives a number in [0, 1).
template <typename Roll>
std::vector<Spot> Choose(std::span<Spot const> spots, Spot const& from, std::size_t count, Roll&& roll)
{
    std::vector<Spot> left;
    std::copy_if(spots.begin(), spots.end(), std::back_inserter(left), [&](Spot const& spot) { return Yards(from, spot) >= LEAST_YD; });
    std::vector<Spot> chosen;
    while (chosen.size() < count && !left.empty())
    {
        double sum = 0.0;
        for (Spot const& spot : left)
            sum += 1.0 / Yards(from, spot);
        double at = double(roll()) * sum;
        std::size_t pick = 0;
        for (; pick + 1 < left.size(); ++pick)
            if ((at -= 1.0 / Yards(from, left[pick])) < 0.0)
                break;
        chosen.push_back(left[pick]);
        std::erase_if(left, [&](Spot const& spot) { return Yards(spot, chosen.back()) < SPOTS_APART; });
    }
    return chosen;
}
}

#endif // DEF_VOLATILE_TOTEM_SPOTS_H
