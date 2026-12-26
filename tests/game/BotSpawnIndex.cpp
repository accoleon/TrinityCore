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

#include "BotSpawnIndex.h"

using namespace BotSpawnIndex;

TEST_CASE("The spawn index keeps its spawns in store order when it returns spare room", "[BotSpawnIndex]")
{
    Table table;
    for (uint32 i = 0; i < 100; ++i)
        table.Add(i % 7, { 0, float(i), 0.0f, 0.0f, 1000 + i });
    table.ShrinkToFit();

    for (uint32 entry = 0; entry < 7; ++entry)
    {
        std::vector<Spawn> const& spawns = table.Of(entry);
        CHECK(spawns.capacity() == spawns.size());
        for (std::size_t i = 0; i < spawns.size(); ++i)
            CHECK(spawns[i].Order == entry + i * 7);
    }
}

TEST_CASE("The spawn index answers by entry, map and distance", "[BotSpawnIndex]")
{
    Table table;
    table.Add(10, { 0, 3.0f, 4.0f, 1.0f, 100 });
    table.Add(20, { 0, 0.0f, 5.0f, 2.0f, 101 });
    table.Add(10, { 1, 0.0f, 0.0f, 3.0f, 102 });
    table.Add(30, { 0, 0.0f, 1.0f, 4.0f, 103 });

    CHECK(table.Of(10).size() == 2);
    CHECK(table.Of(99).empty());

    // both are 5 yd away: the later row of the store, whatever the order of the entries
    for (std::vector<uint32> const& entries : { std::vector<uint32>{ 10, 20 }, std::vector<uint32>{ 20, 10 } })
    {
        auto const spawn = table.Nearest(entries, 0, 0.0f, 0.0f, 15.0f);
        REQUIRE(spawn.has_value());
        CHECK(spawn->SpawnId == 101);
    }

    // the range is inclusive, other maps and entries do not count
    CHECK(table.Nearest({ 10 }, 0, 0.0f, 0.0f, 5.0f).has_value());
    CHECK_FALSE(table.Nearest({ 10 }, 0, 0.0f, 0.0f, 4.9f).has_value());
    CHECK(table.Nearest({ 10, 20 }, 1, 0.0f, 0.0f, 15.0f)->SpawnId == 102);
    CHECK_FALSE(table.Nearest({}, 0, 0.0f, 0.0f, 15.0f).has_value());
}
