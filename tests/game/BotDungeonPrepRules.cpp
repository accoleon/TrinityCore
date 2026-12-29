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
#include "BotDungeonPrepRules.h"
#include <cmath>

using namespace BotDungeonPrepRules;

TEST_CASE("BotDungeonPrepRules: a dry healer short on mana is not held for", "[bots][dungeonprep]")
{
    // The key-start case: 44% mana, 95% health, no drink, not drinking.
    REQUIRE(HealerRegainsNoMana(44.0f, 95.0f, false, 0));
    // A drink in the bags or one up: the hold gives the mana back.
    REQUIRE_FALSE(HealerRegainsNoMana(44.0f, 95.0f, false, 20));
    REQUIRE_FALSE(HealerRegainsNoMana(44.0f, 95.0f, true, 0));
    // Health is the shortfall: the healer heals itself in the hold.
    REQUIRE_FALSE(HealerRegainsNoMana(80.0f, 40.0f, false, 0));
}

TEST_CASE("BotDungeonPrepRules: measured overlaps, their projected deaths against the arrival", "[bots][dungeonprep]")
{
    struct Case { double Projected; double Arrive; std::size_t Living; float Yd; };
    // Packs that were dead within seconds of the tank's arrival, in reference runs and in keys.
    for (Case const& one : { Case{ 8.0, 5.5, 4, 77.0f }, Case{ 12.0, 14.0, 4, 123.0f }, Case{ 14.0, 13.0, 8, 91.0f }, Case{ 10.0, 15.7, 7, 110.0f } })
        CHECK(FoughtHolds(one.Projected, one.Living, one.Arrive, one.Yd));
    // Packs that lived on beside the next one for half a minute and more.
    for (Case const& one : { Case{ 43.0, 13.4, 13, 94.0f }, Case{ 42.0, 12.3, 9, 86.0f }, Case{ 30.0, 13.9, 12, 97.0f }, Case{ 27.0, 12.4, 13, 87.0f }, Case{ 42.0, 15.9, 13, 111.0f },
        Case{ 23.0, 16.7, 12, 117.0f }, Case{ 24.0, 13.4, 12, 94.0f } })
        CHECK_FALSE(FoughtHolds(one.Projected, one.Living, one.Arrive, one.Yd));
}

TEST_CASE("BotDungeonPrepRules: how long the last creatures may live on before a boss that starts by a script", "[bots][dungeonprep]")
{
    REQUIRE(WalkOnSec(4.0f, 0.0f) == 4.0f);
    REQUIRE(WalkOnSec(4.0f, 5.0f) == 4.0f);
    REQUIRE(WalkOnSec(4.0f, 10.2f) > 8.6f);
    REQUIRE(WalkOnSec(4.0f, 10.2f) < 8.8f);
    REQUIRE(WalkOnSec(0.0f, 10.2f) == 0.0f);
    // Loa Speaker Nanea, 111 yd ahead, attacks 10.2 s after a member is within 50 yd of her place. The last creatures of the pull before live up to
    // twice as long as the damage they take as the puller leaves says: they are dead by then.
    float const attacksSec = (111.0f - 50.0f) / 7.0f + 10.2f;
    REQUIRE(2.0f * WalkOnSec(4.0f, 10.2f) < attacksSec);
    Leftover last;
    last.Creatures = 2;
    last.DeathSec = 8.0;
    last.HealersReady = true;
    REQUIRE_FALSE(LeavesLeftover(last, WalkOnSec(4.0f, 0.0f)));
    REQUIRE(LeavesLeftover(last, WalkOnSec(4.0f, 10.2f)));
    last.DeathSec = 9.0;
    REQUIRE_FALSE(LeavesLeftover(last, WalkOnSec(4.0f, 10.2f)));
}

TEST_CASE("BotDungeonPrepRules: the start area's edge on the way out", "[bots][keystone]")
{
    std::vector<BotDungeonPrepRules::Point2> const way = { { 4411.0f, -4920.0f }, { 4481.0f, -4912.0f } };
    BotDungeonPrepRules::Point2 const edge = BotDungeonPrepRules::EdgeOnWay(way, { 4417.0f, -4919.0f }, 44.0f);
    REQUIRE(std::hypot(edge.X - 4417.0f, edge.Y + 4919.0f) >= 44.0f);
    REQUIRE(std::hypot(edge.X - 4417.0f, edge.Y + 4919.0f) < 49.0f);
    REQUIRE(BotDungeonPrepRules::EdgeOnWay(way, { 4417.0f, -4919.0f }, 200.0f).X == 4481.0f);
    REQUIRE(BotDungeonPrepRules::EdgeOnWay({}, { 1.0f, 2.0f }, 44.0f).X == 1.0f);
}

TEST_CASE("Prep rules: healers below their ready line begin a boss beside a fight with the mana for it", "[botprep]")
{
    using namespace BotDungeonPrepRules;
    // nothing known of the boss: the fixed line
    CHECK(BossManaNeed({}) == BOSS_HEALER_MANA_PCT);
    CHECK(HealerTakesBoss(85.0f, {}));
    CHECK_FALSE(HealerTakesBoss(84.0f, {}));
    CHECK(BossManaNeed({ 7.3, 0.0, 0.0 }) == BOSS_HEALER_MANA_PCT);
    // The Hoardmonger at +20 with 27 s of its pack left: about 60 percent
    BossDemand const hoard20{ 7.3, 187.0, 27.0 };
    CHECK(BossManaNeed(hoard20) > 55.0f);
    CHECK(BossManaNeed(hoard20) < 65.0f);
    CHECK(HealerTakesBoss(66.0f, hoard20));
    // at +24 the fight costs more than any reserve leaves: the fixed line is the most that is asked
    CHECK(BossManaNeed({ 10.7, 255.0, 0.0 }) == BOSS_HEALER_MANA_PCT);
    CHECK_FALSE(HealerTakesBoss(78.0f, { 10.7, 255.0, 0.0 }));
    // a boss healed on the mana that comes back
    CHECK(HealerTakesBoss(50.0f, { 5.8, 215.0, 0.0 }));
    CHECK_FALSE(HealerTakesBoss(40.0f, { 5.8, 215.0, 0.0 }));
}

TEST_CASE("Prep rules: the mana a boss costs a second covers the measured fights", "[botprep]")
{
    using namespace BotDungeonPrepRules;
    // the boss's damage a second in percent of the party's health, and the most mana the healer was below its first strike's, a second
    struct { double Load, ManaPctS; } const fights[] = {
        { 10.7, 0.27 }, { 10.7, 0.29 }, { 10.7, 0.29 }, { 10.7, 0.24 }, { 10.7, 0.37 }, { 10.7, 0.21 }, { 7.3, 0.07 }, { 7.3, 0.07 }, { 7.3, 0.13 },
        { 7.3, 0.13 }, { 5.8, 0.04 }, { 5.8, 0.03 }, { 5.1, 0.09 }, { 5.1, 0.08 }, { 5.1, 0.05 }, { 4.0, 0.06 }, { 4.0, 0.05 },
        { 10.1, 0.26 }, { 7.8, 0.16 }, { 7.1, 0.09 }, { 5.5, 0.04 } };
    for (auto const& fight : fights)
        CHECK(BossManaPctS(fight.Load) >= fight.ManaPctS);
}

TEST_CASE("Prep rules: a member goes by a boon on its way to a gather's stand as the logged parties do", "[botprep]")
{
    using namespace BotDungeonPrepRules;
    struct Point { float X, Y; };
    auto const yd = [](Point a, Point b) { return std::hypot(a.X - b.X, a.Y - b.Y); };
    auto const pays = [&](Point member, Point boon, Point stand) { return BoonDetourPays(yd(member, boon), yd(boon, stand), yd(member, stand), 7.0f, 5.5f); };
    // Den of Nalorakk's two Warding Incenses and the stands of the first gather and of the ones in the snow valley.
    Point const dream{ 4330.2f, -5025.9f }, ramp{ 4188.2f, -5175.6f };
    for (Point const stand : { Point{ 4306.6f, -5086.8f }, Point{ 4304.1f, -5084.9f }, Point{ 4306.5f, -5100.9f }, Point{ 4308.1f, -5076.8f } })
        CHECK(pays({ 4303.0f, -4998.0f }, dream, stand));
    for (Point const stand : { Point{ 4253.2f, -5472.2f }, Point{ 4240.9f, -5454.7f }, Point{ 4258.9f, -5481.7f }, Point{ 4241.6f, -5438.6f } })
    {
        // from where The Hoardmonger dies
        CHECK(pays({ 4250.0f, -5240.0f }, ramp, stand));
        CHECK(pays({ 4265.0f, -5252.0f }, ramp, stand));
        // but not back through the dream
        CHECK_FALSE(pays({ 4250.0f, -5240.0f }, dream, stand));
    }
}

TEST_CASE("BotDungeonPrepRules: a healer that stays behind to drink leaves in time for the stand", "[bots][dungeonprep]")
{
    Rester rester;
    rester.ManaPct = 40.0f;
    rester.Drinking = true;
    rester.WaySec = 8.0f;
    rester.StandSec = 30.0f;
    // Short of the least mana it stays, however late that makes it: the puller waits, not the drink.
    CHECK(StepRest(rester) == RestStep::Drinks);
    rester.StandSec = 2.0f;
    CHECK(StepRest(rester) == RestStep::Drinks);
    CHECK(DrawWaitsForRester(false, rester));
    // With that mana it drinks on while there is time, and goes when its way takes what is left, short of the whole drink too.
    rester.ManaPct = 55.0f;
    rester.StandSec = 30.0f;
    CHECK(StepRest(rester) == RestStep::Drinks);
    CHECK_FALSE(DrawWaitsForRester(false, rester));
    rester.StandSec = 9.0f;
    CHECK(StepRest(rester) == RestStep::InTime);
    // It is let go before the puller would have to wait for it.
    CHECK_FALSE(DrawWaitsForRester(true, rester));
    // Before the tank has a draw it stays, but not out of the party's reach.
    rester.StandSec = -1.0f;
    rester.BehindYd = 60.0f;
    CHECK(StepRest(rester) == RestStep::Drinks);
    rester.BehindYd = 180.0f;
    CHECK(StepRest(rester) == RestStep::Far);
    // A creature on its way to it moves it at any mana.
    rester.ManaPct = 10.0f;
    rester.Safe = false;
    CHECK(StepRest(rester) == RestStep::Unsafe);
}

TEST_CASE("BotDungeonPrepRules: the draw waits for the drink and the way together", "[bots][dungeonprep]")
{
    Rester rester;
    rester.Drinking = true;
    rester.ManaPct = 12.0f;
    rester.WaySec = 10.0f;
    // 38 percent of its mana at 5 a second and 10 s of way against the seconds until the pack stands.
    rester.StandSec = 17.0f;
    CHECK(DrawWaitsForRester(false, rester));
    rester.StandSec = 18.0f;
    CHECK_FALSE(DrawWaitsForRester(false, rester));
    // One on its way drinks no more.
    rester.StandSec = 11.0f;
    CHECK_FALSE(DrawWaitsForRester(true, rester));
    rester.StandSec = 9.0f;
    CHECK(DrawWaitsForRester(true, rester));
}

TEST_CASE("BotDungeonPrepRules: the puller goes on ahead of a member that closes up on the way", "[bots][dungeonprep]")
{
    CHECK(GoesOnAhead(true, 44.0f, -1.0f));
    CHECK(GoesOnAhead(true, 44.0f, 80.0f));
    // The pull is nearer than the member: it would be fought without it.
    CHECK_FALSE(GoesOnAhead(true, 44.0f, 25.0f));
    CHECK_FALSE(GoesOnAhead(true, 90.0f, -1.0f));
    CHECK_FALSE(GoesOnAhead(false, 14.0f, -1.0f));
}
