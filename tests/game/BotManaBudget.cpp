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
#include "BotManaBudget.h"

using namespace BotManaBudget;
using Catch::Approx;

TEST_CASE("BotManaBudget: a boss's time left is its health at the rate it loses it", "[bots][mana]")
{
    // 40 percent lost in 100 s: 150 s left.
    CHECK(BossLeftSec(600.0, 60.0, 400.0, 100000) == Approx(150.0));
    // Not watched long enough, or not hurt yet: the share of a kill its health stands for.
    CHECK(BossLeftSec(990.0, 99.0, 10.0, 5999) == Approx(178.2));
    CHECK(BossLeftSec(1000.0, 100.0, 0.0, 60000) == Approx(180.0));
}

TEST_CASE("BotManaBudget: a spender that runs dry before the kill is over its budget, whatever a short fight would allow", "[bots][mana]")
{
    // A quarter million mana, 4000 a second spent and 2750 regained: 200 s of it, not the 230 s of a boss at 10 percent lost.
    CHECK(Pct(250000.0, 2750.0, 0.0, 4000.0, 30.0) > 200);
    CHECK(Pct(250000.0, 2750.0, 0.0, 4000.0, 199.0) >= 100);
    CHECK(Pct(250000.0, 2750.0, 0.0, 4000.0, 230.0) < 100);
    // The same with 40000 to come once.
    CHECK(Pct(250000.0, 2750.0, 40000.0, 4000.0, 230.0) >= 100);
    CHECK(Pct(1000.0, 0.0, 0.0, 0.0, 100.0) == Unlimited);
    CHECK(Pct(250000.0, 2750.0, 0.0, 10.0, 100.0) == Unlimited);
}
