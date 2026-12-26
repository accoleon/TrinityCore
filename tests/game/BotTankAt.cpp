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

TEST_CASE("Tank spots: the boss is brought beside an add that fights from where it stands", "[bottankat]")
{
    constexpr float StandYd = 7.0f;
    auto const anywhere = [](float, float) { return true; };
    auto const endYd = [](std::pair<float, float> boss, std::pair<float, float> spot, std::pair<float, float> add)
    {
        auto const [x, y] = BossEnd(boss, spot, StandYd);
        return std::hypot(x - add.first, y - add.second);
    };

    SECTION("the add most damage dealers fight, of equals the nearest")
    {
        REQUIRE(PickStillAdd({}, 0.0f, 0.0f) == -1);
        REQUIRE(PickStillAdd({ { 15.0f, 0.0f, 0 }, { 8.0f, 0.0f, 0 } }, 0.0f, 0.0f) == 1);
        REQUIRE(PickStillAdd({ { 15.0f, 0.0f, 2 }, { 8.0f, 0.0f, 1 } }, 0.0f, 0.0f) == 0);
    }
    SECTION("the boss stops short of its tank, and does not move for one within its reach")
    {
        REQUIRE((BossEnd({ 0.0f, 0.0f }, { 5.0f, 0.0f }, StandYd) == std::pair(0.0f, 0.0f)));
        REQUIRE(std::abs(BossEnd({ 0.0f, 0.0f }, { 17.0f, 0.0f }, StandYd).first - 10.0f) < 0.01f);
    }
    SECTION("an add 15 yd from the boss: the tank goes to it, the boss comes beside it")
    {
        std::pair<float, float> const boss{ 0.0f, 0.0f }, tank{ -5.0f, 0.0f }, add{ 15.0f, 0.0f };
        std::optional<std::pair<float, float>> const spot = BesideSpot(boss, tank, add, StandYd, anywhere);
        REQUIRE(spot.has_value());
        REQUIRE(endYd(boss, *spot, add) <= BesideYd + 0.1f);
        REQUIRE(std::hypot(spot->first - add.first, spot->second - add.second) <= 6.0f);
    }
    SECTION("a boss beside the add already keeps its tank where it stands")
    {
        std::pair<float, float> const tank{ -5.0f, 0.0f };
        REQUIRE((BesideSpot({ 0.0f, 0.0f }, tank, { 4.0f, 0.0f }, StandYd, anywhere) == tank));
    }
    SECTION("a spot nobody can stand at is not taken, and with none there is no order")
    {
        std::pair<float, float> const boss{ 0.0f, 0.0f }, tank{ -5.0f, 0.0f }, add{ 15.0f, 0.0f };
        auto const nearSide = [](float x, float) { return x <= 14.0f; };
        std::optional<std::pair<float, float>> const spot = BesideSpot(boss, tank, add, StandYd, nearSide);
        REQUIRE(spot.has_value());
        REQUIRE(spot->first <= 14.0f);
        REQUIRE(endYd(boss, *spot, add) < 9.0f);
        REQUIRE_FALSE(BesideSpot(boss, tank, add, StandYd, [](float, float) { return false; }).has_value());
    }
}

TEST_CASE("Tank spots: an add that still fights keeps the boss through a cast with a spot of its own", "[BotTankAt]")
{
    // the spot is one for a cast, the add fights
    CHECK(BotTankAt::StaysBeside(true, true));
    CHECK(BotTankAt::StaysBeside(false, true));
    CHECK(BotTankAt::StaysBeside(false, false));
    CHECK_FALSE(BotTankAt::StaysBeside(true, false));
}

TEST_CASE("Tank spots: the tank keeps its place at a boss until the creatures carried to him have come", "[BotTankAt]")
{
    using BotTankAt::Carried;
    using BotTankAt::Opening;
    SECTION("the pack runs at the tank as it strikes the boss from afar, and falls behind before he is there")
    {
        Opening opening;
        CHECK(opening.Keeps(0, Carried::There, false));
        CHECK(opening.Keeps(2000, Carried::Away, true));
        CHECK(opening.Keeps(6000, Carried::Away, true));
        CHECK_FALSE(opening.Keeps(6500, Carried::There, true));
        // The pack lags again on the way to the spot: the tank walks on.
        CHECK_FALSE(opening.Keeps(7000, Carried::Away, true));
    }
    SECTION("no longer than the opening lasts")
    {
        Opening opening;
        CHECK(opening.Keeps(Opening::OPENING_MS - 1, Carried::Away, true));
        CHECK_FALSE(opening.Keeps(Opening::OPENING_MS, Carried::Away, true));
    }
    SECTION("a boss without a carried pack is taken to its spot at once")
    {
        Opening opening;
        CHECK_FALSE(opening.Keeps(0, Carried::None, false));
    }
}
