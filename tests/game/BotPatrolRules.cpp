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

#include "BotPatrolRules.h"

using namespace BotPatrolRules;

namespace
{
    // Path 24585501 of Den of Nalorakk at 2.5 yd/s from \a from on, for \a seconds.
    std::vector<TrackPoint> Course(std::size_t from, float seconds)
    {
        std::vector<Point> const nodes{ { 4161, -5116 }, { 4168, -5133 }, { 4194, -5152 }, { 4168, -5133 }, { 4161, -5116 }, { 4162, -5091 },
            { 4167, -5071 }, { 4162, -5091 } };
        std::vector<TrackPoint> track{ { nodes[from].X, nodes[from].Y, 0.0f } };
        while (track.back().Sec < seconds)
        {
            Point const next = nodes[++from % nodes.size()];
            track.push_back({ next.X, next.Y, track.back().Sec + std::hypot(next.X - track.back().X, next.Y - track.back().Y) / 2.5f });
        }
        return track;
    }
}

TEST_CASE("BotPatrolRules: a place on a track and on a way", "[bots][patrol]")
{
    std::vector<TrackPoint> const track{ { 0.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 4.0f }, { 10.0f, 0.0f, 6.0f } };
    REQUIRE(At(track, 2.0f).X == 5.0f);
    REQUIRE(At(track, 5.0f).X == 10.0f);
    REQUIRE(At(track, 99.0f).X == 10.0f);
    std::vector<Point> const way{ { 0.0f, 0.0f }, { 10.0f, 0.0f }, { 10.0f, 10.0f } };
    REQUIRE(LengthOf(way) == 20.0f);
    REQUIRE(Along(way, 15.0f).Y == 5.0f);
    REQUIRE(Along(way, -3.0f).X == 0.0f);
    REQUIRE(Along(way, 50.0f).Y == 10.0f);
}

TEST_CASE("BotPatrolRules: the party lets the patrol pass, or walks when a wait gains nothing", "[bots][patrol]")
{
    // From route pull 12's pack across the patrol's path to the Salmon Pool.
    std::vector<Point> const way{ { 4125.0f, -5100.0f }, { 4219.0f, -5088.0f } };
    float const reach = 21.5f;
    // It walks towards the far end of its path: the way is free.
    REQUIRE(WalkDelay(way, 7.0f, 12.0f, Course(1, 200.0f), reach, 20) == 0);
    // It crosses the way: some start within a lap is free, and the wait found is the shortest.
    bool waited = false, hopeless = false;
    for (std::size_t from = 0; from < 8; ++from)
    {
        std::vector<TrackPoint> const track = Course(from, 200.0f);
        int32 const delay = WalkDelay(way, 7.0f, 12.0f, track, reach, 20);
        if (delay > 0)
        {
            waited = true;
            REQUIRE(Meets(way, 7.0f, 12.0f, track, reach, 0.0f));
            REQUIRE(Meets(way, 7.0f, 12.0f, track, reach, float(delay - 1)));
            REQUIRE_FALSE(Meets(way, 7.0f, 12.0f, track, reach, float(delay)));
        }
        hopeless = hopeless || delay < 0;
    }
    REQUIRE((waited || hopeless));
    // A patrol that walks to where the party stands is not waited for.
    std::vector<TrackPoint> const comes{ { 60.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 10.0f } };
    REQUIRE(WalkDelay({ { 0.0f, 0.0f }, { 60.0f, 0.0f } }, 7.0f, 0.0f, comes, 15.0f, 20) == -1);
    // One that crosses far ahead of the party is.
    std::vector<TrackPoint> const crosses{ { 40.0f, -20.0f, 0.0f }, { 40.0f, 60.0f, 16.0f } };
    REQUIRE(WalkDelay({ { 0.0f, 0.0f }, { 60.0f, 0.0f } }, 7.0f, 0.0f, crosses, 15.0f, 20) > 0);
    REQUIRE_FALSE(Meets({}, 7.0f, 0.0f, crosses, 15.0f, 0.0f));
}

TEST_CASE("BotPatrolRules: when the wait before a pull ends", "[bots][patrol]")
{
    REQUIRE(WaitEnds(true, 40000, 40000, false, false));
    REQUIRE_FALSE(WaitEnds(true, 39000, 40000, true, false));
    REQUIRE_FALSE(WaitEnds(false, 90000, 40000, true, true));
    REQUIRE(WaitEnds(true, 15000, 40000, true, true));
    REQUIRE(WaitEnds(true, 20000, 40000, false, true));
    REQUIRE_FALSE(WaitEnds(true, 19000, 40000, false, true));
}

TEST_CASE("BotPatrolRules: a stand clear of a patrol's walk for the fight's length", "[bots][patrol]")
{
    // The members' spread and the patrol's own sight, or the area damage round the creatures at the tank: the farther counts.
    REQUIRE(StandReach(7.5f, 8.0f, 12.0f, 18.0f, 3.0f) == 33.0f);
    REQUIRE(StandReach(24.0f, 8.0f, 12.0f, 18.0f, 3.0f) == 35.0f);

    auto const sees = [](TrackPoint const&) { return true; };
    std::vector<TrackPoint> const track{ { 0.0f, 100.0f, 0.0f, 5.0f }, { 0.0f, 0.0f, 40.0f, 5.0f }, { 0.0f, 100.0f, 80.0f, 25.0f } };
    REQUIRE(PlaceAt(track, 60.0f).Z == 15.0f);
    // It comes within 20 yd of the origin at 32 s: a fight over by then is clear of it, a longer one is not.
    REQUIRE(FirstReach(track, 0.0f, 0.0f, 20.0f, 0.0f, 31.0f, sees) == -1.0f);
    REQUIRE(FirstReach(track, 0.0f, 0.0f, 20.0f, 0.0f, 60.0f, sees) == 32.0f);
    // A stand taken after it left again is clear, one taken while it is near is not.
    REQUIRE(FirstReach(track, 0.0f, 0.0f, 20.0f, 49.0f, 80.0f, sees) == -1.0f);
    REQUIRE(FirstReach(track, 0.0f, 0.0f, 20.0f, 41.0f, 80.0f, sees) == 41.0f);
    // A patrol that never sees the stand does not reach it, nor one without a walk.
    REQUIRE(FirstReach(track, 0.0f, 0.0f, 20.0f, 0.0f, 60.0f, [](TrackPoint const&) { return false; }) == -1.0f);
    REQUIRE(FirstReach({}, 0.0f, 0.0f, 20.0f, 0.0f, 60.0f, sees) == -1.0f);

    REQUIRE(Roams(track, 10.0f));
    REQUIRE_FALSE(Roams({ { 0.0f, 0.0f, 0.0f }, { 5.0f, 5.0f, 3.0f }, { 0.0f, 0.0f, 6.0f } }, 10.0f));
    REQUIRE_FALSE(Roams({}, 10.0f));

    REQUIRE(PickStand({ 12.0f, -1.0f, -1.0f }) == 1);
    REQUIRE(PickStand({ 12.0f, 40.0f, 40.0f }) == 1);
    REQUIRE(PickStand({}) == 0);
}

TEST_CASE("BotPatrolRules: a stand 18 yd off the patrol's walk is moved, one 35 yd off is kept", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&) { return true; };
    float const reach = StandReach(7.5f, 8.0f, 12.0f, 18.0f, 3.0f);
    for (std::size_t from = 0; from < 8; ++from)
    {
        std::vector<TrackPoint> const track = Course(from, 200.0f);
        REQUIRE(FirstReach(track, 4164.9f, -5152.7f, reach, 0.0f, 100.0f, sees) >= 0.0f);
        REQUIRE(FirstReach(track, 4152.0f, -5165.0f, reach, 0.0f, 100.0f, sees) == -1.0f);
    }
}

TEST_CASE("BotPatrolRules: a patrol far from the tank and near the gather's stand is watched", "[bots][patrol]")
{
    // The first gather of Den of Nalorakk is planned at the gate; the patrol of path 24585500 walks past its stand.
    Point const gate{ 4349.8f, -4951.1f }, stand{ 4303.0f, -5033.0f };
    REQUIRE(Watched({ 4297.0f, -5113.0f }, gate, stand, 120.0f));
    REQUIRE_FALSE(Watched({ 4297.0f, -5113.0f }, gate, gate, 120.0f));
    REQUIRE(Watched({ 4340.0f, -4900.0f }, gate, stand, 120.0f));
    REQUIRE_FALSE(Watched({ 4142.0f, -5105.0f }, gate, stand, 120.0f));
}

TEST_CASE("BotPatrolRules: a patrol that meets the party's walk or its stand comes to the gather", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    auto const comes = [&](GatherCourse const& course, std::vector<TrackPoint> const& track, float walk = 16.5f, float stand = 24.5f)
    {
        return Comes(course, track, walk, stand, { 8.0f, 6.0f, 4.0f }, sees);
    };
    GatherCourse course;
    course.Add(0.0f, 0.0f, 0.0f);
    course.Add(40.0f, 0.0f, 0.0f);
    course.LeadYd = course.Yards();
    course.Add(140.0f, 0.0f, 0.0f);
    course.FightSec = 60.0f;
    REQUIRE(course.Yards() == 140.0f);
    // One that stands on the way is met, one 30 yd off it is not, one 20 yd from the stand is noticed by the spread party there.
    CHECK(comes(course, { { 90.0f, 10.0f, 0.0f } }).Chance == 1.0f);
    CHECK(comes(course, { { 90.0f, 30.0f, 0.0f } }).Chance == 0.0f);
    CHECK(comes(course, { { 155.0f, 13.0f, 0.0f } }).Chance == 1.0f);
    CHECK(comes(course, { { 155.0f, 25.0f, 0.0f } }).Chance == 0.0f);
    // One that crosses the way ahead of a slow tank and is met by a fast one comes with a part of the chance.
    Coming const some = comes(course, { { 90.0f, 0.0f, 0.0f }, { 90.0f, 0.0f, 10.0f }, { 90.0f, 60.0f, 13.0f } });
    CHECK(some.Chance > 0.0f);
    CHECK(some.Chance < 1.0f);
    // The last members pass later than the tank: one that comes to the way behind it meets them.
    std::vector<TrackPoint> const behind = { { 40.0f, 60.0f, 0.0f }, { 40.0f, 60.0f, 12.0f }, { 40.0f, 0.0f, 14.0f }, { 40.0f, 60.0f, 16.0f } };
    GatherCourse fast = course;
    CHECK(Comes(fast, behind, 16.5f, 24.5f, { 8.0f }, sees).Chance == 0.0f);
    fast.TailYd = 80.0f;
    CHECK(Comes(fast, behind, 16.5f, 24.5f, { 8.0f }, sees).Chance == 1.0f);
    // It arrives counted from the first contact, and one that comes after the fight does not come.
    std::vector<TrackPoint> const late = { { 140.0f, 80.0f, 0.0f }, { 140.0f, 80.0f, 40.0f }, { 140.0f, 0.0f, 48.0f } };
    CHECK(Comes(course, late, 16.5f, 24.5f, { 8.0f }, sees).Sec == Catch::Approx(41.0f).margin(1.0));
    course.FightSec = 30.0f;
    CHECK(Comes(course, late, 16.5f, 24.5f, { 8.0f }, sees).Chance == 0.0f);
    // Nothing comes that has no sight of the party.
    CHECK(Comes(course, { { 90.0f, 10.0f, 0.0f } }, 16.5f, 24.5f, { 8.0f }, [](TrackPoint const&, TrackPoint const&) { return false; }).Chance == 0.0f);
}

TEST_CASE("BotPatrolRules: a creature beside the stand is woken the likelier the nearer it stands", "[bots][patrol]")
{
    CHECK(WakeChance(10.0f, 16.5f, 8.0f, 18.0f) == 1.0f);
    CHECK(WakeChance(26.0f, 16.5f, 8.0f, 18.0f) == 0.0f);
    CHECK(WakeChance(18.0f, 16.5f, 8.0f, 18.0f) > WakeChance(22.0f, 16.5f, 8.0f, 18.0f));
}
