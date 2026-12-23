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
#include <string>
#include "BotPassageRules.h"

using namespace BotPassageRules;
using Catch::Approx;

namespace
{
    std::vector<Point> const Way = { { 0, 0, 0 }, { 20, 0, 0 }, { 20, 10, 0, true }, { 50, 10, 0 } };

    Offer Shroud(uint32 readyMs = 0)
    {
        Offer of;
        of.Kind = Means::Conceal;
        of.Caster = true;
        of.ReadyMs = readyMs;
        of.LastsMs = 15000;
        of.WalkMs = 9000;
        return of;
    }

    Offer Bare(Means kind, bool clear, bool caster = false)
    {
        Offer of;
        of.Kind = kind;
        of.Clear = clear;
        of.Caster = caster;
        return of;
    }

    Reading Of(Step at, Means with, uint32 placed)
    {
        Reading of;
        of.At = at;
        of.With = with;
        of.WalkMs = 9000;
        of.Members = 5;
        of.Placed = placed;
        return of;
    }
}

TEST_CASE("BotPassageRules: a way is clear while every leg stays outside the creatures' radius", "[bots][passage]")
{
    REQUIRE(WayClear(Way, { { 10.0f, -18.0f, 16.5f } }));
    REQUIRE_FALSE(WayClear(Way, { { 10.0f, -16.0f, 16.5f } }));
    // Between two points, not only at them.
    REQUIRE_FALSE(WayClear(Way, { { 35.0f, 25.0f, 16.5f } }));
    REQUIRE(WayClear(Way, {}));
}

TEST_CASE("BotPassageRules: a member's progress runs along the way and its next point only advances", "[bots][passage]")
{
    REQUIRE(LengthOf(Way) == Approx(60.0f));
    REQUIRE(ProgressOf(Way, 1, 5.0f, 0.0f) == Approx(5.0f));
    REQUIRE(ProgressOf(Way, 3, 40.0f, 10.0f) == Approx(50.0f));
    REQUIRE(NextOf(Way, 1, 19.0f, 0.0f) == 2);
    REQUIRE(NextOf(Way, 1, 10.0f, 0.0f) == 1);
    REQUIRE(NextOf(Way, 3, 50.0f, 10.0f) == 3);
}

TEST_CASE("BotPassageRules: a member ahead of the last one waits, so the party stays inside the radius", "[bots][passage]")
{
    REQUIRE_FALSE(WaitsForLast(10.0f, 10.0f));
    REQUIRE_FALSE(WaitsForLast(18.0f, 10.0f));
    REQUIRE(WaitsForLast(18.5f, 10.0f));
}

TEST_CASE("BotPassageRules: the first means that serves is taken, none means a pull", "[bots][passage]")
{
    // The way is clear: nobody's cooldown is spent.
    REQUIRE(PickMeans({ Bare(Means::Walk, true), Shroud() }) == 0);
    REQUIRE(PickMeans({ Bare(Means::Walk, false), Shroud() }) == 1);
    // Closed for the walk, clear once one creature is held.
    REQUIRE(PickMeans({ Bare(Means::Walk, false), Bare(Means::Hold, true, true) }) == 1);
    REQUIRE(PickMeans({ Bare(Means::Walk, false), Bare(Means::Hold, true, false) }) == 2);

    Offer nobody = Shroud();
    nobody.Caster = false;
    REQUIRE(std::string(MissOf(nobody)) == "nobody");
    REQUIRE(PickMeans({ nobody }) == 1);
    REQUIRE(std::string(MissOf(Shroud(COOLDOWN_WAIT_MS))).empty());
    REQUIRE(std::string(MissOf(Shroud(COOLDOWN_WAIT_MS + 1))) == "cooldown");
    Offer longWalk = Shroud();
    longWalk.WalkMs = 13500;
    REQUIRE(std::string(MissOf(longWalk)) == "too_short");
    Offer tried = Shroud();
    tried.Tried = true;
    REQUIRE(std::string(MissOf(tried)) == "tried");
    REQUIRE(PickMeans({ tried, Bare(Means::Hold, true, true) }) == 1);
}

TEST_CASE("BotPassageRules: the party walks once everybody stands at the start and the means took effect", "[bots][passage]")
{
    REQUIRE(Judge(Of(Step::Gather, Means::Conceal, 4)) == Result::Going);
    REQUIRE(Judge(Of(Step::Gather, Means::Conceal, 5)) == Result::Next);
    Reading late = Of(Step::Gather, Means::Conceal, 4);
    late.StepMs = GATHER_MS;
    REQUIRE(Judge(late) == Result::TooLong);

    REQUIRE(Judge(Of(Step::Take, Means::Walk, 5)) == Result::Next);
    Reading take = Of(Step::Take, Means::Conceal, 5);
    REQUIRE(Judge(take) == Result::Going);
    take.Taken = true;
    REQUIRE(Judge(take) == Result::Next);
    take.Taken = false;
    take.StepMs = TAKES_MS + COOLDOWN_WAIT_MS;
    REQUIRE(Judge(take) == Result::TooLong);
}

TEST_CASE("BotPassageRules: a passage ends passed, woken, unconcealed or too long", "[bots][passage]")
{
    Reading walk = Of(Step::Walk, Means::Conceal, 4);
    REQUIRE(Judge(walk) == Result::Going);
    walk.Exposed = true;
    REQUIRE(Judge(walk) == Result::Unconcealed);
    // The concealment ending behind a party that is through is no failure.
    walk.Placed = 5;
    REQUIRE(Judge(walk) == Result::Passed);
    walk.Awake = true;
    REQUIRE(Judge(walk) == Result::Woken);

    Reading late = Of(Step::Walk, Means::Walk, 4);
    late.StepMs = late.WalkMs + WALK_SLACK_MS;
    REQUIRE(Judge(late) == Result::TooLong);
    Reading dead = Of(Step::Gather, Means::Walk, 3);
    dead.Dead = true;
    REQUIRE(Judge(dead) == Result::Died);
}

TEST_CASE("Passage: the concealment left over ends with the first fight after the passage", "[botpassage]")
{
    CHECK(BotPassageRules::EndsConcealment(true, true));
    CHECK_FALSE(BotPassageRules::EndsConcealment(true, false));
    CHECK_FALSE(BotPassageRules::EndsConcealment(false, true));
}

TEST_CASE("BotPassageRules: the party waits at the start for damage that would uncover a member", "[bots][passage]")
{
    CHECK_FALSE(WaitsForHurt(0, 0));
    CHECK(WaitsForHurt(3300, 0));
    // What outlasts the bound is not waited for, neither at once nor later.
    CHECK_FALSE(WaitsForHurt(SETTLE_MS + 1, 0));
    CHECK_FALSE(WaitsForHurt(5000, SETTLE_MS - 4000));
    // Damage without an end of its own ends when its pool is empty: up to the bound.
    CHECK(WaitsForHurt(HURTS_OPEN, 0));
    CHECK(WaitsForHurt(HURTS_OPEN, SETTLE_MS - 1));
    CHECK_FALSE(WaitsForHurt(HURTS_OPEN, SETTLE_MS));

    Reading placed = Of(Step::Gather, Means::Conceal, 5);
    placed.Unsettled = true;
    REQUIRE(Judge(placed) == Result::Going);
    placed.StepMs = GATHER_MS;
    REQUIRE(Judge(placed) == Result::TooLong);
    placed.Unsettled = false;
    REQUIRE(Judge(placed) == Result::Next);
}
