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

#include "tc_catch2.h"

#include "../../src/server/scripts/QuelThalas/DenOfNalorakk/volatile_totem_spots.h"
#include <random>

using namespace DenOfNalorakkVolatileTotem;

namespace
{
    /// Places 8 yd apart over the arena.
    std::vector<Spot> const Spots = []
    {
        std::vector<Spot> spots;
        for (int x = 0; x < 7; ++x)
            for (int y = 0; y < 8; ++y)
                spots.push_back({ 4958.0f + 8.0f * float(x), -4878.0f + 8.0f * float(y) });
        return spots;
    }();
}

TEST_CASE("Volatile Totems stand on three places of the arena, apart from each other and from Nanea", "[VolatileTotem]")
{
    std::mt19937 engine(1);
    std::uniform_real_distribution<double> roll(0.0, 1.0);
    for (Spot const& from : { Spot{ 4985.6f, -4850.9f }, Spot{ 4965.7f, -4837.5f }, Spot{ 4989.3f, -4858.6f }, Spot{ 4959.3f, -4840.6f } })
        for (int i = 0; i < 2000; ++i)
        {
            std::vector<Spot> const chosen = Choose(Spots, from, 3, [&] { return roll(engine); });
            REQUIRE(chosen.size() == 3);
            for (std::size_t a = 0; a < chosen.size(); ++a)
            {
                CHECK(Yards(from, chosen[a]) >= LEAST_YD);
                for (std::size_t b = 0; b < a; ++b)
                    CHECK(Yards(chosen[a], chosen[b]) >= SPOTS_APART);
            }
        }
}

TEST_CASE("The ends of the roll pick a place too", "[VolatileTotem]")
{
    CHECK(Choose(Spots, { 4985.6f, -4850.9f }, 3, [] { return 0.0; }).size() == 3);
    CHECK(Choose(Spots, { 4985.6f, -4850.9f }, 3, [] { return 0.999999999; }).size() == 3);
    CHECK(Choose(Spots, { 4985.6f, -4850.9f }, 0, [] { return 0.5; }).empty());
}
