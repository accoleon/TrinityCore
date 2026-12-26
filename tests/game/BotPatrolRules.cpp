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
    REQUIRE(WaitEnds(true, true, 40000, 40000, false, false));
    REQUIRE_FALSE(WaitEnds(true, true, 39000, 40000, true, false));
    REQUIRE_FALSE(WaitEnds(false, false, 90000, 40000, true, true));
    REQUIRE(WaitEnds(true, true, 15000, 40000, true, true));
    REQUIRE(WaitEnds(true, true, 20000, 40000, false, true));
    REQUIRE_FALSE(WaitEnds(true, true, 19000, 40000, false, true));
    // Out of reach, it walks toward the fight: gone on with when half of the pull is over before it is there.
    REQUIRE(WaitEnds(false, true, 20593, 35000, false, true));
    REQUIRE_FALSE(WaitEnds(false, true, 17000, 35000, false, true));
    REQUIRE_FALSE(WaitEnds(false, true, 20593, 35000, false, false));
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

namespace
{
    constexpr float AGGRO = 16.5f;
    constexpr float NOTICE = NoticeReach(AGGRO, 8.0f, 3.0f);
    constexpr float REACH = StandReach(AGGRO, 8.0f, 12.0f, 18.0f, 3.0f);
    constexpr float FIGHT_SEC = 122.0f;     // the walk to the last pack and the projected fight

    // The walk of path 24585501 with its halts, from (4165.8, -5125.0) northwards.
    std::vector<TrackPoint> TracedPatrol(float seconds)
    {
        struct Node { float X, Y, HaltSec; };
        std::vector<Node> const nodes{ { 4161.4f, -5116.5f, 0.0f }, { 4167.6f, -5133.2f, 0.0f }, { 4194.3f, -5151.5f, 5.3f }, { 4167.6f, -5133.2f, 0.0f },
            { 4161.4f, -5116.5f, 0.0f }, { 4162.1f, -5090.8f, 0.0f }, { 4167.0f, -5071.4f, 5.3f }, { 4162.1f, -5090.8f, 0.0f } };
        std::vector<TrackPoint> track{ { 4165.8f, -5125.0f, 0.0f } };
        for (std::size_t next = 4; track.back().Sec < seconds; next = (next + 1) % nodes.size())
        {
            Node const& node = nodes[next];
            track.push_back({ node.X, node.Y, track.back().Sec + std::hypot(node.X - track.back().X, node.Y - track.back().Y) / 2.5f });
            if (node.HaltSec > 0.0f)
                track.push_back({ node.X, node.Y, track.back().Sec + node.HaltSec });
        }
        return track;
    }
    auto const Sees = [](TrackPoint const&) { return true; };
    float NoticedAt(std::vector<TrackPoint> const& track, Point at, float fromSec = 0.0f, float toSec = FIGHT_SEC)
    {
        return FirstReach(track, at.X, at.Y, NOTICE, fromSec, toSec, Sees);
    }
}

TEST_CASE("BotPatrolRules: a gather beside a patrol's walk is fought at its last pack, not where the draw was cast", "[bots][patrol]")
{
    std::vector<TrackPoint> const track = TracedPatrol(200.0f);
    Point const lastPack{ 4125.6f, -5127.4f }, walkingOne{ 4131.6f, -5117.9f }, moved{ 4126.6f, -5117.9f }, drawnFrom{ 4146.8f, -5128.5f },
        firstStep{ 4132.7f, -5127.7f }, effigy{ 4144.3f, -5124.6f }, joinedAt{ 4153.1f, -5116.6f };

    // The projection had the fight at the place of a creature that walks a path itself, or beside it: nothing comes there.
    REQUIRE(FirstReach(track, walkingOne.X, walkingOne.Y, REACH, 0.0f, FIGHT_SEC, Sees) >= 0.0f);
    REQUIRE(FirstReach(track, moved.X, moved.Y, REACH, 0.0f, FIGHT_SEC, Sees) == -1.0f);
    // The last pack's own place is clear for the whole fight; where the tank stopped and where it followed the effigies is not.
    REQUIRE(FirstReach(track, lastPack.X, lastPack.Y, REACH, 0.0f, FIGHT_SEC, Sees) == -1.0f);
    REQUIRE(NoticedAt(track, drawnFrom, 31.0f) >= 31.0f);
    REQUIRE(NoticedAt(track, drawnFrom, 31.0f) <= 50.0f);
    REQUIRE(NoticedAt(track, joinedAt, 60.0f) >= 70.0f);
    REQUIRE(NoticedAt(track, joinedAt, 60.0f) <= 90.0f);

    // From the clear place no step leads to the effigy near the walk; from the walk every step to the clear place is taken.
    float const clear = NoticedAt(track, firstStep, 35.0f);
    REQUIRE(clear == -1.0f);
    REQUIRE_FALSE(StepKeepsClear(clear, NoticedAt(track, effigy, 35.0f), false));
    REQUIRE_FALSE(StepKeepsClear(clear, NoticedAt(track, effigy, 35.0f), true));
    REQUIRE(StepKeepsClear(NoticedAt(track, drawnFrom, 31.0f), NoticedAt(track, lastPack, 31.0f), false));

    // A fight held where the draw was cast has the patrol among its joiners.
    Nearest const near = NearestOf(track, drawnFrom.X, drawnFrom.Y, 31.0f, FIGHT_SEC, Sees);
    REQUIRE(StandChance(near.Yd, AGGRO + 8.0f, REACH) == 1.0f);
    REQUIRE(near.Sec >= 31.0f);
    REQUIRE(StandChance(NearestOf(track, lastPack.X, lastPack.Y, 0.0f, FIGHT_SEC, Sees).Yd, AGGRO + 8.0f, REACH) == 0.0f);
}

TEST_CASE("BotPatrolRules: the tank goes to an effigy beside a patrol's walk while the patrol is away", "[bots][patrol]")
{
    std::vector<TrackPoint> const track = TracedPatrol(200.0f);
    Point const clearPlace{ 4125.6f, -5127.4f }, effigy{ 4144.3f, -5124.6f };
    auto const steps = [&](float nowSec, bool stays)
    {
        float const until = LookEnd(nowSec, nowSec + 80.0f, stays);
        return StepKeepsClear(NoticedAt(track, clearPlace, nowSec, until), NoticedAt(track, effigy, nowSec, until), false);
    };
    uint32 open = 0, whole = 0;
    for (float sec = 0.0f; sec < 87.0f; sec += 1.0f)
    {
        open += steps(sec, true);
        whole += steps(sec, false);
        // It is never there with the patrol: a step taken leaves the stay's length before it comes.
        if (steps(sec, true))
            CHECK(NoticedAt(track, effigy, sec, sec + STAY_SEC) < 0.0f);
    }
    REQUIRE(whole == 0);
    REQUIRE(open > 20);
    REQUIRE(LookEnd(5.0f, 10.0f, true) == 10.0f);
}

TEST_CASE("BotPatrolRules: the logged stands by the last pack are clear of the patrol at every point of its walk", "[bots][patrol]")
{
    for (std::size_t from = 0; from < 8; ++from)
        for (Point const at : { Point{ 4130.0f, -5128.0f }, Point{ 4130.0f, -5116.0f }, Point{ 4127.0f, -5128.0f }, Point{ 4129.0f, -5122.0f }, Point{ 4128.0f, -5126.0f } })
            CHECK(NoticedAt(Course(from, 200.0f), at) == -1.0f);
}

TEST_CASE("BotPatrolRules: the chance to join where no place is clear", "[bots][patrol]")
{
    CHECK(StandChance(-1.0f, 24.5f, 33.0f) == 0.0f);
    CHECK(StandChance(10.0f, 24.5f, 33.0f) == 1.0f);
    CHECK(StandChance(24.5f, 24.5f, 33.0f) == 1.0f);
    CHECK(StandChance(32.9f, 24.5f, 33.0f) > 0.0f);
    CHECK(StandChance(33.0f, 24.5f, 33.0f) == 0.0f);
    CHECK(StandChance(30.0f, 33.0f, 33.0f) == 1.0f);
    CHECK(NearestOf({}, 0.0f, 0.0f, 0.0f, 60.0f, Sees).Yd == -1.0f);
    CHECK(NearestOf({ { 10.0f, 0.0f, 0.0f } }, 0.0f, 0.0f, 0.0f, 60.0f, [](TrackPoint const&) { return false; }).Yd == -1.0f);
}

TEST_CASE("BotPatrolRules: a patrol whose walk meets the gather's is no likely joiner", "[bots][patrol]")
{
    CHECK(JoinChance(0.0f) == 0.0f);
    CHECK(JoinChance(1.0f) == FORECAST_JOINS);
    CHECK_FALSE(LikelyJoins(JoinChance(1.0f)));
    CHECK(LikelyJoins(0.5f));
    CHECK_FALSE(LikelyJoins(0.49f));
}

TEST_CASE("BotPatrolRules: what a fight does about a patrol that comes to it", "[bots][patrol]")
{
    CHECK(AnswerOf(-1.0f, false, false) == FightAnswer::Stays);
    CHECK(AnswerOf(12.0f, true, true) == FightAnswer::Moves);
    CHECK(AnswerOf(12.0f, false, true) == FightAnswer::Holds);
    CHECK(AnswerOf(12.0f, false, false) == FightAnswer::Takes);
    // Two places a patrol comes to: the later one, and out of a ground area one that is no worse.
    CHECK(StepKeepsClear(10.0f, 20.0f, false));
    CHECK_FALSE(StepKeepsClear(10.0f, 10.0f, false));
    CHECK(StepKeepsClear(10.0f, 10.0f, true));
    CHECK_FALSE(StepKeepsClear(10.0f, 4.0f, true));
}

TEST_CASE("BotPatrolRules: a gather waits for a patrol that is about to go by, not for one no wait avoids", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    GatherCourse course;
    course.Add(0.0f, 0.0f, 0.0f);
    course.Add(60.0f, 0.0f, 0.0f);
    course.LeadYd = course.Yards();
    course.Add(100.0f, 0.0f, 0.0f);
    course.FightSec = 60.0f;
    // It crosses the way and does not come back.
    Patrol const crossing{ { { 40.0f, -20.0f, 0.0f }, { 40.0f, 80.0f, 40.0f } }, 16.5f, 24.5f };
    int32 const wait = GatherDelay(course, { crossing }, { 8.0f }, 20, 20, sees);
    CHECK(wait > 0);
    CHECK(wait <= 20);
    CHECK(Comes(course, Later(crossing.Track, float(wait)), 16.5f, 24.5f, { 8.0f }, sees).Chance == 0.0f);
    CHECK(GatherDelay(course, { crossing }, { 8.0f }, 4, 4, sees) == -1);
    // It stands beside the stand: no wait helps. None comes: no wait.
    CHECK(GatherDelay(course, { crossing, { { { 100.0f, 10.0f, 0.0f } }, 16.5f, 24.5f } }, { 8.0f }, 20, 20, sees) == -1);
    CHECK(GatherDelay(course, { { { { 100.0f, 90.0f, 0.0f } }, 16.5f, 24.5f } }, { 8.0f }, 20, 20, sees) == 0);
    CHECK(GatherDelay(course, {}, { 8.0f }, 20, 20, sees) == 0);

    std::vector<TrackPoint> const later = Later({ { 0.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 4.0f }, { 10.0f, 0.0f, 6.0f } }, 2.0f);
    REQUIRE(later.size() == 3);
    CHECK(later.front().X == 5.0f);
    CHECK(later.back().Sec == 4.0f);
    CHECK(Later({}, 2.0f).empty());
}

TEST_CASE("BotPatrolRules: a gather far from its first pack walks on and asks for the wait again near it", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    CHECK(WaitsHere(WAIT_NEAR_YD, -1.0f));
    CHECK_FALSE(WaitsHere(150.0f, 25.0f));
    CHECK(WaitsHere(150.0f, 5.0f));
    CHECK_FALSE(WaitsHere(150.0f, -1.0f));
    // The first second at which a patrol comes, at the pace that meets it soonest.
    GatherCourse course;
    course.Add(0.0f, 0.0f, 0.0f);
    course.Add(160.0f, 0.0f, 0.0f);
    course.LeadYd = course.Yards();
    course.FightSec = 60.0f;
    std::vector<TrackPoint> const stands{ { 100.0f, 0.0f, 0.0f } };
    float const fast = Comes(course, stands, 16.5f, 24.5f, { 8.0f }, sees).FirstSec;
    CHECK(fast > 0.0f);
    CHECK(Comes(course, stands, 16.5f, 24.5f, { 8.0f, 4.0f }, sees).FirstSec == fast);
    CHECK(Comes(course, { { 100.0f, 300.0f, 0.0f } }, 16.5f, 24.5f, { 8.0f }, sees).FirstSec < 0.0f);
}

TEST_CASE("BotPatrolRules: a pull does not wait at a place the patrol comes to first", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    GatherCourse course;
    course.Add(0.0f, 0.0f, 0.0f);
    course.Add(60.0f, 0.0f, 0.0f);
    course.LeadYd = course.Yards();
    course.Add(100.0f, 0.0f, 0.0f);
    course.FightSec = 60.0f;
    // It walks along the way to the party, stands beside it and goes off: the way is free after 40 s, the party's place is not.
    Patrol const meets{ { { 50.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 18.0f }, { 5.0f, 200.0f, 98.0f } }, 16.5f, 24.5f };
    CHECK(GatherDelay(course, { meets }, { 8.0f }, 60, 60, sees) == -1);
    // The same walk with nobody's place on it: the wait is as long as it needs.
    Patrol const passes{ { { 50.0f, 0.0f, 0.0f }, { 50.0f, 200.0f, 80.0f } }, 16.5f, 24.5f };
    CHECK(GatherDelay(course, { passes }, { 8.0f }, 60, 60, sees) >= 0);
}

TEST_CASE("BotPatrolRules: a gather across a patrol's walk waits longer for one it meets at every pace", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    // From the fight before over the packs beside the walk of path 24585501 to the stand behind it.
    GatherCourse course;
    course.Add(4316.0f, -5090.0f, 0.0f);
    course.Add(4216.0f, -5141.0f, 0.0f);
    course.LeadYd = course.Yards();
    course.Add(4163.0f, -5155.0f, 0.0f);
    course.Add(4128.0f, -5122.0f, 0.0f);
    course.TailYd = 45.0f;
    course.FightSec = 60.0f;
    auto const delay = [&](float trackSec, uint32 maxSec)
    {
        return GatherDelay(course, { { Later(TracedPatrol(400.0f), trackSec), 16.5f, 24.5f } }, { 8.0f, 6.0f, 4.0f }, maxSec, std::min(maxSec, 12u), sees);
    };
    auto const chance = [&](float trackSec)
    {
        return Comes(course, Later(TracedPatrol(400.0f), trackSec), 16.5f, 24.5f, { 8.0f, 6.0f, 4.0f }, sees).Chance;
    };
    // It sets out from its northern end as the party does: they meet at every pace, and the way is free once it is on its way back.
    float const meets = 38.0f;
    REQUIRE(chance(meets) == 1.0f);
    CHECK(delay(meets, 12) == -1);
    int32 const wait = delay(meets, 45);
    CHECK(wait > 12);
    CHECK(wait <= 45);
    CHECK(chance(meets + float(wait)) == 0.0f);
    // One it meets at some paces only is waited for no longer than the short wait.
    int partly = 0;
    for (float sec = 0.0f; sec < 87.0f; sec += 1.0f)
        if (float const now = chance(sec); now > 0.0f && now < 1.0f)
        {
            ++partly;
            CHECK(delay(sec, 45) <= 12);
        }
    CHECK(partly > 0);
}

TEST_CASE("BotPatrolRules: only a fight is moved off a patrol's walk", "[bots][patrol]")
{
    FightView fight;
    fight.Keystone = true;
    fight.Fought = true;
    CHECK(MovesFight(fight));
    FightView flagged = fight;
    flagged.Fought = false;
    CHECK_FALSE(MovesFight(flagged));
    FightView opens = fight;
    opens.Opens = true;
    CHECK_FALSE(MovesFight(opens));
    FightView draws = fight;
    draws.Draws = true;
    CHECK_FALSE(MovesFight(draws));
    FightView boss = fight;
    boss.Boss = true;
    CHECK_FALSE(MovesFight(boss));
    FightView normal = fight;
    normal.Keystone = false;
    CHECK_FALSE(MovesFight(normal));
}

TEST_CASE("BotPatrolRules: a pull waits only while nothing of it is drawn", "[bots][patrol]")
{
    CHECK(DrawWaits(true, false, false, false));
    CHECK_FALSE(DrawWaits(false, false, false, false));
    CHECK_FALSE(DrawWaits(true, true, false, false));
    CHECK_FALSE(DrawWaits(true, false, true, false));
    CHECK_FALSE(DrawWaits(true, false, false, true));
}

TEST_CASE("BotPatrolRules: a fight is watched from the first to the last second it can last", "[bots][patrol]")
{
    CHECK(WatchEnd(10.0f, 0.0f, 60.0f) == 70.0f);
    CHECK(WatchEnd(10.0f, 24.0f, 60.0f) == 84.0f);
}

TEST_CASE("BotPatrolRules: a member on its run back stands before a patrol, or goes back", "[bots][patrol]")
{
    CHECK(RunBackOf(false, false, false, false, 0, 60000) == RunBack::Goes);
    CHECK(RunBackOf(false, false, false, true, 0, 60000) == RunBack::Goes);
    CHECK(RunBackOf(true, true, false, false, 0, 60000) == RunBack::Holds);
    CHECK(RunBackOf(true, true, false, true, 0, 60000) == RunBack::Back);
    CHECK(RunBackOf(true, true, true, false, 60000, 60000) == RunBack::Goes);
    // A patrol between the two looks changes nothing: the walking member walks on, the standing one stands.
    CHECK(RunBackOf(false, true, false, false, 0, 60000) == RunBack::Goes);
    CHECK(RunBackOf(false, true, true, false, 5000, 60000) == RunBack::Holds);
    CHECK(RunBackOf(false, false, true, false, 5000, 60000) == RunBack::Goes);
    std::vector<Point> const way{ { 0.0f, 0.0f }, { 10.0f, 0.0f }, { 10.0f, 10.0f } };
    CHECK(LengthOf(FirstOf(way, 15.0f)) == 15.0f);
    CHECK(FirstOf(way, 15.0f).back().Y == 5.0f);
    CHECK(FirstOf(way, 60.0f).size() == 3);
    CHECK(FirstOf({}, 60.0f).empty());
}

TEST_CASE("BotPatrolRules: a pull fetched to a fight is walked out and back", "[bots][patrol]")
{
    std::vector<Point> const both = OutAndBack({ { 0.0f, 0.0f }, { 10.0f, 0.0f }, { 10.0f, 10.0f } });
    REQUIRE(both.size() == 5);
    CHECK(LengthOf(both) == 40.0f);
    CHECK(both.back().X == 0.0f);
    CHECK(OutAndBack({}).empty());
}

TEST_CASE("BotPatrolRules: a spot off a patrol's walk is not kept for a later fight", "[bots][patrol]")
{
    CHECK(KeepsSpot(true, true, 20.0f, 40.0f));
    CHECK_FALSE(KeepsSpot(true, false, 20.0f, 40.0f));
    CHECK_FALSE(KeepsSpot(true, true, 50.0f, 40.0f));
    CHECK_FALSE(KeepsSpot(false, true, 0.0f, 40.0f));
}

TEST_CASE("BotPatrolRules: a member with no free point beside the tank stands on the side the patrol does not come to", "[bots][patrol]")
{
    auto const open = [](Point) { return true; };
    // The patrol walks up to 18.5 yd from the tank; a caster stands 9 yd from the tank on that side.
    std::vector<TrackPoint> const track{ { 40.0f, 0.0f, 0.0f }, { 18.5f, 0.0f, 10.0f }, { 40.0f, 0.0f, 20.0f } };
    Point const tank{ 0.0f, 0.0f }, caster{ 9.0f, 0.0f };
    FarPlace const place = FarthestPlace(track, tank, caster, 8.0f, 15.0f, 3.0f, open);
    REQUIRE(place.Set);
    CHECK(place.At.X < -7.9f);
    CHECK(place.Yd > 26.0f);
    // Noticed at 15 yd where it stood, not where it goes.
    CHECK(18.5f - caster.X < 15.0f);

    // The far side is closed (a waiting creature, a wall): another point that still gains.
    FarPlace const side = FarthestPlace(track, tank, caster, 8.0f, 15.0f, 3.0f, [](Point at) { return at.X > -1.0f; });
    REQUIRE(side.Set);
    CHECK(side.At.X > -1.0f);
    CHECK(side.Yd >= 9.5f + 3.0f);

    CHECK_FALSE(FarthestPlace(track, tank, caster, 8.0f, 15.0f, 3.0f, [](Point) { return false; }).Set);
    // A member that stands there already does not move again.
    CHECK_FALSE(FarthestPlace(track, tank, place.At, 8.0f, 15.0f, 3.0f, open).Set);
    CHECK_FALSE(FarthestPlace({}, tank, caster, 8.0f, 15.0f, 3.0f, open).Set);
}

TEST_CASE("BotPatrolRules: a tank that brings a pack back is met where the patrol will be", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    // Out 40 yd east, 4 s of drawing, back west past the start to the stand 60 yd south of it.
    std::vector<TrackPoint> const out = WayOf({ { 0.0f, 0.0f }, { 40.0f, 0.0f } });
    std::vector<TrackPoint> const straight = WayOf({ { 40.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, -60.0f } });
    CHECK(straight.back().Sec == 100.0f);
    Fetch const fetch{ out, 4.0f, straight };
    CHECK(fetch.Seconds(10.0f) == 18.0f);
    CHECK(fetch.PlaceOf(2.0f, 10.0f).X == 20.0f);
    CHECK(fetch.PlaceOf(6.0f, 10.0f).X == 40.0f);
    CHECK(fetch.PlaceOf(10.0f, 10.0f).X == 20.0f);
    CHECK(fetch.PlaceOf(99.0f, 10.0f).Y == -60.0f);

    // It is far from the way as the pack is drawn and on it as the tank comes back; 20 s later it has gone by.
    Patrol const crosses{ { { -60.0f, -40.0f, 0.0f }, { 60.0f, -40.0f, 30.0f } }, 16.0f, 24.0f };
    Passing const met = PassingOf(fetch, { crosses }, 10.0f, 0.0f, sees);
    CHECK(met.Met());
    CHECK(met.MeetSec > 10.0f);
    CHECK(met.MeetSec < 18.0f);
    CHECK(met.ClearYd <= 0.0f);
    CHECK(met.By == 0);
    Passing const past = PassingOf(fetch, { crosses }, 10.0f, 20.0f, sees);
    CHECK_FALSE(past.Met());
    CHECK(past.ClearYd > 0.0f);
    CHECK_FALSE(PassingOf({ out, 4.0f, {} }, { crosses }, 10.0f, 0.0f, sees).Met());
    CHECK_FALSE(PassingOf(fetch, {}, 10.0f, 0.0f, sees).Met());
    CHECK_FALSE(PassingOf({}, { crosses }, 10.0f, 0.0f, sees).Met());
    // Out of its sight it does not come.
    CHECK_FALSE(PassingOf(fetch, { crosses }, 10.0f, 0.0f, [](TrackPoint const&, TrackPoint const&) { return false; }).Met());

    // A way that only just clears a patrol gives way to one with room, and is taken where none has it.
    CHECK(PickBack({ -3.0f, 0.5f, 9.0f }) == 2);
    CHECK(PickBack({ BACK_WANTS_YD, 40.0f }) == 0);
    CHECK(PickBack({ -3.0f, 0.5f, -1.0f }) == 1);
    CHECK(PickBack({ -3.0f, -0.5f, -2.0f }) == 1);
    CHECK(PickBack({}) == 0);

    CHECK(KeepsFetch(true, { 0.0f, 0.0f }, { 1.0f, 1.0f }));
    CHECK_FALSE(KeepsFetch(false, { 0.0f, 0.0f }, { 1.0f, 1.0f }));
    CHECK_FALSE(KeepsFetch(true, { 0.0f, 0.0f }, { 5.0f, 0.0f }));
}

TEST_CASE("BotPatrolRules: a wait that runs is not given up as its last second comes", "[bots][patrol]")
{
    CHECK(WaitLeftMs(false, 0, 8000) == 8000);
    CHECK(WaitLeftMs(false, 8000, 8000) == 0);
    // A patrol that passes in 8 s: after 2 s the 6 s left are still allowed, also when it is a second late.
    CHECK(WaitLeftMs(true, 2042, 8000) / 1000 >= 7);
    CHECK(WaitLeftMs(true, 8500, 8000) > 0);
    CHECK(WaitLeftMs(true, 8000 + WAIT_LATE_MS, 8000) == 0);
}

TEST_CASE("BotPatrolRules: a fetch waits for the first second one of its ways back is free", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    std::vector<TrackPoint> const out = WayOf({ { 0.0f, 0.0f }, { 40.0f, 0.0f } });
    Fetch const straight{ out, 4.0f, WayOf({ { 40.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, -60.0f } }) };
    Patrol const crosses{ { { -60.0f, -40.0f, 0.0f }, { 60.0f, -40.0f, 30.0f } }, 16.0f, 24.0f };
    int32 const wait = FetchDelay({ straight }, { crosses }, { 10.0f, 8.5f }, 40, sees);
    CHECK(wait > 0);
    CHECK(wait <= 20);
    for (float const pace : { 10.0f, 8.5f })
        CHECK_FALSE(PassingOf(straight, { crosses }, pace, float(wait), sees).Met());
    CHECK(FetchDelay({ straight }, { crosses }, { 10.0f, 8.5f }, uint32(wait) - 1, sees) == -1);
    // Another way back that keeps clear of it needs no wait.
    Fetch const round{ out, 4.0f, WayOf({ { 40.0f, 0.0f }, { 100.0f, -10.0f }, { 100.0f, -60.0f } }) };
    CHECK(FetchDelay({ straight, round }, { crosses }, { 10.0f, 8.5f }, 40, sees) == 0);
    // It comes to the place the tank waits at before the way is free; it stands on the way.
    Patrol const comes{ { { 0.0f, -40.0f, 0.0f }, { 0.0f, 0.0f, 20.0f }, { 0.0f, 90.0f, 65.0f } }, 16.0f, 24.0f };
    CHECK(FetchDelay({ straight }, { comes }, { 10.0f }, 40, sees) == -1);
    CHECK(FetchDelay({ straight }, { { { { 0.0f, -40.0f, 0.0f } }, 16.0f, 24.0f } }, { 10.0f }, 40, sees) == -1);
    // With the pack drawn the tank waits at the draw's place.
    Patrol const near{ { { -30.0f, -40.0f, 0.0f }, { 90.0f, -40.0f, 30.0f } }, 16.0f, 24.0f };
    CHECK(FetchDelay({ { {}, 0.0f, straight.Back } }, { near }, { 10.0f }, 40, sees) > 0);
    CHECK(FetchDelay({}, { crosses }, { 10.0f }, 40, sees) == -1);
}

TEST_CASE("BotPatrolRules: a fetch no wait frees begins as its patrol is farthest", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    Fetch const straight{ WayOf({ { 0.0f, 0.0f }, { 40.0f, 0.0f } }), 4.0f, WayOf({ { 40.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, -60.0f } }) };
    Patrol const crosses{ { { -60.0f, -40.0f, 0.0f }, { 60.0f, -40.0f, 30.0f } }, 16.0f, 24.0f };
    // Too short a bound to let it go by: the wait still passes it farther off than setting out at once.
    uint32 const wait = FetchFarthest({ straight }, { crosses }, 10.0f, 9, sees);
    CHECK(wait <= 9);
    CHECK(PassingOf(straight, { crosses }, 10.0f, float(wait), sees).ClearYd >= PassingOf(straight, { crosses }, 10.0f, 0.0f, sees).ClearYd);
    // One that stands there is as near after every wait: the tank goes at once.
    CHECK(FetchFarthest({ straight }, { { { { 0.0f, -40.0f, 0.0f } }, 16.0f, 24.0f } }, 10.0f, 15, sees) == 0);
    CHECK(FetchFarthest({}, { crosses }, 10.0f, 15, sees) == 0);
    // It walks to the tank's own place: no wait past the second it comes there.
    Patrol const comes{ { { 0.0f, -40.0f, 0.0f }, { 0.0f, 0.0f, 10.0f }, { 0.0f, 90.0f, 32.0f } }, 16.0f, 24.0f };
    CHECK(FetchFarthest({ straight }, { comes }, 10.0f, 30, sees) < 7);
}

TEST_CASE("BotPatrolRules: the party waits off a patrol's whole walk while its tank fetches a pack beside it", "[bots][patrol]")
{
    auto const clear = [](TrackPoint const&) { return true; };
    // It stands at the far end of its walk now; the walk leads past the draw.
    Patrol const walks{ { { 0.0f, 100.0f, 0.0f }, { 0.0f, 0.0f, 40.0f }, { 30.0f, -20.0f, 55.0f } }, 16.0f, 24.0f };
    CHECK(WalkYd(walks.Track, { 10.0f, 50.0f }) == Catch::Approx(10.0f));
    CHECK(WalkYd(walks.Track, { 0.0f, 130.0f }) == Catch::Approx(30.0f));
    CHECK(OnWalk({ walks }, { 24.0f, 50.0f }));
    CHECK_FALSE(OnWalk({ walks }, { 25.0f, 50.0f }));

    // Out onto the walk.
    std::vector<TrackPoint> const out = WayOf({ { 60.0f, -40.0f }, { 5.0f, 60.0f } });
    TrackPoint const off{ 60.0f, -40.0f };
    // With the tank up to the walk, when the place it sets out from is off it and clear.
    WaitPlace const along = PartyPlace(off, {}, out, { walks }, clear);
    REQUIRE(along.Set);
    CHECK_FALSE(OnWalk({ walks }, along.At));
    CHECK(WalkYd(walks.Track, along.At) < 35.0f);
    CHECK(along.WayYd == Catch::Approx(std::hypot(along.At.X - off.X, along.At.Y - off.Y)).margin(0.1f));
    // A patrol is let by near that place, not a long way before it.
    CHECK_FALSE(HoldsOnWay(90.0f));
    CHECK(HoldsOnWay(20.0f));
    CHECK(HoldsOnWay(0.0f));
    // It stays where it is when the way out is not clear from there on.
    WaitPlace const stays = PartyPlace(off, {}, out, { walks }, [](TrackPoint const& at) { return at.Y < -39.0f; });
    REQUIRE(stays.Set);
    CHECK(stays.At.X == off.X);
    CHECK(stays.WayYd == 0.0f);
    // From a place on the walk: on the way back, the nearest to the draw that only such places part from the stand.
    TrackPoint const on{ 0.0f, 20.0f };
    std::vector<TrackPoint> const back = WayOf({ { 5.0f, 60.0f }, { -60.0f, 60.0f }, { -60.0f, 0.0f } });
    WaitPlace const goes = PartyPlace(on, { back }, out, { walks }, clear);
    REQUIRE(goes.Set);
    CHECK_FALSE(OnWalk({ walks }, goes.At));
    CHECK(goes.At.Y == 60.0f);
    CHECK(goes.At.X >= -30.0f);
    // A place that is not clear parts the ones before it from the stand.
    WaitPlace const parted = PartyPlace(on, { back }, out, { walks }, [](TrackPoint const& at) { return at.X < -40.0f; });
    REQUIRE(parted.Set);
    CHECK(parted.At.X < -40.0f);
    // A way that ends on the walk leaves no place; the next one does.
    std::vector<TrackPoint> const ends = WayOf({ { 5.0f, 60.0f }, { -60.0f, 60.0f }, { 0.0f, 0.0f } });
    CHECK_FALSE(PartyPlace(on, { ends }, out, { walks }, clear).Set);
    CHECK(PartyPlace(on, { ends, back }, out, { walks }, clear).Set);
    // The way out and one way back keep off every walk: the party goes along. It waits when only the draw's place is off it.
    std::vector<TrackPoint> const aside = WayOf({ { 60.0f, -40.0f }, { 90.0f, 60.0f } });
    CHECK_FALSE(PartyPlace(off, { back, WayOf({ { 90.0f, 60.0f }, { 90.0f, -40.0f } }) }, aside, { walks }, clear).Set);
    CHECK(PartyPlace(off, { back }, aside, { walks }, clear).Set);
    CHECK(PartyPlace(off, {}, WayOf({ { 60.0f, -40.0f }, { 5.0f, 60.0f }, { -90.0f, 60.0f } }), { walks }, clear).Set);
    CHECK_FALSE(PartyPlace(off, { back }, out, {}, clear).Set);
    // A place out of the healer's reach of the draw is none.
    CHECK(PartsParty(60.0f));
    CHECK_FALSE(PartsParty(30.0f));
    CHECK_FALSE(PartsParty(-1.0f));
}

TEST_CASE("BotPatrolRules: the pack at the tank's heels and the member with it keep clear of a patrol too", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    std::vector<TrackPoint> const out = WayOf({ { 0.0f, 0.0f }, { 40.0f, 0.0f } });
    std::vector<TrackPoint> const back = WayOf({ { 40.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, -60.0f } });
    // It comes to where the tank passed a second ago.
    Patrol comes{ { { 40.0f, 40.0f, 0.0f }, { 40.0f, 14.0f, 7.0f }, { 40.0f, 40.0f, 14.0f } }, 13.0f, 21.0f, 15.0f };
    Fetch fetch{ out, 2.0f, back };
    CHECK_FALSE(PassingOf(fetch, { comes }, 10.0f, 0.0f, sees).Met());
    fetch.PackYd = 10.0f;
    CHECK(PassingOf(fetch, { comes }, 10.0f, 0.0f, sees).Met());
    comes.PackReach = 0.0f;
    CHECK_FALSE(PassingOf(fetch, { comes }, 10.0f, 0.0f, sees).Met());
    CHECK_FALSE(fetch.Returns(5.0f, 10.0f));
    CHECK(fetch.Returns(6.0f, 10.0f));
    // Behind the tank as it sets out.
    Patrol const behind{ { { 0.0f, 40.0f, 0.0f }, { 0.0f, 12.0f, 1.5f }, { 0.0f, 90.0f, 4.0f } }, 16.0f, 24.0f };
    Fetch const alone{ out, 2.0f, {} };
    Fetch escorted = alone;
    escorted.EscortYd = 14.0f;
    CHECK(PassingOf(escorted, { behind }, 10.0f, 0.0f, sees).ClearYd <= PassingOf(alone, { behind }, 10.0f, 0.0f, sees).ClearYd);
}

TEST_CASE("BotPatrolRules: a fetch names the way that is free", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    std::vector<TrackPoint> const out = WayOf({ { 0.0f, 0.0f }, { 40.0f, 0.0f } });
    Patrol const crosses{ { { -60.0f, -40.0f, 0.0f }, { 60.0f, -40.0f, 30.0f } }, 16.0f, 24.0f };
    Fetch const straight{ out, 4.0f, WayOf({ { 40.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, -60.0f } }) };
    Fetch const round{ out, 4.0f, WayOf({ { 40.0f, 0.0f }, { 100.0f, -10.0f }, { 100.0f, -60.0f } }) };
    std::size_t walked = 9;
    CHECK(FetchDelay({ straight, round }, { crosses }, { 10.0f }, 40, sees, &walked) == 0);
    CHECK(walked == 1);
}

TEST_CASE("BotPatrolRules: a fetch's way ends where the creature is drawn from", "[bots][patrol]")
{
    std::vector<TrackPoint> points{ { 0.0f, 0.0f } };
    WalkUpTo(points, { 80.0f, 0.0f, 0.0f, 10.0f }, 40.0f);
    REQUIRE(points.size() == 2);
    CHECK(points.back().X == 40.0f);
    CHECK(points.back().Z == 5.0f);
    WalkUpTo(points, { 70.0f, 0.0f }, 40.0f);
    CHECK(points.size() == 2);
    std::vector<TrackPoint> empty;
    WalkUpTo(empty, { 90.0f, 0.0f }, 40.0f);
    CHECK(empty.empty());

    std::vector<TrackPoint> const spread = Spread({ { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 8.0f }, { 20.0f, 0.0f, 13.0f } }, 8.0f);
    REQUIRE(spread.size() == 4);
    CHECK(spread[3].X == 20.0f);
    CHECK(spread[3].Sec == 8.0f);
    CHECK(Spread({}, 8.0f).empty());
}

TEST_CASE("BotPatrolRules: a walk that goes on beside the members' fight looks for patrols", "[bots][patrol]")
{
    CHECK(WalkLooks(false, false, false));
    CHECK(WalkLooks(false, true, true));
    CHECK_FALSE(WalkLooks(true, false, false));
    CHECK(WalkLooks(true, true, false));
    CHECK_FALSE(WalkLooks(true, true, true));
}

TEST_CASE("BotPatrolRules: a way back is free only when the tank may also sprint or be slowed on it", "[bots][patrol]")
{
    auto const sees = [](TrackPoint const&, TrackPoint const&) { return true; };
    // The patrol walks back over (4176,-5139) as the tank brings the pack down the way beside it.
    std::vector<TrackPoint> const walk{ { 4176.0f, -5139.0f, 0.0f }, { 4167.6f, -5133.2f, 4.1f }, { 4161.4f, -5116.5f, 11.2f }, { 4162.1f, -5090.8f, 21.5f }, { 4167.0f, -5071.4f, 29.5f },
        { 4167.0f, -5071.4f, 34.8f } };
    std::vector<TrackPoint> const back = WayOf({ { 4191.0f, -5071.0f }, { 4182.0f, -5152.0f }, { 4188.0f, -5164.0f }, { 4200.0f, -5176.0f }, { 4224.0f, -5182.0f } });
    Fetch const fetch{ {}, 0.0f, back };
    std::vector<Patrol> const patrols{ { walk, 16.5f, 24.0f } };
    auto const clear = [&](float pace, float delay) { return PassingOf(fetch, patrols, pace, delay, sees).ClearYd; };
    int32 const wait = FetchDelay({ fetch }, patrols, { 10.5f, 8.4f, 5.9f }, 8, sees);
    int32 const narrow = FetchDelay({ fetch }, patrols, { 8.4f }, 8, sees);
    INFO("narrow " << narrow << " wait " << wait << " clear at 8.4: " << clear(8.4f, 0.0f) << " at 10.5: " << clear(10.5f, 0.0f));
    CHECK((wait < 0 || wait >= narrow));
    if (wait >= 0)
        for (float const pace : { 10.5f, 8.4f, 5.9f })
            CHECK(clear(pace, float(wait)) > 0.0f);
}

TEST_CASE("BotPatrolRules: members go on with a puller that still draws", "[bots][patrol]")
{
    using BotPatrolRules::GoesWithPuller;
    CHECK(GoesWithPuller(true, 2, 4));
    // At the stand, and in a fight nobody draws to, they stand aside for a patrol.
    CHECK_FALSE(GoesWithPuller(true, 4, 4));
    CHECK_FALSE(GoesWithPuller(false, 0, 4));
}

TEST_CASE("Patrol: the first seconds of a walk end between two of its points", "[botpatrol]")
{
    std::vector<BotPatrolRules::TrackPoint> const track{ { 0.0f, 0.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 10.0f, 0.0f }, { 20.0f, 0.0f, 20.0f, 0.0f } };
    std::vector<BotPatrolRules::TrackPoint> const first = BotPatrolRules::FirstSeconds(track, 15.0f);
    REQUIRE(first.size() == 3);
    CHECK(first.back().X == Catch::Approx(15.0f));
    CHECK(BotPatrolRules::FirstSeconds(track, 30.0f).size() == 3);
    CHECK(BotPatrolRules::FirstSeconds({ track.front() }, 15.0f).size() == 1);
}
