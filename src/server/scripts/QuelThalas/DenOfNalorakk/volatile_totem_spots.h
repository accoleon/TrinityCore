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
#include <array>
#include <cmath>
#include <iterator>
#include <vector>

// Where Loa Speaker Nanea's Volatile Totems stand: every totem of the stored Mythic+ logs is on one of these places of Nalorakk's
// arena, to the hundredth of a yard. The three of one cast are at least 20 yd apart, and the places near her come more often.
namespace DenOfNalorakkVolatileTotem
{
struct Spot
{
    float X;
    float Y;
};

constexpr float SPOTS_APART = 20.0f;
constexpr float LEAST_YD = 7.0f;        // no logged totem is nearer to her

constexpr std::array<Spot, 29> Spots =
{{
    { 4959.3f, -4840.6f }, { 4961.3f, -4861.1f }, { 4961.4f, -4832.3f }, { 4963.0f, -4850.6f }, { 4965.2f, -4878.4f },
    { 4966.5f, -4867.4f }, { 4968.4f, -4843.4f }, { 4969.1f, -4829.0f }, { 4970.2f, -4875.7f }, { 4971.3f, -4857.6f },
    { 4975.3f, -4822.8f }, { 4975.4f, -4870.4f }, { 4975.8f, -4835.4f }, { 4977.6f, -4850.5f }, { 4979.6f, -4862.3f },
    { 4981.8f, -4841.9f }, { 4985.5f, -4852.1f }, { 4987.4f, -4833.7f }, { 4988.0f, -4862.1f }, { 4988.6f, -4822.0f },
    { 4990.1f, -4872.9f }, { 4990.3f, -4844.5f }, { 4995.7f, -4832.2f }, { 4996.1f, -4857.1f }, { 4997.9f, -4876.8f },
    { 4998.2f, -4867.6f }, { 4998.9f, -4840.1f }, { 4999.2f, -4823.3f }, { 5006.1f, -4871.9f }
}};

inline float Yards(Spot const& a, Spot const& b) { return std::hypot(a.X - b.X, a.Y - b.Y); }

/// \a count of `Spots` for a caster at \a from, one after the other with the weight 1 / distance; \a roll gives a number in [0, 1).
template <typename Roll>
std::vector<Spot> Choose(Spot const& from, std::size_t count, Roll&& roll)
{
    std::vector<Spot> left;
    std::copy_if(Spots.begin(), Spots.end(), std::back_inserter(left), [&](Spot const& spot) { return Yards(from, spot) >= LEAST_YD; });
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
