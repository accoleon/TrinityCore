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

#include "BotSoakStandIn.h"

using namespace BotSoakStandIn;

namespace
{
    Candidate Of(uint64 low, float hitPct, std::vector<Wall> walls = {}, bool healer = false)
    {
        Candidate candidate;
        candidate.Guid.SetRawValue(1, low);
        candidate.HitPct = hitPct;
        candidate.Walls = std::move(walls);
        candidate.Healer = healer;
        return candidate;
    }

}

TEST_CASE("Soak stand-in: the member that keeps the most with its defensive takes it", "[botsoakstandin]")
{
    std::optional<Choice> const choice = Choose({ Of(1, 150.0f, { { 10, 0.4f, 0, 8000 } }), Of(2, 150.0f, { { 20, 0.5f, 0, 8000 }, { 21, 1.0f, 0, 8000 } }) }, 5000);
    REQUIRE(choice.has_value());
    CHECK(choice->Guid == Of(2, 0.0f).Guid);
    CHECK(choice->Spell == 21);
    CHECK(choice->AfterPct == 100.0f);
}

TEST_CASE("Soak stand-in: nobody takes an impact that kills", "[botsoakstandin]")
{
    CHECK_FALSE(Choose({ Of(1, 300.0f, { { 10, 0.4f, 0, 8000 } }), Of(2, 95.0f) }, 5000).has_value());
    CHECK_FALSE(Choose({ Of(1, 0.0f) }, 5000).has_value());
}

TEST_CASE("Soak stand-in: a defensive or a walk that comes too late does not count", "[botsoakstandin]")
{
    CHECK_FALSE(Choose({ Of(1, 150.0f, { { 10, 1.0f, 4800, 8000 } }) }, 5000).has_value());
    Candidate far = Of(1, 20.0f);
    far.WalkSec = 4.8f;
    CHECK_FALSE(Choose({ far }, 5000).has_value());
}

TEST_CASE("Soak stand-in: the healer only when nobody else survives", "[botsoakstandin]")
{
    std::optional<Choice> const other = Choose({ Of(1, 100.0f, { { 10, 1.0f, 0, 8000 } }, true), Of(2, 100.0f, { { 20, 0.3f, 0, 8000 } }) }, 5000);
    REQUIRE(other.has_value());
    CHECK(other->Spell == 20);
    std::optional<Choice> const healer = Choose({ Of(1, 100.0f, { { 10, 1.0f, 0, 8000 } }, true), Of(2, 300.0f) }, 5000);
    REQUIRE(healer.has_value());
    CHECK(healer->Spell == 10);
}
