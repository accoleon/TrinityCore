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

#include "TerrainReadAhead.h"

TEST_CASE("Terrain read ahead: a tile is ready once read, and read again when its pages may be gone", "[TerrainReadAhead]")
{
    TerrainReadAheadBook book;
    TimePoint const start{};
    TerrainTile const tile{ .MapId = 1, .X = 30, .Y = 41 };

    CHECK_FALSE(book.Ask(tile, false, start));
    CHECK_FALSE(book.Ask(tile, false, start + 1s));     // still queued, and queued once
    REQUIRE(book.Next().has_value());
    book.Done(tile, start + 2s);
    CHECK_FALSE(book.Next().has_value());
    CHECK(book.Ask(tile, true, start + 3s));
    CHECK(book.Ask(tile, true, start + 2s + TerrainReadAheadBook::FRESH));
    CHECK_FALSE(book.Ask(tile, true, start + 3s + TerrainReadAheadBook::FRESH));
    CHECK(book.Next().has_value());
}

TEST_CASE("Terrain read ahead: an urgent tile is read first, also when it was queued before", "[TerrainReadAhead]")
{
    TerrainReadAheadBook book;
    TimePoint const now{};
    TerrainTile const first{ .MapId = 0, .X = 1, .Y = 1 };
    TerrainTile const second{ .MapId = 0, .X = 1, .Y = 2 };

    book.Ask(first, false, now);
    book.Ask(second, false, now);
    CHECK_FALSE(book.Ask(second, true, now));

    std::optional<TerrainTile> next = book.Next();
    REQUIRE(next.has_value());
    CHECK(next->Key() == second.Key());
    book.Done(second, now);
    next = book.Next();
    REQUIRE(next.has_value());
    CHECK(next->Key() == first.Key());
    book.Done(first, now);
    CHECK_FALSE(book.Next().has_value());                           // the second's old place in the queue is passed over
}

TEST_CASE("Terrain read ahead: nobody waits longer than the limit, counted from the urgent ask", "[TerrainReadAhead]")
{
    TerrainReadAheadBook book;
    TimePoint const now{};
    TerrainTile const tile{ .MapId = 530, .X = 63, .Y = 0 };

    book.Ask(tile, false, now);
    CHECK_FALSE(book.Ask(tile, true, now + 20s));
    CHECK_FALSE(book.Ask(tile, true, now + 24s));
    CHECK(book.Ask(tile, true, now + 20s + TerrainReadAheadBook::LONGEST_WAIT));
}

TEST_CASE("Terrain read ahead: maps and grids have their own tiles", "[TerrainReadAhead]")
{
    CHECK(TerrainTile{ .MapId = 1, .X = 2, .Y = 3 }.Key() != TerrainTile{ .MapId = 1, .X = 3, .Y = 2 }.Key());
    CHECK(TerrainTile{ .MapId = 1, .X = 2, .Y = 3 }.Key() != TerrainTile{ .MapId = 2, .X = 2, .Y = 3 }.Key());
}
