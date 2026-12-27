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

TEST_CASE("BotPatrolRules: a patrol far from the tank and near the gather's stand is watched", "[bots][patrol]")
{
    // The first gather of Den of Nalorakk is planned at the gate; the patrol of path 24585500 walks past its stand.
    Point const gate{ 4349.8f, -4951.1f }, stand{ 4303.0f, -5033.0f };
    REQUIRE(Watched({ 4297.0f, -5113.0f }, gate, stand, 120.0f));
    REQUIRE_FALSE(Watched({ 4297.0f, -5113.0f }, gate, gate, 120.0f));
    REQUIRE(Watched({ 4340.0f, -4900.0f }, gate, stand, 120.0f));
    REQUIRE_FALSE(Watched({ 4142.0f, -5105.0f }, gate, stand, 120.0f));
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

TEST_CASE("BotPatrolRules: the logged stands by the last pack are clear of the patrol at every point of its walk", "[bots][patrol]")
{
    for (std::size_t from = 0; from < 8; ++from)
        for (Point const at : { Point{ 4130.0f, -5128.0f }, Point{ 4130.0f, -5116.0f }, Point{ 4127.0f, -5128.0f }, Point{ 4129.0f, -5122.0f }, Point{ 4128.0f, -5126.0f } })
            CHECK(NoticedAt(Course(from, 200.0f), at) == -1.0f);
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

TEST_CASE("Patrol: the first seconds of a walk end between two of its points", "[botpatrol]")
{
    std::vector<BotPatrolRules::TrackPoint> const track{ { 0.0f, 0.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 10.0f, 0.0f }, { 20.0f, 0.0f, 20.0f, 0.0f } };
    std::vector<BotPatrolRules::TrackPoint> const first = BotPatrolRules::FirstSeconds(track, 15.0f);
    REQUIRE(first.size() == 3);
    CHECK(first.back().X == Catch::Approx(15.0f));
    CHECK(BotPatrolRules::FirstSeconds(track, 30.0f).size() == 3);
    CHECK(BotPatrolRules::FirstSeconds({ track.front() }, 15.0f).size() == 1);
}
