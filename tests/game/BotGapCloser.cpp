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
#include "tc_catch2.h"

#include "BotGapCloser.h"

using namespace BotGapCloser;

TEST_CASE("Gap closer: not into water, unless the member swims already", "[bots][gapcloser]")
{
    CHECK(Refuses({ .Swims = true }) != nullptr);
    CHECK(Refuses({ .Escapes = true, .Swims = true }) != nullptr);
    CHECK(Refuses({ .Swims = true, .SwimsNow = true }) == nullptr);
    CHECK(Refuses({ }) == nullptr);
}

TEST_CASE("Gap closer: not out of the healer's reach, unless it brings the member nearer", "[bots][gapcloser]")
{
    CHECK(Refuses({ .InFight = true, .HealerYd = 45.0f, .HealerNowYd = 20.0f }) != nullptr);
    CHECK(Refuses({ .InFight = true, .HealerYd = 39.0f, .HealerNowYd = 20.0f }) == nullptr);
    CHECK(Refuses({ .InFight = true, .HealerYd = 45.0f, .HealerNowYd = 60.0f }) == nullptr);
    CHECK(Refuses({ .InFight = true }) == nullptr);                                                          // no healer lives
    CHECK(Refuses({ .InFight = true, .Escapes = true, .HealerYd = 45.0f, .HealerNowYd = 20.0f }) == nullptr);
    CHECK(Refuses({ .InFight = false, .HealerYd = 45.0f, .HealerNowYd = 20.0f }) == nullptr);                // the tank, the healer
}

TEST_CASE("Gap closer: not at a creature that walks to the tank by itself", "[bots][gapcloser]")
{
    CHECK(Refuses({ .InFight = true, .HealerYd = 10.0f, .HealerNowYd = 10.0f, .VictimComes = true }) != nullptr);
    CHECK(Refuses({ .InFight = false, .VictimComes = true }) == nullptr);
}

TEST_CASE("Gap closer: a member in water swims back to a near bank it can climb", "[bots][gapcloser]")
{
    CHECK(SwimsBack(true, 1.5f, 100.9f, 99.8f));
    CHECK_FALSE(SwimsBack(true, 1.5f, 107.0f, 99.8f));
    CHECK_FALSE(SwimsBack(true, 40.0f, 100.0f, 99.8f));
    CHECK_FALSE(SwimsBack(false, 1.5f, 100.0f, 99.8f));
}
