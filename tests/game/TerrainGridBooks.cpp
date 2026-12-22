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

#include "TerrainGridBooks.h"
#include <set>
#include <tuple>
#include <vector>

using namespace Trinity;

TEST_CASE("Unreferenced grids are handed out one at a time", "[TerrainGridBooks]")
{
    std::array<uint64, 64> loaded{};
    loaded[3] = (UI64LIT(1) << 5) | (UI64LIT(1) << 63);
    loaded[63] = UI64LIT(1) << 63;
    std::set<std::pair<int32, int32>> referenced;
    auto const isReferenced = [&](int32 x, int32 y) { return referenced.contains({ x, y }); };

    UnreferencedGridSweep<64> sweep;
    CHECK(sweep.IsDone());
    CHECK_FALSE(sweep.Next(loaded, isReferenced).has_value());

    sweep.Start();
    CHECK((sweep.Next(loaded, isReferenced) == std::pair(3, 5)));
    // a grid that gains a map before the pass reaches it stays
    referenced.insert({ 3, 63 });
    CHECK((sweep.Next(loaded, isReferenced) == std::pair(63, 63)));
    CHECK(sweep.IsDone());
    CHECK_FALSE(sweep.Next(loaded, isReferenced).has_value());

    referenced.clear();
    sweep.Start();
    CHECK((sweep.Next(loaded, isReferenced) == std::pair(3, 5)));
}

TEST_CASE("A child terrain's navmesh loads are replayed from the book", "[TerrainGridBooks]")
{
    NavMeshLoadBook book;
    book.AddInstance(0, 0);
    book.AddInstance(1190, 7);
    book.AddTile(0, 50, 31);
    book.AddTile(7, 50, 31);
    book.AddTile(7, 12, 13);

    using Tile = std::tuple<uint32, int32, int32>;
    auto const tiles = [&](bool meshPerInstance)
    {
        std::vector<Tile> out;
        book.ForEachTile(meshPerInstance, [&](uint32 instanceId, int32 gx, int32 gy) { out.emplace_back(instanceId, gx, gy); });
        return out;
    };
    CHECK((tiles(true) == std::vector<Tile>{ { 7, 12, 13 }, { 0, 50, 31 }, { 7, 50, 31 } }));

    // an ended instance leaves its tiles to the shared mesh only
    book.RemoveInstance(1190, 7);
    CHECK((tiles(false) == std::vector<Tile>{ { 0, 12, 13 }, { 0, 50, 31 } }));

    book.RemoveInstance(0, 0);
    CHECK(tiles(true).empty());
    CHECK(tiles(false).size() == 2);

    book.RemoveTile(50, 31);
    CHECK((tiles(false) == std::vector<Tile>{ { 0, 12, 13 } }));

    int instances = 0;
    book.ForEachInstance([&](uint32, uint32) { ++instances; });
    CHECK(instances == 0);
}
