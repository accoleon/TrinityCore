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

#include "BotTankAt.h"

using namespace BotTankAt;

namespace
{
    constexpr uint32 BOSS = 244100;
    constexpr uint32 SQUALL = 1235623;
    constexpr uint32 FROSTSPIKE = 1235783;

    std::vector<Rule> const Cycle =
    {
        { BOSS, 1.0f, 0.0f, 100.0f, 0.0f, SQUALL, 13000 },
        { BOSS, 2.0f, 0.0f, 100.0f, 0.0f, FROSTSPIKE, 10000 },
        { BOSS, 3.0f, 0.0f, 100.0f, 0.0f, 0, 0 }
    };

    float At(std::vector<CastDue> const& due)
    {
        Rule const* const rule = Pick(Cycle, BOSS, 50.0f, due);
        return rule ? rule->X : 0.0f;
    }
}

TEST_CASE("BotTankAt::Pick keeps a spot to its health band", "[BotTankAt]")
{
    std::vector<Rule> const rules = { { BOSS, 1.0f, 0.0f, 100.0f, 90.0f, 0, 0 }, { BOSS, 2.0f, 0.0f, 90.0f, 70.0f, 0, 0 } };
    REQUIRE(Pick(rules, BOSS, 100.0f, {}) == &rules[0]);
    CHECK(Pick(rules, BOSS, 90.1f, {}) == &rules[0]);
    CHECK(Pick(rules, BOSS, 90.0f, {}) == &rules[1]);
    CHECK(Pick(rules, BOSS, 70.0f, {}) == nullptr);
    CHECK(Pick(rules, 1, 95.0f, {}) == nullptr);
    CHECK(Pick({}, BOSS, 95.0f, {}) == nullptr);
}

TEST_CASE("BotTankAt::Pick keeps a band's spot past its end until the cast the end calls for has begun", "[BotTankAt]")
{
    constexpr uint32 MARK = 1309912;
    std::vector<Rule> const rules = { { BOSS, 1.0f, 0.0f, 100.0f, 90.0f, 0, 0 }, { BOSS, 1.0f, 0.0f, 90.0f, 70.0f, MARK, 40000 },
        { BOSS, 2.0f, 0.0f, 90.0f, 70.0f, 0, 0 } };
    CHECK(Pick(rules, BOSS, 87.0f, { { MARK, 9000 } }) == &rules[1]);
    CHECK(Pick(rules, BOSS, 85.0f, { { MARK, 1300 } }) == &rules[1]);
    CHECK(Pick(rules, BOSS, 85.0f, {}) == &rules[2]);
}

TEST_CASE("BotTankAt::Pick follows the boss's casts through a cycle", "[BotTankAt]")
{
    CHECK(At({ { SQUALL, 13000 }, { FROSTSPIKE, 25200 } }) == 1.0f);     // the pull
    CHECK(At({ { SQUALL, 0 }, { FROSTSPIKE, 11000 } }) == 1.0f);         // the Squall is cast
    CHECK(At({ { FROSTSPIKE, 9200 } }) == 2.0f);                         // after it
    CHECK(At({ { FROSTSPIKE, 0 } }) == 2.0f);                            // the Frostspike is cast
    CHECK(At({}) == 3.0f);                                               // no Squall is due
    CHECK(At({ { SQUALL, 25500 }, { FROSTSPIKE, 37700 } }) == 3.0f);     // the storm has scheduled the next cycle
}

TEST_CASE("BotTankAt::ReadsCasts and SpotNear", "[BotTankAt]")
{
    CHECK(ReadsCasts(Cycle, BOSS));
    CHECK_FALSE(ReadsCasts(Cycle, 1));
    CHECK_FALSE(ReadsCasts({ Cycle[2] }, BOSS));
    CHECK(SpotNear(Cycle, 2.4f, 0.0f, 1.0f) == &Cycle[1]);
    CHECK(SpotNear(Cycle, 2.4f, 3.0f, 2.0f) == nullptr);
    CHECK(SpotNear({}, 0.0f, 0.0f, 100.0f) == nullptr);
}

TEST_CASE("BotTankAt::PickClear takes the other spot for the same cast while the first is occupied", "[BotTankAt]")
{
    std::vector<Rule> const rules =
    {
        { BOSS, 1.0f, 0.0f, 100.0f, 0.0f, SQUALL, 13000 },
        { BOSS, 2.0f, 0.0f, 100.0f, 0.0f, SQUALL, 13000 },
        { BOSS, 3.0f, 0.0f, 100.0f, 0.0f, 0, 0 }
    };
    std::vector<CastDue> const due = { { SQUALL, 5000 } };
    auto const at = [&](float first, float second, float held, std::vector<CastDue> const& casts)
    {
        return PickClear(rules, BOSS, 50.0f, casts, [&](float x, float) { return x == 1.0f ? first : second; }, 15.0f, held, 0.0f)->X;
    };
    CHECK(at(15.0f, 15.0f, 0.0f, due) == 1.0f);
    CHECK(at(4.0f, 15.0f, 0.0f, due) == 2.0f);
    CHECK(at(15.0f, 15.0f, 2.0f, due) == 2.0f);     // the tank is on its way there
    CHECK(at(15.0f, 4.0f, 2.0f, due) == 1.0f);
    CHECK(at(4.0f, 9.0f, 0.0f, due) == 2.0f);       // neither is clear: the clearer one
    CHECK(at(0.0f, 0.0f, 0.0f, {}) == 3.0f);        // no cast is due, and a lone rule is not asked for its spot
    CHECK(PickClear({}, BOSS, 50.0f, due, [](float, float) { return 0.0f; }, 15.0f, 0.0f, 0.0f) == nullptr);
}

TEST_CASE("BotTankAt: a shorter lead is the way's next leg, and a cast whose spots are taken lets the tank go", "[BotTankAt]")
{
    std::vector<Rule> const rules =
    {
        { BOSS, 1.0f, 0.0f, 100.0f, 0.0f, SQUALL, 13000 },
        { BOSS, 2.0f, 0.0f, 100.0f, 0.0f, SQUALL, 3500 },
        { BOSS, 3.0f, 0.0f, 100.0f, 0.0f, 0, 0 }
    };
    auto const at = [&](std::vector<CastDue> const& casts)
    {
        return PickClear(rules, BOSS, 50.0f, casts, [](float, float) { return 15.0f; }, 15.0f, 1.0f, 0.0f)->X;
    };
    CHECK(at({ { SQUALL, 9000 } }) == 1.0f);
    CHECK(at({ { SQUALL, 3500 } }) == 2.0f);
    CHECK(at({ { SQUALL, 0 } }) == 2.0f);
    CHECK(at({ { SQUALL, 0, true } }) == 3.0f);
}

TEST_CASE("Tank spots: the tank walks only while the boss comes along", "[bottankat]")
{
    // rooted, chases its tank, casting, the spot is one for a cast
    REQUIRE(BotTankAt::Follows(false, true, false, false));
    REQUIRE_FALSE(BotTankAt::Follows(true, true, false, false));
    REQUIRE_FALSE(BotTankAt::Follows(false, false, false, false));
    REQUIRE_FALSE(BotTankAt::Follows(false, false, false, true));
    REQUIRE_FALSE(BotTankAt::Follows(false, true, true, false));
    REQUIRE(BotTankAt::Follows(false, true, true, true));
}
