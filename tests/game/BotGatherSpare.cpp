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
#include "BotGatherSpare.h"

using namespace BotGatherSpare;
using Catch::Approx;

namespace
{
    Way const LogWay{ { { 100.0, 50, 0 }, { 400.0, 300, 0 }, { 500.0, 300, 1 }, { 900.0, 700, 1 }, { 1000.0, 729, 2 } }, 1.1 };

    /// Four packs whose danger grows with the square of how many fight at once; each more pack costs the whole 20 s, a fight of its own 40 s.
    Part Square(std::size_t from, std::size_t to)
    {
        double const n = double(to - from);
        return { 0.06 * n * n, 20.0 + 20.0 * n };
    }
    bool Anywhere(std::size_t) { return true; }
}

TEST_CASE("The rest of a key is read off the log at its forces and bosses", "[Bots][BotGatherSpare]")
{
    CHECK(LeftSec(LogWay, 0, 0) == Approx(1000.0));
    CHECK(LeftSec(LogWay, 40, 0) == Approx(900.0));
    CHECK(LeftSec(LogWay, 300, 0) == Approx(600.0));
    CHECK(LeftSec(LogWay, 300, 1) == Approx(500.0));
    CHECK(LeftSec(LogWay, 729, 1) == Approx(0.0));
    CHECK(LeftSec(LogWay, 900, 1) == Approx(0.0));
    CHECK(LeftSec(Way(), 10, 0) == Approx(0.0));
}

TEST_CASE("A key's own pace moves the way's, a wipe within bounds", "[Bots][BotGatherSpare]")
{
    CHECK(PaceOf(LogWay, 0.0, 0.0) == Approx(1.1));
    CHECK(PaceOf(LogWay, 600.0, 600.0) == Approx(1.05));
    CHECK(PaceOf(LogWay, 6000.0, 600.0) == Approx(1.2));
    CHECK(SpareSec(1920.0, 500.0, 1000.0, 1.1) == Approx(1920.0 - 500.0 - 1100.0 - RESERVE_SEC));
}

TEST_CASE("Forces beyond those of the last boss count by their share of the way", "[Bots][BotGatherSpare]")
{
    // The log's next gather dies 400 s after its boss: ten forces more are not that gather.
    CHECK(LogSec(LogWay, 310, 1) == Approx(900.0));
    CHECK(AtSec(LogWay, 310, 1) == Approx(500.0 + 10.0 * 1000.0 / 729.0));
    CHECK(AtSec(LogWay, 300, 1) == Approx(500.0));
    // Before the first boss, and with fewer forces than the log had at its boss, the log's own second stands.
    CHECK(AtSec(LogWay, 40, 0) == Approx(100.0));
    CHECK(AtSec(LogWay, 250, 1) == Approx(LogSec(LogWay, 250, 1)));
    CHECK(AtSec(Way(), 10, 1) == Approx(LogSec(Way(), 10, 1)));
}

TEST_CASE("A higher key is slower by its fights", "[Bots][BotGatherSpare]")
{
    CHECK(PaceAt(0.94, PACE_KEY_LEVEL) == Approx(0.94));
    CHECK(PaceAt(1.0, PACE_KEY_LEVEL + 1) == Approx(1.0 + FIGHT_SHARE * 0.1));
    CHECK(PaceAt(1.0, PACE_KEY_LEVEL - 1) < 1.0);
    // The seconds a key can spare at a level are not there a level higher.
    CHECK(SpareSec(1920.0, 0.0, 1822.0, PaceAt(0.94, 20)) > 100.0);
    CHECK(SpareSec(1920.0, 0.0, 1822.0, PaceAt(0.94, 21)) < 10.0);
}

TEST_CASE("The spare seconds are shared out by the deaths they avoid", "[Bots][BotGatherSpare]")
{
    CHECK(ShareSec(0.0, 0.2, 1.0) == Approx(0.0));
    CHECK(ShareSec(-50.0, 0.2, 1.0) == Approx(0.0));
    CHECK(ShareSec(120.0, 0.0, 1.0) == Approx(0.0));
    CHECK(ShareSec(120.0, ROUTE_AVOIDED / 4.0, 1.0) == Approx(30.0));
    CHECK(ShareSec(120.0, ROUTE_AVOIDED / 4.0, 0.5) == Approx(60.0));
    CHECK(ShareSec(120.0, 1.0, 1.0) == Approx(120.0));
    CHECK(ShareSec(120.0, ROUTE_AVOIDED * ROUTE_LEFT_LEAST / 2.0, 0.0) == Approx(60.0));
}

TEST_CASE("A gather is cut as far as what it avoids is worth", "[Bots][BotGatherSpare]")
{
    // Its danger is a third: the seconds of the cut are the spare ones' to pay.
    auto const third = [](std::size_t from, std::size_t to) { Part part = Square(from, to); part.Deaths /= 3.0; return part; };
    CHECK_FALSE(Best(4, 0.0, 1.0, third, Anywhere).Cuts());
    CHECK(Best(4, 100.0, 1.0, third, Anywhere).Cuts());
    // What a death costs the key pays for the cut of a dangerous one, in a key that has no second to spare too.
    CHECK(Best(4, 0.0, 1.0, Square, Anywhere).Cuts());
    CHECK(Best(4, -300.0, 1.0, Square, Anywhere).Cuts());
    Plan const two = Best(4, -300.0, 1.0, [](std::size_t from, std::size_t to) { Part part = Square(from, to); part.Sec += to - from == 1 ? 30.0 : 0.0; return part; }, Anywhere);
    CHECK(two.Ends == std::vector<std::size_t>{ 2, 4 });
    CHECK(two.Deaths == Approx(0.48));
    CHECK(two.WorstDeaths == Approx(0.24));
    CHECK(two.WholeDeaths == Approx(0.96));
    CHECK(two.ExtraSec() == Approx(20.0 + BETWEEN_SEC));
    CHECK(Best(4, 100.0, 1.0, Square, Anywhere).Ends == std::vector<std::size_t>{ 1, 2, 3, 4 });
}

TEST_CASE("The same cut of a gather that holds little is not worth its seconds", "[Bots][BotGatherSpare]")
{
    auto const little = [](std::size_t from, std::size_t to) { Part part = Square(from, to); part.Deaths /= 40.0; return part; };
    CHECK(Best(4, 100.0, 1.0, Square, Anywhere).Cuts());
    CHECK_FALSE(Best(4, 100.0, 1.0, little, Anywhere).Cuts());
}

TEST_CASE("Packs that come together are not parted, and a cut has to avoid something", "[Bots][BotGatherSpare]")
{
    CHECK(Best(4, 100.0, 1.0, Square, [](std::size_t before) { return before == 1; }).Ends == std::vector<std::size_t>{ 1, 4 });
    CHECK_FALSE(Best(4, 100.0, 1.0, Square, [](std::size_t) { return false; }).Cuts());
    CHECK_FALSE(Best(4, 100.0, 1.0, [](std::size_t from, std::size_t to) { return Part{ 0.05 * double(to - from), 20.0 }; }, Anywhere).Cuts());
    CHECK_FALSE(Best(0, 100.0, 1.0, Square, Anywhere).Cuts());
}

TEST_CASE("A pull waits for the running fight while the key can pay for it", "[Bots][BotGatherSpare]")
{
    CHECK(Waits(0.8, 0.3, 90.0, 100.0, 1.0));
    CHECK_FALSE(Waits(0.8, 0.3, 105.0, 100.0, 1.0));    // it saves more than the key can spare, and more than the deaths would cost
    CHECK_FALSE(Waits(0.4, 0.35, 5.0, 20.0, 1.0));      // it adds next to nothing
    // Nothing to spare: the avoided half of a death would cost the key 60 s.
    CHECK(Waits(0.8, 0.3, 55.0, 0.0, 1.0));
    CHECK(Waits(0.8, 0.3, 55.0, -400.0, 1.0));
    CHECK_FALSE(Waits(0.8, 0.3, 65.0, -400.0, 1.0));
    CHECK_FALSE(Waits(0.0, 0.0, 0.0, 100.0, 1.0));
}

TEST_CASE("A tank's death costs the key more than another's", "[Bots][BotGatherSpare]")
{
    CHECK(CostSec(0.5, 0.0) == Approx(0.5 * BotGatherProjection::FIRST_DEATH_SEC));
    CHECK(CostSec(0.5, 0.5) == Approx(0.5 * BotGatherProjection::TANK_DEATH_SEC));
    CHECK(CostSec(0.5, 0.9) == Approx(0.5 * BotGatherProjection::TANK_DEATH_SEC));
    // The cut costs 20 s and avoids 0.1 deaths: worth it when they are the tank's.
    auto const gather = [](double tank) { return [tank](std::size_t from, std::size_t to)
        { double const deaths = to - from == 2 ? 0.2 : 0.05; return Part{ deaths, to - from == 2 ? 60.0 : 38.0, deaths * tank }; }; };
    CHECK_FALSE(Best(2, -300.0, 1.0, gather(0.0), Anywhere).Cuts());
    Plan const cut = Best(2, -300.0, 1.0, gather(1.0), Anywhere);
    CHECK(cut.Cuts());
    CHECK(cut.TankDeaths == Approx(0.1));
    CHECK(cut.WholeTankDeaths == Approx(0.2));
}
