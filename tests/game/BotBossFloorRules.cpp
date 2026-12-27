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
#include "BotBossFloorRules.h"
#include <cmath>

using namespace BotBossFloorRules;

namespace
{
    // The Sentinel of Winter's floor, the pack's stand 45 yd of walk before it, and its spot.
    constexpr Floor Arena{ { 4582.0f, -5210.0f }, 29.0f };
    constexpr Point Stand{ 4559.1f, -5248.7f };
    constexpr Point Boss{ 4587.1f, -5213.5f };

    float Yd(Point const& a, Point const& b) { return std::hypot(a.X - b.X, a.Y - b.Y); }
}

TEST_CASE("Boss floor rules: how far a member is off the floor", "[botbossfloor]")
{
    CHECK(OutYd(Arena, Arena.Centre) == 0.0f);
    CHECK(OutYd(Arena, { 4582.0f, -5239.0f }) == 0.0f);
    CHECK(OutYd(Arena, Stand) > 15.0f);
    CHECK(OutYd(Arena, Stand) < 17.0f);
}

TEST_CASE("Boss floor rules: the members' place is on the floor, on the pack's side", "[botbossfloor]")
{
    std::vector<Point> const places = Places(Arena, Stand);
    REQUIRE(places.size() == BEARINGS * std::size(RINGS_IN_YD));
    for (Point const& place : places)
        CHECK(OutYd(Arena, place) == 0.0f);
    // The first is the nearest of its ring to the stand, and each further one of that ring is no nearer.
    for (std::size_t i = 1; i < BEARINGS; ++i)
        CHECK(Yd(places[i], Stand) >= Yd(places[i - 1], Stand) - 0.01f);
    // A healer there reaches the puller at the stand, and a member a wait radius beside the place still stands on the floor.
    CHECK(Yd(places.front(), Stand) < 30.0f);
    CHECK(Yd(places.front(), Arena.Centre) + 6.0f <= Arena.Radius);
    CHECK(Yd(places.front(), Boss) > 20.0f);
    // Every place of the inner ring comes before the outer one's.
    CHECK(Yd(places[BEARINGS - 1], Arena.Centre) < Yd(places[BEARINGS], Arena.Centre) - 2.0f);
}

TEST_CASE("Boss floor rules: the place keeps what the members lay and call from the waiting boss", "[botbossfloor]")
{
    // The boss notices a member at 16.5 yd; a healing area of 13 yd strikes its body of 6 yd at 19 yd, and a phoenix appears 3 yd beside its mage.
    CHECK(KeepYd(16.5f, 0.0f, 0.0f) == 17.5f);
    CHECK(KeepYd(16.5f, 20.5f, 0.0f) == 21.5f);
    CHECK(KeepYd(16.5f, 0.0f, 19.6f) == Catch::Approx(20.6f));
    constexpr Floor Round{ { 4587.5f, -5209.5f }, 30.0f };
    std::vector<Point> const places = Places(Round, Stand);
    float const nearYd = Yd(places.front(), Boss);
    CHECK(nearYd == Catch::Approx(18.65f).margin(0.2f));
    // A party that lays nothing goes where it always did.
    std::vector<Point> const plain = KeptFirst(places, Stand, Boss, 17.5f);
    CHECK(Yd(plain.front(), places.front()) == 0.0f);
    // The others go to the outer ring on the stand's side, not round the floor.
    std::vector<Point> const kept = KeptFirst(places, Stand, Boss, 21.5f);
    REQUIRE(kept.size() == places.size());
    CHECK(Yd(kept.front(), Boss) >= 21.5f);
    CHECK(Yd(kept.front(), Stand) < Yd(places.front(), Stand));
    CHECK(OutYd(Round, kept.front()) == 0.0f);
    // No place keeps that far: they are looked at as they come.
    CHECK(Yd(KeptFirst(places, Stand, Boss, 90.0f).front(), places.front()) == 0.0f);
    CHECK(KeptFirst({}, Stand, Boss, 20.0f).empty());
}

TEST_CASE("Boss floor rules: a floor smaller than the rings has no place", "[botbossfloor]")
{
    CHECK(Places({ { 0.0f, 0.0f }, 5.0f }, { 20.0f, 0.0f }).empty());
    CHECK(Places({ { 0.0f, 0.0f }, 7.0f }, { 20.0f, 0.0f }).size() == BEARINGS);
}

TEST_CASE("Boss floor rules: a member is in time when it is on the floor before the first strike", "[botbossfloor]")
{
    // The puller begins a boss 45 yd away from 30 yd.
    float const begin = BeginSec(45.0f, 30.0f, 7.5f);
    CHECK(begin == 2.0f);
    CHECK(BeginSec(20.0f, 30.0f, 7.5f) == 0.0f);
    CHECK(InTime(0.0f, 7.0f, 0.0f, 0.0f));
    CHECK(InTime(20.0f, 7.0f, begin, 1.5f));
    CHECK_FALSE(InTime(23.0f, 7.0f, begin, 1.5f));
    // Members 47 to 96 yd from the centre at the pull, as the carried pulls had them.
    CHECK_FALSE(InTime(47.0f - 29.0f, 7.0f, 0.0f, 1.5f));
    CHECK_FALSE(InTime(96.0f - 29.0f, 7.0f, begin, 1.5f));
    // A strike without a period in its data leaves no time.
    CHECK_FALSE(InTime(1.0f, 7.0f, 0.0f, 0.0f));
}

TEST_CASE("Boss floor rules: when the puller begins the boss", "[botbossfloor]")
{
    // A floor that hurts nobody: at once, wherever the members are.
    CHECK(AnswerOf(false, false, 4, 0) == Answer::Begins);
    CHECK(AnswerOf(false, true, 4, 0) == Answer::Begins);
    CHECK(AnswerOf(false, true, 0, 0) == Answer::Begins);
    CHECK(AnswerOf(false, true, 4, WAIT_MS) == Answer::Begins);
    // No place on a floor that hurts: the pack is fought where it stands.
    CHECK(AnswerOf(true, false, 0, 0) == Answer::Refused);
    CHECK(AnswerOf(true, true, 0, 0) == Answer::Begins);
    CHECK(AnswerOf(true, true, 1, 0) == Answer::Waits);
    CHECK(AnswerOf(true, true, 1, WAIT_MS - 1) == Answer::Waits);
    CHECK(AnswerOf(true, true, 1, WAIT_MS) == Answer::Refused);
    // A door is waited for longer.
    CHECK(AnswerOf(true, true, 1, WAIT_MS, DOOR_WAIT_MS) == Answer::Waits);
    CHECK(AnswerOf(true, true, 1, DOOR_WAIT_MS, DOOR_WAIT_MS) == Answer::Refused);
    // The last one arrives as the wait runs out.
    CHECK(AnswerOf(true, true, 0, WAIT_MS) == Answer::Begins);
}

TEST_CASE("Boss floor rules: a boss is begun from the puller's opener to its fight", "[botbossfloor]")
{
    CHECK_FALSE(Begun(-1, false));
    CHECK(Begun(0, false));
    // The opener's flight, 0.7 to 0.8 s, and the longest one waited for.
    CHECK(Begun(800, false));
    CHECK(Begun(int(BEGUN_MS) - 1, false));
    CHECK_FALSE(Begun(int(BEGUN_MS), false));
    CHECK_FALSE(Begun(800, true));
}

TEST_CASE("Boss floor rules: a melee member strikes from the floor or not at all", "[botbossfloor]")
{
    // A creature on the floor, and one a step outside it that the member reaches from the rim.
    CHECK(StruckFromFloor(0.0f, 5.8f));
    CHECK(StruckFromFloor(4.8f, 5.8f));
    CHECK_FALSE(StruckFromFloor(5.0f, 5.8f));
    // The casters of the carried pack as the boss is begun: 21 and 37 yd past the blizzard's edge.
    CHECK_FALSE(StruckFromFloor(OutYd(Arena, { 4547.5f, -5258.5f }), 6.3f));
    CHECK_FALSE(StruckFromFloor(OutYd(Arena, { 4545.5f, -5265.5f }), 6.3f));
    // Pack creatures that came in to the puller at its place.
    CHECK(StruckFromFloor(OutYd(Arena, { 4567.0f, -5224.7f }), 6.3f));
    // A creature on the floor is struck however short the reach is.
    CHECK(StruckFromFloor(0.0f, 0.0f));
    CHECK_FALSE(StruckFromFloor(0.5f, 1.0f));
}

TEST_CASE("BotBossFloorRules: the party keeps to the ground round a boss on the way to it and as its fight opens", "[Bots]")
{
    using namespace BotBossFloorRules;
    CHECK(OpensRound(false, -1));
    CHECK(OpensRound(true, 0));
    CHECK(OpensRound(true, ROUND_MS - 1));
    CHECK_FALSE(OpensRound(true, ROUND_MS));
    CHECK_FALSE(OpensRound(true, -1));
}
