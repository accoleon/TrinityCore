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
#include "BotHazardMgr.h"
#include <algorithm>
#include <cmath>

using namespace BotHazard;

namespace
{
    EscapeShape Ground(float x, float y, float radius)
    {
        EscapeShape shape;
        shape.X = x;
        shape.Y = y;
        shape.Radius = radius;
        return shape;
    }

    // A ranged bot 2.5 yd from the centre of a 5 yd circle, on the side AWAY from its victim.
    // Victim at the origin, centre at (25, 0), bot at (27.5, 0): today's straight-away point is farther out.
    EscapeQuery RangedBehindFire()
    {
        EscapeQuery query;
        query.BotX = 27.5f;
        query.BotY = 0.0f;
        query.HasVictim = true;
        query.VictimX = 0.0f;
        query.VictimY = 0.0f;
        query.HoldLimit = 27.5f;                 // the distance it already fights at
        query.Shapes.push_back(Ground(25.0f, 0.0f, 5.0f));
        // today's straight-away point: radius + MARGIN + BUFFER from the centre, away from it
        query.HasPrimary = true;
        query.PrimaryKind = EscapeKind::Straight;
        query.PrimaryX = 25.0f + 5.0f + MARGIN + BUFFER;
        query.PrimaryY = 0.0f;
        return query;
    }
}

TEST_CASE("Escape chooser: a ranged bot behind the fire gets a ring spot within the hold limit", "[bothazard]")
{
    EscapeQuery const query = RangedBehindFire();

    // The straight-away point is 40 yd from the victim: the hold refuses it.
    CHECK_FALSE(IsEscapeSpotSafe(query, query.PrimaryX, query.PrimaryY));

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    CHECK(choice.Best() == EscapeKind::Ring);
    EscapeSpot const& spot = choice.Safe.front();
    CHECK(spot.VictimYd <= query.HoldLimit);
    CHECK(std::hypot(spot.X - 25.0f, spot.Y) > 5.0f + COMBAT_SPOT_CLEARANCE);
    // The nearest ring spot is a short step, not a sprint.
    CHECK(spot.Travel < 12.0f);
    CHECK(choice.Candidates > RING_ANGLES);
}

TEST_CASE("Escape chooser: a spot inside a second shape is rejected", "[bothazard]")
{
    EscapeQuery query = RangedBehindFire();
    EscapeChoice const alone = ChooseEscapeSpot(query);
    REQUIRE_FALSE(alone.Safe.empty());
    EscapeSpot const first = alone.Safe.front();

    // A second circle right on the best spot.
    query.Shapes.push_back(Ground(first.X, first.Y, 3.0f));
    CHECK_FALSE(IsEscapeSpotSafe(query, first.X, first.Y));

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    for (EscapeSpot const& spot : choice.Safe)
        CHECK(std::hypot(spot.X - first.X, spot.Y - first.Y) > 3.0f + COMBAT_SPOT_CLEARANCE);
}

TEST_CASE("Escape chooser: nothing feasible means refuse", "[bothazard]")
{
    EscapeQuery query = RangedBehindFire();
    // The circle covers every spot within the hold limit of the victim.
    query.Shapes.push_back(Ground(0.0f, 0.0f, 40.0f));
    EscapeChoice const choice = ChooseEscapeSpot(query);
    CHECK(choice.Safe.empty());
    CHECK(choice.Best() == EscapeKind::Refused);
    CHECK(GetEscapeKindName(choice.Best()) == std::string("refused"));
    CHECK(choice.Candidates > 0);
}

TEST_CASE("Escape chooser: a cone gives the sideways spot", "[bothazard]")
{
    // Caster at the origin facing +x with a 90 degree arc (half 45) and 20 yd radius; the bot 8 yd straight
    // ahead inside the arc, no victim. Today's point: the arc's near edge plus CONE_MARGIN, at the bot's distance.
    float const half = float(M_PI) * 0.25f;
    EscapeShape cone;
    cone.X = 0.0f;
    cone.Y = 0.0f;
    cone.Radius = 20.0f;
    cone.Frontal = true;
    cone.HalfAngle = half;
    cone.Facing = 0.0f;

    EscapeQuery query;
    query.BotX = 8.0f;
    query.BotY = 0.5f;          // a touch to the +y side, so the sideways escape goes that way
    query.Shapes.push_back(cone);
    query.HasPrimary = true;
    query.PrimaryKind = EscapeKind::Cone;
    float const angle = half + CONE_MARGIN;
    float const distance = std::hypot(query.BotX, query.BotY);
    query.PrimaryX = std::cos(angle) * distance;
    query.PrimaryY = std::sin(angle) * distance;

    CHECK_FALSE(IsEscapeSpotSafe(query, query.BotX, query.BotY));   // the bot is in the arc
    CHECK(IsEscapeSpotSafe(query, query.PrimaryX, query.PrimaryY));

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    CHECK(choice.Best() == EscapeKind::Cone);
    CHECK(choice.Safe.front().X == Catch::Approx(query.PrimaryX));
    CHECK(choice.Safe.front().Y == Catch::Approx(query.PrimaryY));
    // It stays inside the radius (next to the fight), only the angle changed.
    CHECK(std::hypot(choice.Safe.front().X, choice.Safe.front().Y) < cone.Radius);
}

TEST_CASE("Escape chooser: a melee bot gets a spot inside the melee band", "[bothazard]")
{
    // Victim at the origin, melee band 5.5 yd. A 5 yd circle centred 4 yd on the bot's side of the victim
    // covers the bot at (3, 0); the escape is on the other side of the victim, still in the band.
    EscapeQuery query;
    query.BotX = 3.0f;
    query.BotY = 0.0f;
    query.HasVictim = true;
    query.VictimX = 0.0f;
    query.VictimY = 0.0f;
    query.HoldLimit = 5.5f;
    query.Shapes.push_back(Ground(4.0f, 0.0f, 3.0f));
    query.HasPrimary = true;
    query.PrimaryKind = EscapeKind::Straight;
    query.PrimaryX = -5.0f;     // straight away, a sprint beyond the band
    query.PrimaryY = 0.0f;
    query.PrimaryX = 4.0f - (3.0f + MARGIN + BUFFER);

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    for (EscapeSpot const& spot : choice.Safe)
    {
        CHECK(spot.VictimYd <= 5.5f);
        CHECK(std::hypot(spot.X - 4.0f, spot.Y) > 3.0f + COMBAT_SPOT_CLEARANCE);
    }
}

TEST_CASE("Escape chooser: the victim's own cast area leaves no spot in melee, and one past its edge without the hold", "[bothazard]")
{
    EscapeQuery query;
    query.BotX = 4.0f;
    query.HasVictim = true;
    query.HoldLimit = 5.5f;
    query.Shapes.push_back(Ground(0.0f, 0.0f, 12.0f));
    REQUIRE(ChooseEscapeSpot(query).Safe.empty());

    query.HasVictim = false;
    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    CHECK(std::hypot(choice.Safe.front().X, choice.Safe.front().Y) > 12.0f + COMBAT_SPOT_CLEARANCE);
    CHECK(choice.Safe.front().Travel < 14.0f);
}

TEST_CASE("Reach spots: a pool under the victim is left to a spot in its reach, close to the pool's edge", "[bothazard]")
{
    // A pool that reaches 4 yd, 0.3 yd beside the victim; the melee reach is 5.7 yd. No spot in reach lies 2 yd past the edge.
    EscapeQuery query;
    query.BotX = 2.0f;
    query.HasVictim = true;
    query.HoldLimit = 5.7f;
    query.Shapes.push_back(Ground(0.3f, 0.0f, 4.0f));
    CHECK(ChooseEscapeSpot(query).Safe.empty());

    std::vector<ReachSpot> const spots = ChooseReachSpots(query, {});
    REQUIRE_FALSE(spots.empty());
    for (ReachSpot const& spot : spots)
    {
        CHECK(spot.OfVictim);
        CHECK(spot.Spot.VictimYd <= 5.7f);
        // Outside the edge an escape starts at and the one this escape ends at.
        CHECK(std::hypot(spot.Spot.X - 0.3f, spot.Spot.Y) > 4.0f + CLOSE_RELEASE_MARGIN);
    }
    static_assert(COMBAT_TRIGGER_MARGIN < CLOSE_RELEASE_MARGIN);
    static_assert(CLOSE_RELEASE_MARGIN < CLOSE_SPOT_CLEARANCE);
}

TEST_CASE("Reach spots: another creature of the pack when no spot is in the victim's reach, and never through a second pool first", "[bothazard]")
{
    // Pools all round the victim: only the creature 9 yd away has clear ground in reach.
    EscapeQuery query;
    query.BotX = 2.0f;
    query.HasVictim = true;
    query.HoldLimit = 5.5f;
    query.Shapes.push_back(Ground(0.0f, 0.0f, 4.0f));
    query.Shapes.push_back(Ground(-5.0f, 0.0f, 4.0f));
    query.Shapes.push_back(Ground(0.0f, 5.0f, 4.0f));
    query.Shapes.push_back(Ground(0.0f, -5.0f, 4.0f));
    CHECK(ChooseReachSpots(query, {}).empty());
    std::vector<ReachSpot> const spots = ChooseReachSpots(query, { { 9.0f, 0.0f, 5.0f } });
    REQUIRE_FALSE(spots.empty());
    CHECK_FALSE(spots.front().OfVictim);
    CHECK(std::hypot(spots.front().Spot.X - 9.0f, spots.front().Spot.Y) <= 5.0f);

    // One pool under the bot, one on the victim's far side: the victim's near spot comes before the creature's.
    EscapeQuery open;
    open.BotX = 3.0f;
    open.HasVictim = true;
    open.HoldLimit = 5.5f;
    open.Shapes.push_back(Ground(3.0f, 0.0f, 4.0f));
    open.Shapes.push_back(Ground(-6.0f, 0.0f, 4.0f));
    std::vector<ReachSpot> const near = ChooseReachSpots(open, { { 3.0f, 9.0f, 5.0f } });
    REQUIRE_FALSE(near.empty());
    CHECK(near.front().OfVictim);
    CHECK(EscapeWalkOutOfGround(open, near.front().Spot.X, near.front().Spot.Y));
}

TEST_CASE("Escape chooser: a chosen spot is not inside by the radius + 1 trigger rule", "[bothazard]")
{
    // The distance metric: `Worst` measures WorldObject::GetDistance, centre distance less both combat
    // reaches, so the chooser's radius is radius + both reaches. A bot of reach 0.6 and a source of reach
    // 1.5 around a 5 yd effect: effective radius 7.1.
    float const radius = 5.0f + 0.6f + 1.5f;

    EscapeQuery query;
    query.BotX = 4.0f;
    query.BotY = 0.0f;
    query.Shapes.push_back(Ground(0.0f, 0.0f, radius));

    CHECK(InsideTrigger(4.0f, radius, COMBAT_TRIGGER_MARGIN));      // the bot counts as threatened

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    for (EscapeSpot const& spot : choice.Safe)
    {
        float const centreDistance = std::hypot(spot.X, spot.Y);
        CHECK_FALSE(InsideTrigger(centreDistance, radius, COMBAT_TRIGGER_MARGIN));
        // the same value `GetDistance` would report, compared to radius + 1
        float const getDistance = centreDistance - 0.6f - 1.5f;
        CHECK(getDistance > 5.0f + COMBAT_TRIGGER_MARGIN);
        // and the manoeuvre ends there, with slack for a bot that stops a little short of the spot
        CHECK_FALSE(InsideTrigger(centreDistance - (COMBAT_SPOT_CLEARANCE - COMBAT_RELEASE_MARGIN) * 0.9f, radius,
            COMBAT_RELEASE_MARGIN));
    }

    static_assert(COMBAT_TRIGGER_MARGIN < COMBAT_RELEASE_MARGIN);
    static_assert(COMBAT_RELEASE_MARGIN < COMBAT_SPOT_CLEARANCE);
}

TEST_CASE("Escape chooser: a ranged bot's spot stays outside its posture band's inner edge", "[bothazard]")
{
    // The live case: the nearest ring spot was 14 yd from the victim, inside the 20 yd band, and the
    // posture's chase walked the bot straight back into the fire.
    EscapeQuery query = RangedBehindFire();
    query.HoldLimit = 21.0f;
    query.BotX = 21.0f;
    query.Shapes.front() = Ground(21.0f, 0.0f, 5.0f);
    query.HasPrimary = false;
    query.PreferMin = 20.0f;

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    EscapeSpot const& spot = choice.Safe.front();
    CHECK(spot.KeepsPosture);
    CHECK(spot.VictimYd >= query.PreferMin);
    CHECK(spot.VictimYd <= query.HoldLimit);
    CHECK(std::hypot(spot.X - 21.0f, spot.Y) > 5.0f + COMBAT_SPOT_CLEARANCE);

    // Without the preference the nearest spot is the one the posture would undo.
    query.PreferMin = 0.0f;
    EscapeChoice const plain = ChooseEscapeSpot(query);
    REQUIRE_FALSE(plain.Safe.empty());
    CHECK(plain.Safe.front().VictimYd < 20.0f);
}

TEST_CASE("Escape chooser: a melee damage dealer's spot is behind its target", "[bothazard]")
{
    // Victim at the origin facing +x (towards its tank); the fire under the bot at its side.
    EscapeQuery query;
    query.BotX = 0.0f;
    query.BotY = 4.0f;
    query.HasVictim = true;
    query.HoldLimit = 5.5f;
    query.Shapes.push_back(Ground(0.0f, 5.0f, 3.0f));
    query.HasPreferArc = true;
    query.PreferBearing = float(M_PI);          // behind a victim facing 0
    query.PreferHalfArc = float(M_PI_4);

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    EscapeSpot const& spot = choice.Safe.front();
    CHECK(spot.KeepsPosture);
    CHECK(spot.X < 0.0f);
    CHECK(std::fabs(std::atan2(spot.Y, spot.X)) >= float(M_PI) - float(M_PI_4) - 0.001f);
    CHECK(std::hypot(spot.X, spot.Y - 5.0f) > 3.0f + COMBAT_SPOT_CLEARANCE);
}

TEST_CASE("Escape chooser: an announced impact's toward point takes the bot through the field toward it, not to the open side behind", "[bothazard]")
{
    // A field of forming impacts between the bot and the toward point (the platform's centre at x 605), the open tip behind it.
    EscapeQuery query;
    query.BotX = 676.0f;
    query.BotY = -2.0f;
    for (auto const& [x, y] : { std::pair{ 676.0f, -2.0f }, { 668.0f, -2.0f }, { 668.0f, 8.0f }, { 668.0f, -12.0f }, { 660.0f, 3.0f },
             { 660.0f, -7.0f }, { 676.0f, 10.0f }, { 676.0f, -14.0f }, { 652.0f, -2.0f } })
        query.Shapes.push_back(Ground(x, y, 7.5f));

    // With the group's centre on the field: the nearest open spot is the tip, behind the field.
    query.HasToward = true;
    query.TowardX = 670.0f;
    query.TowardY = 0.0f;
    EscapeChoice const group = ChooseEscapeSpot(query);
    REQUIRE_FALSE(group.Safe.empty());
    CHECK(group.Safe.front().X > 676.0f);

    // With the impact's toward point: a spot nearer to it than the bot, past the field if it must.
    query.TowardImpact = true;
    query.TowardX = 605.0f;
    query.TowardY = 2.0f;
    EscapeChoice const toward = ChooseEscapeSpot(query);
    REQUIRE_FALSE(toward.Safe.empty());
    EscapeSpot const& spot = toward.Safe.front();
    CHECK(std::hypot(spot.X - 605.0f, spot.Y - 2.0f) < std::hypot(676.0f - 605.0f, -2.0f - 2.0f));
    CHECK(spot.X < 676.0f);
    CHECK(spot.Travel <= TOWARD_IMPACT_RING_YD + 0.1f);
    for (EscapeShape const& shape : query.Shapes)
        CHECK(std::hypot(spot.X - shape.X, spot.Y - shape.Y) > shape.Radius);
}

TEST_CASE("Sweep escape: behind, past the end and past the reach stay; ahead waits, then runs on; caught crosses behind", "[bothazard]")
{
    // A beam from the origin starting at bearing 0, turning counter-clockwise through half a turn in 14 s, 60 degrees wide,
    // 52 yd long; it has turned 45 degrees.
    SweepQuery query;
    query.Reach = 52.0f;
    query.StartBearing = 0.0f;
    query.Turn = 1.0f;
    query.RateRad = float(M_PI) / 14.0f;
    query.TotalRad = float(M_PI);
    query.BeamHalfAngle = float(M_PI) / 6.0f;
    query.ProgressRad = float(M_PI) / 4.0f;
    query.SpeedYd = 7.0f;
    query.Clearance = 2.0f;
    auto place = [&query](float bearingDeg, float r)
    {
        query.BotX = r * std::cos(bearingDeg * float(M_PI) / 180.0f);
        query.BotY = r * std::sin(bearingDeg * float(M_PI) / 180.0f);
        return SweepEscape(query);
    };
    auto bearingOf = [](std::pair<float, float> const& point) { return std::atan2(point.second, point.first) * 180.0f / float(M_PI); };

    CHECK(place(-20.0f, 30.0f).Place == SweepPlace::Behind);          // swept already
    CHECK(place(-20.0f, 30.0f).Points.empty());
    CHECK(place(-120.0f, 30.0f).Place == SweepPlace::NeverSwept);     // past the end bearing (180 + 30)
    CHECK(place(100.0f, 70.0f).Place == SweepPlace::OutOfReach);
    // Held near the edges: just behind the trailing edge, past the end bearing, just past the reach; not far behind it.
    CHECK(place(0.0f, 30.0f).Place == SweepPlace::Behind);
    CHECK(place(0.0f, 30.0f).NearEdge);
    CHECK_FALSE(place(-20.0f, 30.0f).NearEdge);
    CHECK(place(-120.0f, 30.0f).NearEdge);
    CHECK(place(100.0f, 58.0f).NearEdge);
    CHECK_FALSE(place(100.0f, 70.0f).NearEdge);

    // Near the caster, 160 degrees, the beam 6 s away: the bot stays and fights.
    SweepEscapeResult const early = place(160.0f, 15.0f);
    CHECK(early.Place == SweepPlace::Ahead);
    CHECK(early.Waiting);
    CHECK(early.Points.empty());

    // The beam has turned 110 degrees: the bot outruns it, and runs on counter-clockwise.
    query.ProgressRad = 110.0f * float(M_PI) / 180.0f;
    SweepEscapeResult const ahead = place(160.0f, 15.0f);
    CHECK(ahead.Place == SweepPlace::Ahead);
    CHECK_FALSE(ahead.Waiting);
    CHECK(ahead.RunSpeedClear);
    REQUIRE_FALSE(ahead.Points.empty());
    float const stepDeg = bearingOf(ahead.Points.front());
    CHECK((stepDeg > 160.0f || stepDeg < -130.0f));
    query.ProgressRad = float(M_PI) / 4.0f;

    // In the beam: across to behind it.
    SweepEscapeResult const inBeam = place(45.0f, 30.0f);
    CHECK(inBeam.Place == SweepPlace::Caught);
    CHECK_FALSE(inBeam.RunSpeedClear);
    REQUIRE_FALSE(inBeam.Points.empty());
    CHECK(bearingOf(inBeam.Points.front()) < 45.0f - 30.0f);

    // Clockwise: the mirror.
    query.Turn = -1.0f;
    CHECK(place(20.0f, 30.0f).Place == SweepPlace::Behind);
    CHECK(place(-160.0f, 15.0f).Place == SweepPlace::Ahead);
}

TEST_CASE("Sweep escape: a box beam standing at its start is left sideways behind its start edge", "[bothazard]")
{
    // The Twin Fangs torrent: a box 6 yd either side of its line (plus the bot's reach), 75 yd long, 190 degrees in 14 s,
    // starting in 4 s on bearing 0; the bot stands on the line 70 yd out.
    SweepQuery query;
    query.Reach = 75.0f;
    query.StartBearing = 0.0f;
    query.Turn = 1.0f;
    query.RateRad = 190.0f * float(M_PI) / 180.0f / 14.0f;
    query.TotalRad = 190.0f * float(M_PI) / 180.0f;
    query.BeamHalfAngle = std::atan(6.0f / 22.0f);
    query.BeamHalfWidthYd = 7.0f;
    query.StartsInMs = 4000;
    query.SpeedYd = 7.0f;
    query.Clearance = 2.0f;
    query.BotX = 70.0f;
    query.BotY = 0.0f;
    SweepEscapeResult const result = SweepEscape(query);
    CHECK(result.Place == SweepPlace::Ahead);
    CHECK(result.RunSpeedClear);
    REQUIRE_FALSE(result.Points.empty());
    // Out past the reach or behind the start edge (clockwise of it), a short step either way, not round the sweep.
    std::pair<float, float> const first = result.Points.front();
    CHECK((first.second < -7.0f || std::hypot(first.first, first.second) > 77.0f));
    CHECK(std::hypot(first.first - 70.0f, first.second) < 12.0f);
    bool behindOffered = false;
    for (std::pair<float, float> const& point : result.Points)
        behindOffered = behindOffered || (point.second < -7.0f && std::hypot(point.first - 70.0f, point.second) < 12.0f);
    CHECK(behindOffered);

    // Two bots on one spot with their own spread leave for spots apart.
    SweepQuery spread = query;
    spread.SpreadRad = 0.28f;
    spread.SpreadYd = 3.0f;
    SweepEscapeResult const other = SweepEscape(spread);
    REQUIRE_FALSE(other.Points.empty());
    float apart = 1000.0f;
    for (std::pair<float, float> const& point : other.Points)
        apart = std::min(apart, std::hypot(point.first - first.first, point.second - first.second));
    CHECK(apart > 2.5f);

    // A bot 30 yd out at 25 degrees ahead, the beam 1 s into its turn at run speed 7: the beam turns 13.6 degrees a second,
    // 7 yd a second at 30 yd, and catches the walk across; at 1.6 times the speed one walk clears.
    query.StartsInMs = 0;
    query.ProgressRad = 13.6f * float(M_PI) / 180.0f;
    query.BotX = 30.0f * std::cos(25.0f * float(M_PI) / 180.0f);
    query.BotY = 30.0f * std::sin(25.0f * float(M_PI) / 180.0f);
    SweepEscapeResult const fast = SweepEscape(query);
    CHECK((fast.Place == SweepPlace::Caught || !fast.RunSpeedClear));
}

TEST_CASE("Least-bad score: a still creature's reach is a whole shape and overlapping reaches add up", "[bothazard]")
{
    BotHazard::EscapeQuery query;
    query.Clearance = 0.0f;
    BotHazard::EscapeShape reachA;
    reachA.X = 0.0f;
    reachA.Y = 0.0f;
    reachA.Radius = 6.0f;
    reachA.Weight = BotHazard::REACH_SHAPE_WEIGHT;
    BotHazard::EscapeShape reachB = reachA;
    reachB.X = 8.0f;
    query.Shapes = { reachA, reachB };

    float const one = BotHazard::ScoreSpotDepth(query, -4.0f, 0.0f);
    float const both = BotHazard::ScoreSpotDepth(query, 4.0f, 0.0f);
    float const clear = BotHazard::ScoreSpotDepth(query, 0.0f, 20.0f);
    REQUIRE(clear == 0.0f);
    REQUIRE(one >= 1000.0f);
    REQUIRE(both >= 2000.0f);
    REQUIRE(one < both);
}

TEST_CASE("Escape chooser: a walk through a still creature's reach comes after one that leaves the victim's back", "[bothazard]")
{
    // A melee dealer just outside a reach that lies between it and the spots behind its victim.
    EscapeQuery query;
    query.BotX = 0.0f;
    query.BotY = 0.0f;
    query.HasVictim = true;
    query.VictimX = 12.0f;
    query.VictimY = 0.0f;
    query.HoldLimit = 16.0f;
    query.HasPreferArc = true;
    query.PreferBearing = 0.0f;
    query.PreferHalfArc = 0.8f;
    EscapeShape touch = Ground(3.8f, 0.3f, 3.0f);
    touch.Touch = true;
    query.Shapes.push_back(touch);
    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    auto const clearYd = [&](EscapeSpot const& spot)
    {
        float const lengthSq = spot.X * spot.X + spot.Y * spot.Y;
        float const t = std::clamp((touch.X * spot.X + touch.Y * spot.Y) / lengthSq, 0.0f, 1.0f);
        return std::hypot(spot.X * t - touch.X, spot.Y * t - touch.Y);
    };
    REQUIRE(clearYd(choice.Safe.front()) >= touch.Radius);
}

TEST_CASE("Escape rings reach out far enough to leave a field of reaches", "[bothazard]")
{
    BotHazard::EscapeQuery query;
    query.Clearance = 2.0f;
    // A bot at the origin with no victim, inside a field of reaches 6 yd wide reaching 24 yd out on every side.
    for (float const x : { -12.0f, 0.0f, 12.0f })
        for (float const y : { -12.0f, 0.0f, 12.0f })
        {
            BotHazard::EscapeShape shape;
            shape.X = x;
            shape.Y = y;
            shape.Radius = 12.0f;
            shape.Weight = BotHazard::REACH_SHAPE_WEIGHT;
            query.Shapes.push_back(shape);
        }
    BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    for (BotHazard::EscapeSpot const& spot : choice.Safe)
        REQUIRE(BotHazard::IsEscapeSpotSafe(query, spot.X, spot.Y));
}

namespace
{
    /// Nine still creatures on a 28 yd arena, the bot by the boss and one of them 3.4 yd from it; each is a shape of
    /// \a radius between the centres.
    BotHazard::EscapeQuery StillField(float radius)
    {
        BotHazard::EscapeQuery query;
        query.Clearance = BotHazard::COMBAT_SPOT_CLEARANCE;
        query.BotX = 5010.9f;
        query.BotY = -4847.7f;
        query.HasArena = true;
        query.ArenaX = 4996.0f;
        query.ArenaY = -4849.0f;
        query.ArenaRadius = 28.0f;
        for (auto const& [x, y] : std::initializer_list<std::pair<float, float>>{ { 5020.7f, -4860.7f }, { 4991.1f, -4846.5f },
            { 5013.2f, -4830.7f }, { 4999.6f, -4829.2f }, { 5006.7f, -4870.7f }, { 5014.2f, -4847.5f }, { 4983.3f, -4837.0f },
            { 4978.2f, -4869.3f }, { 4970.1f, -4850.3f } })
        {
            BotHazard::EscapeShape shape;
            shape.X = x;
            shape.Y = y;
            shape.Radius = radius;
            query.Shapes.push_back(shape);
        }
        return query;
    }
}

TEST_CASE("A field of still creatures leaves a short way out of the touched one", "[bothazard]")
{
    BotHazard::EscapeQuery query = StillField(3.0f);
    // In reach of the hazard escape's own margin, not of a spot's clearance.
    REQUIRE_FALSE(BotHazard::IsEscapeSpotSafe(query, query.BotX, query.BotY));
    // The melee reach of the boss holds the way out.
    query.HasVictim = true;
    query.VictimX = 5006.5f;
    query.VictimY = -4848.7f;
    query.HoldLimit = 9.0f;
    BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    CHECK(choice.Safe.front().Travel <= 8.0f);
    CHECK(BotHazard::IsEscapeSpotSafe(query, choice.Safe.front().X, choice.Safe.front().Y));
}

TEST_CASE("The cast areas of nine still creatures, measured from their centres, leave a spot in the arena", "[bothazard]")
{
    BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(StillField(9.5f));
    REQUIRE_FALSE(choice.Safe.empty());
    // With the creatures' own combat reach added the same field has fewer.
    CHECK(BotHazard::ChooseEscapeSpot(StillField(13.5f)).Safe.size() < choice.Safe.size());
}

TEST_CASE("Escape budget: the far side of an impact is not in time, the near edge is", "[bothazard]")
{
    // Forceful Slam 1.5 s before it lands, a melee member at the circle's edge: 17.6 yd to the spot behind the boss, 3 yd back out.
    float const budget = EscapeBudgetYd(7.0f, 1475, 250);
    CHECK(budget > 3.0f);
    CHECK(budget < 17.6f);
    // At the cast's start (5 s) the same far spot is in time.
    CHECK(EscapeBudgetYd(7.0f, 5000, 250) > 17.6f);
    CHECK(EscapeBudgetYd(7.0f, 200, 250) == 0.0f);
}

TEST_CASE("A member breaks another's prison in a cast area until its walk out needs the time left", "[bothazard]")
{
    // Pulverize: 4 s, 12 yd out at 7 yd/s.
    CHECK(StaysForPrison(4000, 12.0f, 7.0f));
    CHECK(StaysForPrison(2600, 12.0f, 7.0f));
    CHECK_FALSE(StaysForPrison(2400, 12.0f, 7.0f));
    CHECK_FALSE(StaysForPrison(4000, 24.0f, 7.0f));     // the way out leads round
    CHECK_FALSE(StaysForPrison(0, 0.0f, 7.0f));
}

TEST_CASE("A member a few steps from the prison it is ordered to break goes to it before it leaves the cast area", "[bothazard]")
{
    // Pulverize has 4 s left; the prison is 7 yd on, the way out from it 12 yd.
    CHECK(WalksToPrison(4000, 7.0f, 12.0f, 9.6f));
    // At a slower run it would strike it for less than a second.
    CHECK_FALSE(WalksToPrison(4000, 7.0f, 12.0f, 7.0f));
    CHECK(WalksToPrison(4000, 2.0f, 12.0f, 7.0f));
    CHECK_FALSE(WalksToPrison(3000, 7.0f, 12.0f, 9.6f));
    CHECK_FALSE(WalksToPrison(0, 0.5f, 0.0f, 9.6f));
}

TEST_CASE("A member stays in a cast area for the prison of another that is nearest to its end", "[bothazard]")
{
    // 3 s left, the way out 12 yd: both can be struck, the second has less health left.
    std::vector<StandingPrison> prisons = { { 80.0f, 0.0f, 12.0f }, { 30.0f, 0.0f, 12.0f } };
    CHECK(PrisonToStayFor(prisons, 3000, 7.0f) == 1);
    // One a walk away with no time to strike it is passed over.
    prisons[1].ToYd = 6.0f;
    CHECK(PrisonToStayFor(prisons, 3000, 7.0f) == 0);
    // Too late for the walk out, or no prison left: it leaves.
    CHECK(PrisonToStayFor(prisons, 2400, 7.0f) == -1);
    CHECK(PrisonToStayFor({ }, 4000, 7.0f) == -1);
}

TEST_CASE("A front arc hits a member inside the caster's body whatever its bearing", "[BotHazardEscape]")
{
    float const half = float(M_PI) / 4.0f;
    // behind the caster, 1.9 yd from its centre: inside the 2 yd body
    CHECK(FrontArcHits(float(M_PI), half, 1.9f, 2.0f));
    // behind it at melee range: outside the arc
    CHECK_FALSE(FrontArcHits(float(M_PI), half, 4.0f, 2.0f));
    CHECK(FrontArcHits(-half + 0.01f, half, 10.0f, 2.0f));
    CHECK_FALSE(FrontArcHits(half + 0.01f, half, 10.0f, 2.0f));
}

TEST_CASE("Moving hazard: a wandering creature counts for a bot in its way, not for one beside or behind it", "[bothazard]")
{
    TravelLine const line = TravelTo(0.0f, 0.0f, 20.0f, 0.0f);
    REQUIRE(line.Moving);
    float const speed = 7.0f;
    float const width = 2.5f + 1.5f + COMBAT_TRIGGER_MARGIN;
    // 7 yd/s for 1.5 s: 10.5 yd ahead and the width past it.
    CHECK(OnTravelLine(line, speed, 12.0f, 0.0f, width, MOVING_CREATURE_AHEAD_MS));
    CHECK_FALSE(OnTravelLine(line, speed, 16.0f, 0.0f, width, MOVING_CREATURE_AHEAD_MS));
    CHECK_FALSE(OnTravelLine(line, speed, 8.0f, 5.5f, width, MOVING_CREATURE_AHEAD_MS));
    CHECK_FALSE(OnTravelLine(line, speed, -6.0f, 0.0f, width, MOVING_CREATURE_AHEAD_MS));
    // A path that ends short of the bot does not reach it.
    CHECK_FALSE(OnTravelLine(TravelTo(0.0f, 0.0f, 4.0f, 0.0f), speed, 12.0f, 0.0f, width, MOVING_CREATURE_AHEAD_MS));
    // One that has arrived covers no line.
    CHECK_FALSE(TravelTo(0.0f, 0.0f, 0.3f, 0.0f).Moving);
}

TEST_CASE("Moving hazard: a walk meets a wandering creature on its way, not one that has gone by", "[bothazard]")
{
    float const width = 5.0f;
    TravelLine const still;
    // It stands across the straight walk, or 8 yd beside it.
    CHECK(WalkMeets(still, 0.0f, 10.0f, 1.0f, 0.0f, 0.0f, 20.0f, 0.0f, 7.0f, width));
    CHECK_FALSE(WalkMeets(still, 0.0f, 10.0f, 8.0f, 0.0f, 0.0f, 20.0f, 0.0f, 7.0f, width));
    // It comes into the walk at 2.5 yd/s, or leaves it.
    CHECK(WalkMeets(TravelTo(10.0f, 7.5f, 10.0f, 0.0f), 2.5f, 10.0f, 7.5f, 0.0f, 0.0f, 20.0f, 0.0f, 7.0f, width));
    CHECK_FALSE(WalkMeets(TravelTo(10.0f, 4.0f, 10.0f, 20.0f), 2.5f, 10.0f, 4.0f, 0.0f, 0.0f, 20.0f, 0.0f, 7.0f, width));
    // A walk out of its reach does not meet it, a walk through it does.
    CHECK_FALSE(WalkMeets(still, 0.0f, 0.0f, 0.0f, 3.0f, 0.0f, 12.0f, 0.0f, 7.0f, width));
    CHECK(WalkMeets(still, 0.0f, 0.0f, 0.0f, 3.0f, 0.0f, -12.0f, 0.0f, 7.0f, width));
    // The straight step to a cast 20 yd off grazes a creature that hurts by touch 3.8 yd beside it; a first leg to the other side does not.
    float const touch = 5.0f;
    CHECK(WalkMeets(still, 0.0f, 8.0f, 3.8f, 0.0f, 0.0f, 20.0f, 0.0f, 7.0f, touch));
    CHECK_FALSE(WalkMeets(still, 0.0f, 8.0f, 3.8f, 0.0f, 0.0f, 8.0f, -4.0f, 7.0f, touch));
    // No walk meets nothing.
    CHECK_FALSE(WalkMeets(still, 0.0f, 6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 7.0f, width));
}

TEST_CASE("Hazards: a walk and an impact still to land", "[bothazard]")
{
    // Impact at the origin, 5.5 yd, in 1 s; the walk runs along x at 7 yd/s.
    REQUIRE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 1.0f, -10.0f, 0.0f, 10.0f, 0.0f, 7.0f));
    // It is through before the landing, or comes there after it.
    REQUIRE_FALSE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 3.0f, -10.0f, 0.0f, 10.0f, 0.0f, 7.0f));
    REQUIRE_FALSE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 0.3f, -10.0f, 0.0f, 10.0f, 0.0f, 7.0f));
    // A walk that ends in it.
    REQUIRE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 5.0f, -10.0f, 0.0f, 0.0f, 0.0f, 7.0f));
    // From inside: a way out is none, a way across it is.
    REQUIRE_FALSE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 0.1f, -4.0f, 0.0f, -12.0f, 0.0f, 7.0f));
    REQUIRE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 0.3f, -5.0f, 0.0f, 12.0f, 0.0f, 7.0f));
}

TEST_CASE("Hazards: a strafe's arc and an impact still to land", "[bothazard]")
{
    // A strafe round a target from outside the circle that comes into it before the impact lands.
    std::vector<std::pair<float, float>> const arc = { { -4.5f, 6.6f }, { -2.0f, 6.2f }, { -0.3f, 5.5f } };
    REQUIRE(BotHazard::PathMeetsImpact(0.0f, 0.0f, 6.5f, 0.8f, arc, 7.0f));
    // It lands before the arc is there, or away from the arc.
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(0.0f, 0.0f, 6.5f, 0.1f, arc, 7.0f));
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(20.0f, 0.0f, 6.5f, 0.8f, arc, 7.0f));
    // The other way round leaves it alone; a way out from inside is none.
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(0.0f, 0.0f, 6.5f, 0.8f, { { -4.5f, 6.6f }, { -8.0f, 8.0f } }, 7.0f));
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(0.0f, 0.0f, 6.5f, 0.1f, { { -3.0f, 0.0f }, { -9.0f, 0.0f } }, 7.0f));
    // A charge of a few yards from melee reach ends in it.
    REQUIRE(BotHazard::PathMeetsImpact(0.0f, 0.0f, 6.5f, 0.45f, { { 4.3f, -7.9f }, { 3.4f, -4.1f } }, 25.0f));
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(0.0f, 0.0f, 6.5f, 0.45f, {}, 25.0f));
}

TEST_CASE("Hazards: a bot at the edge of a strike waits until it has landed", "[bothazard]")
{
    // A strike at the origin, 6.5 yd with the bot's reach and the margin; the bot stands 7 yd off and walks at 7 yd/s.
    std::vector<std::pair<float, float>> const back = { { 7.0f, 0.0f }, { 1.0f, 0.0f } };
    REQUIRE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 1.5f, back, 7.0f));
    // The landing time is known to a few tenths: just before and just after it count too.
    REQUIRE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 0.1f, back, 7.0f));
    // A walk across it that is out again by then goes on, one still inside waits.
    std::vector<std::pair<float, float>> const across = { { 7.0f, 0.0f }, { -20.0f, 0.0f } };
    REQUIRE_FALSE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 2.6f, across, 7.0f));
    REQUIRE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 1.5f, across, 7.0f));
    // Farther off it walks on until it is at the edge; a walk past it or away from it is none of its business.
    REQUIRE_FALSE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 2.5f, { { 14.0f, 0.0f }, { 1.0f, 0.0f } }, 7.0f));
    REQUIRE_FALSE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 1.5f, { { 7.0f, 0.0f }, { 7.0f, 12.0f } }, 7.0f));
    REQUIRE_FALSE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 1.5f, { { 7.0f, 0.0f }, { 20.0f, 0.0f } }, 7.0f));
    // Inside it the escape decides.
    REQUIRE_FALSE(BotHazard::WaitsForStrike(0.0f, 0.0f, 6.5f, 1.5f, { { 3.0f, 0.0f }, { 1.0f, 0.0f } }, 7.0f));
}

TEST_CASE("Hazards: the way out of one strike does not end in the next as it lands", "[bothazard]")
{
    // The bot stands in one circle; a second one lies on its nearest side out and strikes in the same moment.
    BotHazard::EscapeQuery query;
    query.Speed = 7.0f;
    query.Clearance = BotHazard::COMBAT_SPOT_CLEARANCE;
    query.Shapes.push_back({ .X = -2.0f, .Y = 0.0f, .Radius = 5.5f, .StrikesInSec = 1.2f });
    query.Shapes.push_back({ .X = 8.0f, .Y = 0.0f, .Radius = 5.5f, .StrikesInSec = 1.2f });
    BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    BotHazard::EscapeSpot const& spot = choice.Safe.front();
    for (BotHazard::EscapeShape const& shape : query.Shapes)
        REQUIRE(BotHazard::OutWhenItLands(shape, 0.0f, 0.0f, spot.X, spot.Y, query.Speed));
}

TEST_CASE("Hazards: only a walk to the spot is the escape", "[bothazard]")
{
    REQUIRE(BotHazard::MoveEndsAtSpot(true, 47.1f, -98.5f, 47.1f, -98.5f, 1.5f));
    REQUIRE(BotHazard::MoveEndsAtSpot(true, 47.9f, -99.0f, 47.1f, -98.5f, 1.5f));
    // A strafe that took its place ends elsewhere.
    REQUIRE_FALSE(BotHazard::MoveEndsAtSpot(true, 53.0f, -100.7f, 47.1f, -98.5f, 1.5f));
    // A walk that waits for its launch.
    REQUIRE(BotHazard::MoveEndsAtSpot(false, 0.0f, 0.0f, 47.1f, -98.5f, 1.5f));
}

TEST_CASE("The way out of a front arc is square to its side edge and nearer the caster", "[Bots]")
{
    float const half = float(M_PI) / 3.0f;
    // In the middle of a 120 degree arc at 31 yd: 15.5 yd along the edge, not 31 yd out beside it.
    BotHazard::ConeExit exit = BotHazard::NearestConeExit(31.0f, 0.0f, half, 5.0f);
    CHECK(std::fabs(exit.Along - 15.5f) < 0.01f);
    CHECK(exit.Across == 5.0f);
    // Near the edge it is a step aside; close to the caster it keeps clear of its body.
    CHECK(BotHazard::NearestConeExit(10.0f, half, half, 5.0f).Along == 10.0f);
    CHECK(BotHazard::NearestConeExit(6.0f, 0.0f, half, 5.0f).Along == BotHazard::CONE_MIN_DISTANCE);
}

TEST_CASE("PreferSpotsInReach: an escape that gives up its victim stays with the pack", "[BotHazard]")
{
    EscapeQuery query;
    query.Clearance = COMBAT_SPOT_CLEARANCE;
    query.Shapes.push_back({ .X = 0.0f, .Y = 0.0f, .Radius = 4.5f });
    auto const near = [](EscapeSpot const& spot) { return std::hypot(spot.X - 10.0f, spot.Y) <= 4.0f; };

    EscapeChoice choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    float const nearest = choice.Safe.front().Travel;
    size_t const count = choice.Safe.size();
    std::vector<ReachDisk> const pack = { { 10.0f, 0.0f, 4.0f } };

    SECTION("a spot in reach of a creature comes first")
    {
        PreferSpotsInReach(query, choice.Safe, pack, 4.0f);
        CHECK(choice.Safe.size() == count);
        CHECK(near(choice.Safe.front()));
        CHECK(choice.Safe.front().Travel <= nearest + 4.0f);
        CHECK(IsEscapeSpotSafe(query, choice.Safe.front().X, choice.Safe.front().Y));
    }
    SECTION("not one farther than the extra walk")
    {
        PreferSpotsInReach(query, choice.Safe, { { 25.0f, 0.0f, 4.0f } }, 4.0f);
        CHECK(choice.Safe.front().Travel == nearest);
    }
    SECTION("not one behind another pool")
    {
        query.Shapes.push_back({ .X = 6.5f, .Y = 0.0f, .Radius = 2.0f });
        choice = ChooseEscapeSpot(query);
        PreferSpotsInReach(query, choice.Safe, pack, 4.0f);
        CHECK(EscapeWalkOutOfGround(query, choice.Safe.front().X, choice.Safe.front().Y));
    }
    SECTION("no pack keeps the order")
    {
        PreferSpotsInReach(query, choice.Safe, {}, 4.0f);
        CHECK(choice.Safe.front().Travel == nearest);
    }
}

TEST_CASE("Bot hazard escape: the spots asked first lie on every side", "[BotHazard]")
{
    // The six nearest spots lie side by side along a drop; the next ones are behind the bot.
    std::vector<BotHazard::EscapeSpot> spots;
    for (float const x : { 0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f })
    {
        BotHazard::EscapeSpot spot;
        spot.X = x;
        spot.Y = 10.0f;
        spots.push_back(spot);
    }
    BotHazard::EscapeSpot behind;
    behind.Y = -12.0f;
    spots.push_back(behind);

    BotHazard::SpreadSpots(spots, 6.0f);
    REQUIRE(spots.size() == 7);
    REQUIRE(spots[0].X == 0.0f);        // the best one stays the first
    REQUIRE(spots[1].X == 6.0f);
    REQUIRE(spots[2].Y == -12.0f);
    REQUIRE(spots[3].X == 2.0f);        // the neighbours follow in their order
    REQUIRE(spots[6].X == 10.0f);

    std::vector<BotHazard::EscapeSpot> none;
    BotHazard::SpreadSpots(none, 6.0f);
    REQUIRE(none.empty());
}

TEST_CASE("Bot hazard escape: a ranged bot beside its victim is offered the short steps round itself", "[BotHazard]")
{
    // Den of Nalorakk: a Shaman on the north edge of a deck, its victim 5 yd south; a spear comes down on each member. North of -4851 is another floor.
    BotHazard::EscapeQuery query;
    query.BotX = 4881.71f;
    query.BotY = -4851.62f;
    query.HasVictim = true;
    query.VictimX = 4880.28f;
    query.VictimY = -4856.41f;
    query.HoldLimit = 44.0f;
    for (auto const& [x, y] : { std::pair(4881.71f, -4851.62f), std::pair(4882.89f, -4856.37f), std::pair(4888.97f, -4855.55f), std::pair(4884.76f, -4856.87f),
        std::pair(4877.88f, -4853.82f) })
    {
        BotHazard::EscapeShape spear;
        spear.X = x;
        spear.Y = y;
        spear.Radius = 2.5f;
        spear.StrikesInSec = 3.0f;
        query.Shapes.push_back(spear);
    }
    auto const search = [&query]
    {
        std::vector<BotHazard::EscapeSpot> spots = BotHazard::ChooseEscapeSpot(query).Safe;
        BotHazard::SpreadSpots(spots, 6.0f);
        return spots;
    };
    auto const nearestOnDeck = [](std::vector<BotHazard::EscapeSpot> const& spots)
    {
        float yd = 1000.0f;
        for (BotHazard::EscapeSpot const& spot : spots)
            if (spot.Y < -4851.7f)
                yd = std::min(yd, spot.Travel);
        return yd;
    };
    auto const firstOnDeck = [](std::vector<BotHazard::EscapeSpot> const& spots)
        { return std::find_if(spots.begin(), spots.end(), [](BotHazard::EscapeSpot const& spot) { return spot.Y < -4851.7f; }) - spots.begin(); };
    std::vector<BotHazard::EscapeSpot> const victims = search();
    query.OwnRings = true;
    std::vector<BotHazard::EscapeSpot> const both = search();
    INFO("round the victim: " << victims.size() << " spots, the first on the deck is number " << firstOnDeck(victims) << ", the nearest " << nearestOnDeck(victims)
        << " yd; with the bot's rings: " << both.size() << ", " << firstOnDeck(both) << ", " << nearestOnDeck(both));
    CHECK(both.size() > victims.size());
    CHECK(nearestOnDeck(both) < nearestOnDeck(victims));
    CHECK(nearestOnDeck(both) <= 9.1f);
}

TEST_CASE("Bot hazard escape: the best spots out of lasting ground are asked first, then every other side", "[BotHazard]")
{
    std::vector<BotHazard::EscapeSpot> spots;
    for (float const x : { 0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f })
    {
        BotHazard::EscapeSpot spot;
        spot.X = x;
        spot.Y = 10.0f;
        spots.push_back(spot);
    }
    BotHazard::EscapeSpot behind;
    behind.Y = -12.0f;
    spots.push_back(behind);

    BotHazard::SpreadSpots(spots, 6.0f, 3);
    REQUIRE(spots.size() == 7);
    REQUIRE(spots[0].X == 0.0f);
    REQUIRE(spots[1].X == 2.0f);
    REQUIRE(spots[2].X == 4.0f);
    REQUIRE(spots[3].X == 10.0f);       // the first one 6 yd from all three
    REQUIRE(spots[4].Y == -12.0f);      // the other side before the neighbours
    REQUIRE(spots[5].X == 6.0f);
    REQUIRE(spots[6].X == 8.0f);

    std::vector<BotHazard::EscapeSpot> few(spots.begin(), spots.begin() + 2);
    BotHazard::SpreadSpots(few, 6.0f, 4);
    REQUIRE(few.size() == 2);
    REQUIRE(few[1].X == 2.0f);
}

TEST_CASE("Bot hazard escape: on a rock with one way down the other sides are asked within the budget", "[BotHazard]")
{
    // The bot stands in a pool on top of a rock beside two more. The navmesh of the place gives a short way to these spots alone, all
    // to the north; the spots nearest to the bot lie past the drop on the other sides.
    BotHazard::EscapeQuery query;
    query.BotX = 4148.2f;
    query.BotY = -5155.12f;
    for (auto const& [x, y] : { std::pair(4143.0f, -5157.83f), std::pair(4139.12f, -5155.38f), std::pair(4147.28f, -5155.67f) })
    {
        BotHazard::EscapeShape pool;
        pool.X = x;
        pool.Y = y;
        pool.Radius = 4.0f;
        query.Shapes.push_back(pool);
    }
    std::vector<std::pair<float, float>> const reached = { { 4145.9f, -5146.4f }, { 4151.3f, -5143.5f }, { 4148.2f, -5143.1f },
        { 4145.1f, -5143.5f }, { 4142.2f, -5144.7f }, { 4158.8f, -5144.5f }, { 4155.7f, -5142.1f }, { 4152.1f, -5140.6f },
        { 4148.2f, -5140.1f }, { 4144.3f, -5140.6f }, { 4165.6f, -5150.5f }, { 4163.8f, -5146.1f }, { 4160.9f, -5142.4f },
        { 4157.2f, -5139.5f }, { 4152.9f, -5137.7f }, { 4148.2f, -5137.1f }, { 4143.5f, -5137.7f }, { 4139.2f, -5139.5f } };
    auto const firstUsable = [&reached](std::vector<BotHazard::EscapeSpot> const& spots)
    {
        for (std::size_t i = 0; i < spots.size(); ++i)
            for (auto const& [x, y] : reached)
                if (std::hypot(spots[i].X - x, spots[i].Y - y) < 0.3f)
                    return i;
        return spots.size();
    };
    std::vector<BotHazard::EscapeSpot> spots = BotHazard::ChooseEscapeSpot(query).Safe;
    REQUIRE(firstUsable(spots) >= 12);
    BotHazard::SpreadSpots(spots, 6.0f, 4);
    CHECK(firstUsable(spots) < 12);
}

TEST_CASE("Moving hazard: a wandering creature with a few yards to go stays about where it is", "[bothazard]")
{
    Hazard still;
    still.Wanders = true;
    Hazard drifting = still;
    drifting.Moving = true;
    drifting.MoveLeftYd = WANDER_STAY_YD - 1.0f;
    Hazard crossing = drifting;
    crossing.MoveLeftYd = WANDER_STAY_YD + 1.0f;
    Hazard area;
    CHECK(StaysAbout(still));
    CHECK(StaysAbout(drifting));
    CHECK_FALSE(StaysAbout(crossing));
    CHECK_FALSE(StaysAbout(area));
    std::vector<Hazard> const left = WithoutStayers({ still, crossing, drifting, area });
    REQUIRE(left.size() == 2);
    CHECK(left[0].Moving);
    CHECK_FALSE(left[1].Wanders);
}

TEST_CASE("Hazard escape: a member that fights at range is not held to a target beside it", "[bothazard]")
{
    using BotHazard::HoldYd;
    CHECK(HoldYd(true, true, 3.0f, 6.0f) == 6.0f);
    CHECK(HoldYd(true, false, 9.0f, 6.0f) == 9.0f);
    CHECK(HoldYd(false, false, 2.3f, 6.0f) == BotHazard::HOLD_RANGED_YD);
    CHECK(HoldYd(false, false, 28.0f, 6.0f) == 28.0f);
}

TEST_CASE("The spots of a cast that lands at the players' places strike after the cast, when their missile lands", "[Bots][hazard]")
{
    // The cast ends at 2000 ms, its missile takes 500 ms.
    REQUIRE(BotHazard::SpotsStrikeAtMs(2000, 500, 0) == 2500);
    // The cast is over and the missile is in the air.
    REQUIRE(BotHazard::SpotsStrikeAtMs(2000, 500, 2300) == 2500);
    // It is late by a map update: it strikes any moment.
    REQUIRE(BotHazard::SpotsStrikeAtMs(2000, 500, 2500) == 2501);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2000, 500, 2700) == 0);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2000, 0, 2300) == 0);

    // The spots stay from the cast's start until the scan after the strike, whether or not a scan ran meanwhile.
    BotHazard::SpotTiming spots{ 2000, 500 };
    REQUIRE(spots.See(true, 1000, 1000));
    REQUIRE(spots.See(false, 0, 2300));
    REQUIRE(spots.CastEndsAtMs == 2300);
    for (int64 now = 2500; now <= 3300; now += 200)
        REQUIRE(spots.See(false, 0, now));
    REQUIRE_FALSE(spots.See(false, 0, 3301));

    // The server stood still for 3 s: the cast still runs, and its spots strike after it.
    BotHazard::SpotTiming late{ 2000, 500 };
    REQUIRE(late.See(true, 530, 5000));
    REQUIRE(late.CastEndsAtMs == 5530);
    REQUIRE(late.See(false, 0, 5540));

    // Stopped at 800 ms of 2000: no spot strikes.
    BotHazard::SpotTiming stopped{ 2000, 500 };
    REQUIRE_FALSE(stopped.See(false, 0, 800));

    // The cast ended in a long map update: the timer of the last scan still had most of that update left.
    BotHazard::SpotTiming update{ 2000, 500 };
    REQUIRE(update.See(true, 250, 1750));
    REQUIRE(update.See(false, 0, 1800));
    REQUIRE(update.CastEndsAtMs == 1800);
}

TEST_CASE("A strike is over when it has landed, not when its time has passed", "[Bots][hazard]")
{
    // The server stood still in the cast: the scan after it reads a timer with the whole pause left, and the cast ends in that update. It was not stopped.
    BotHazard::SpotTiming paused{ 2000, 1000 };
    REQUIRE(paused.See(true, 1000, 1000));
    REQUIRE(paused.See(true, 757, 1243));
    REQUIRE(paused.See(true, 757, 2387));
    REQUIRE(paused.CastEndsAtMs == 3144);
    REQUIRE(paused.See(false, 0, 2420));
    REQUIRE(paused.CastEndsAtMs == 2420);
    REQUIRE(paused.Delay.LateMs == 0);
    // One stopped early in its cast after such a pause strikes nobody.
    BotHazard::SpotTiming stopped{ 2000, 1000 };
    REQUIRE(stopped.See(true, 2000, 1000));
    REQUIRE_FALSE(stopped.See(false, 0, 2300));

    // A pause between the throw and the landing holds the strike up by as much at most: any moment until then.
    REQUIRE(paused.See(false, 0, 3020));
    REQUIRE(paused.Delay.LateMs == 600);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2420, 1000, 3500, 600) == 3501);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2420, 1000, 4219, 600) == 4220);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2420, 1000, 4220, 600) == 0);
    REQUIRE(paused.See(false, 0, 3220));
    REQUIRE(paused.Delay.LateMs == 600);

    // Updates of the usual length hold nothing up, and no pause for more than the bound.
    BotHazard::StrikeDelay delay;
    for (int64 now = 1000; now <= 3000; now += 200)
        delay.See(now);
    REQUIRE(delay.LatestMs(3000) == 3200);
    delay.See(33000);
    REQUIRE(delay.LatestMs(3000) == 3200 + BotHazard::STRIKE_LATE_MAX_MS);

    // Before a late strike no walk goes into its circle, though it is outside at the first moment the strike may come.
    REQUIRE_FALSE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 0.0f, -7.0f, 0.0f, 0.0f, 0.0f, 7.0f));
    REQUIRE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 0.0f, 0.5f, -7.0f, 0.0f, 0.0f, 0.0f, 7.0f));
    REQUIRE_FALSE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 0.0f, 0.5f, -7.0f, 0.0f, -14.0f, 0.0f, 7.0f));
    REQUIRE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 1.0f, 1.0f, -10.0f, 0.0f, 10.0f, 0.0f, 7.0f));
}

TEST_CASE("Hazards: a cast of another copy of the dungeon is not this one", "[bothazard]")
{
    ObjectGuid const cast = ObjectGuid::Create<HighGuid::Cast>(3, 2825, 1235623, 40211);
    ObjectGuid const next = ObjectGuid::Create<HighGuid::Cast>(3, 2825, 1235623, 40212);
    CHECK(BotHazard::SameCast(51, cast, 51, cast));
    CHECK_FALSE(BotHazard::SameCast(51, cast, 48, cast));
    CHECK_FALSE(BotHazard::SameCast(51, cast, 51, next));
}

TEST_CASE("Hazards: a bot at its spot is stopped when an older walk would carry it on", "[bothazard]")
{
    // The spot is 1.3 yd off, the older walk ends 20 yd away beyond the circle.
    bool const arrived = BotHazard::ArrivedAtSpot(1.3f, true, false);
    CHECK(BotHazard::HaltsAtSpot(arrived, true, BotHazard::MoveEndsAtSpot(true, -9.0f, -17.0f, 1.3f, 0.0f, 1.5f)));
    CHECK_FALSE(BotHazard::HaltsAtSpot(arrived, true, BotHazard::MoveEndsAtSpot(true, 1.0f, 0.5f, 1.3f, 0.0f, 1.5f)));
    CHECK_FALSE(BotHazard::HaltsAtSpot(BotHazard::ArrivedAtSpot(3.0f, true, false), true, false));
    CHECK_FALSE(BotHazard::HaltsAtSpot(arrived, false, false));
}

TEST_CASE("Hazards: nobody goes through a circle in its last second", "[bothazard]")
{
    // A sprinter would be through as it strikes; the same walk well before the strike is left alone.
    REQUIRE_FALSE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 1.2f, -6.0f, 0.0f, 12.0f, 0.0f, 12.0f));
    REQUIRE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 1.2f, 1.2f, -6.0f, 0.0f, 12.0f, 0.0f, 12.0f));
    REQUIRE_FALSE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 3.0f, 3.0f, -6.0f, 0.0f, 12.0f, 0.0f, 12.0f));
    // From inside a way out is free.
    REQUIRE_FALSE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 0.3f, 0.3f, 2.8f, 0.0f, 9.0f, 0.0f, 7.0f));
    REQUIRE(BotHazard::WaitsForStrike(0.0f, 0.0f, 5.5f, 0.9f, { { 6.0f, 0.0f }, { -12.0f, 0.0f } }, 14.0f));
}

TEST_CASE("Hazards: an announced impact is a strike at a spot", "[bothazard]")
{
    BotHazard::Hazard hazard;
    hazard.HasPoint = true;
    hazard.LandsAtMs = hazard.StrikesAtMs = 1000;
    CHECK(BotHazard::StrikesSpot(hazard));
    CHECK_FALSE(BotHazard::StrikesPoint(hazard));
    hazard.HasToward = true;
    CHECK_FALSE(BotHazard::StrikesSpot(hazard));

    // From 2.8 yd beside the centre the best spot is on the near side, and the member is out as it strikes.
    BotHazard::EscapeQuery query;
    query.Speed = 7.0f;
    query.Clearance = BotHazard::COMBAT_SPOT_CLEARANCE;
    query.BotX = 2.8f;
    query.Shapes.push_back({ .X = 0.0f, .Y = 0.0f, .Radius = 4.0f, .StrikesInSec = 0.95f });
    BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    CHECK(choice.Safe.front().X > 2.8f);
    CHECK(BotHazard::OutWhenItLands(query.Shapes.front(), 2.8f, 0.0f, choice.Safe.front().X, choice.Safe.front().Y, query.Speed));
}

TEST_CASE("A cast that lands its area at some members sends all but the caster's victim apart in its last seconds", "[Bots][hazard]")
{
    using BotHazard::CastMark;
    REQUIRE_FALSE(BotHazard::MembersWalkApart(4000, false, CastMark::None));
    REQUIRE(BotHazard::MembersWalkApart(3000, false, CastMark::None));
    REQUIRE(BotHazard::MembersWalkApart(200, false, CastMark::None));
    REQUIRE_FALSE(BotHazard::MembersWalkApart(0, false, CastMark::None));
    REQUIRE_FALSE(BotHazard::MembersWalkApart(2000, true, CastMark::None));
}

TEST_CASE("Of a cast whose targets are marked only the marked members walk apart", "[Bots][hazard]")
{
    using BotHazard::CastMark;
    REQUIRE(BotHazard::MembersWalkApart(3000, false, CastMark::Marked));
    REQUIRE(BotHazard::MembersWalkApart(3000, true, CastMark::Marked));
    REQUIRE_FALSE(BotHazard::MembersWalkApart(4000, false, CastMark::Marked));
    REQUIRE_FALSE(BotHazard::MembersWalkApart(2000, false, CastMark::Other));
}

TEST_CASE("A marked member without a better spot keeps the one it has until the cast lands", "[Bots][hazard]")
{
    std::pair<float, float> const spot{ 10.0f, 20.0f };
    std::pair<float, float> const bot{ 9.0f, 19.0f };
    REQUIRE((BotHazard::HeldDrop(true, true, spot, bot) == spot));
    REQUIRE((BotHazard::HeldDrop(true, false, spot, bot) == bot));
    REQUIRE_FALSE(BotHazard::HeldDrop(false, true, spot, bot).has_value());
    // An aura about to land where no member stands is not carried back among them.
    REQUIRE((BotHazard::HeldDrop(false, true, spot, bot, true) == bot));
}

TEST_CASE("The bearer of a carried area fights on until its walk is due", "[Bots][hazard]")
{
    // 14 yd at 7 yd/s, lengthened: 2.3 s, and a second to spare.
    REQUIRE(BotHazard::CarriedMayWait(14.0f, 7.0f, 4000));
    REQUIRE(BotHazard::CarriedMayWait(14.0f, 7.0f, 3400));
    REQUIRE_FALSE(BotHazard::CarriedMayWait(14.0f, 7.0f, 3200));
    REQUIRE_FALSE(BotHazard::CarriedMayWait(21.0f, 7.0f, 4000));
    REQUIRE_FALSE(BotHazard::CarriedMayWait(0.0f, 7.0f, 1000));
    REQUIRE_FALSE(BotHazard::CarriedMayWait(5.0f, 0.0f, 4000));
}

TEST_CASE("The marks of a cast are those of its caster in its own instance", "[Bots][hazard]")
{
    using BotHazard::CastMark;
    auto const guid = [](uint32 low) { return ObjectGuid::Create<HighGuid::Player>(low); };
    BotHazard::CastMarks marks;
    BotHazard::CastMarks::Cast const first{ 1, guid(500), 1296722 };
    BotHazard::CastMarks::Cast const second{ 2, guid(500), 1296722 };
    marks.Note(first, { guid(1), guid(2) }, 5000, 1000);
    marks.Note(second, { guid(11), guid(12) }, 5400, 1400);
    REQUIRE(marks.Of(first, guid(1), 2000) == CastMark::Marked);
    REQUIRE(marks.Of(first, guid(3), 2000) == CastMark::Other);
    REQUIRE(marks.Of(second, guid(11), 2000) == CastMark::Marked);
    REQUIRE(marks.Of(second, guid(1), 2000) == CastMark::Other);
    REQUIRE(marks.Of({ 3, guid(500), 1296722 }, guid(1), 2000) == CastMark::None);
    // the caster's next cast has its own; long after the landing there is none
    marks.Note(first, { guid(3), guid(4) }, 20800, 16800);
    REQUIRE(marks.Of(first, guid(1), 17000) == CastMark::Other);
    REQUIRE(marks.Of(first, guid(3), 30000) == CastMark::None);
}

TEST_CASE("The walk to a carried drop goes round the earlier drops", "[Bots][hazard]")
{
    BotHazard::EscapeQuery grounds;
    grounds.Shapes.push_back({ .X = 8.0f, .Y = 0.0f, .Radius = 6.0f });
    REQUIRE(BotHazard::WalkCrosses(grounds, 16.0f, 0.0f));
    REQUIRE_FALSE(BotHazard::WalkCrosses(grounds, -16.0f, 0.0f));
    std::vector<BotHazard::EscapeSpot> spots(3);
    spots[0].X = 16.0f;
    spots[1].Y = 16.0f;
    spots[2].X = -16.0f;
    BotHazard::PreferCleanWalks(grounds, spots);
    REQUIRE(spots[0].Y == 16.0f);
    REQUIRE(spots[1].X == -16.0f);
    REQUIRE(spots[2].X == 16.0f);
}

TEST_CASE("A drop at the end of a cast avoids the ground it would stand in before the members", "[Bots][hazard]")
{
    // an aura's bearer spares the members first
    REQUIRE(BotHazard::LeastBadCost(true, false) > 10.0f * BotHazard::LeastBadCost(false, false));
    REQUIRE(BotHazard::LeastBadCost(false, true) > BotHazard::LeastBadCost(true, true) + BotHazard::LEAST_BAD_CROSSING);
}

TEST_CASE("BotHazard carried drop: a spot in the margins alone comes before one inside an area", "[BotHazardEscape]")
{
    // half a yard inside one strike, against the margins of a member and of two strikes
    float const inside = BotHazard::LeastBadShapeCost(false, false, 7.5f, 8.0f, 1.0f);
    float const margins = BotHazard::LeastBadShapeCost(true, false, 8.1f, 8.0f, 3.0f) + 2.0f * BotHazard::LeastBadShapeCost(false, false, 8.1f, 8.0f, 1.0f);
    REQUIRE(margins < inside);
    REQUIRE(BotHazard::LeastBadShapeCost(true, false, 7.9f, 8.0f, 3.0f) > 10.0f * inside);
    REQUIRE(BotHazard::LeastBadShapeCost(true, false, 11.1f, 8.0f, 3.0f) == 0.0f);
    // the bearer of a cast_members area keeps the ground's margin as the ground
    REQUIRE(BotHazard::LeastBadShapeCost(false, true, 8.5f, 8.0f, 1.0f) > BotHazard::LeastBadCost(false, true));
}

TEST_CASE("BotHazard carried drop: a still shape's own clearance lets the drops lie side by side", "[BotHazardEscape]")
{
    BotHazard::CarriedQuery query;
    query.Base.Clearance = 3.0f;
    BotHazard::EscapeShape drop;
    drop.Radius = 9.5f;
    query.Base.Shapes = { drop };
    CHECK_FALSE(BotHazard::IsCarriedSpotSafe(query, 10.7f, 0.0f));
    query.Base.Shapes[0].Clearance = 1.0f;
    CHECK(BotHazard::IsCarriedSpotSafe(query, 10.7f, 0.0f));
    CHECK_FALSE(BotHazard::IsCarriedSpotSafe(query, 10.4f, 0.0f));
}

TEST_CASE("BotHazard carried drop: past the away cap the shorter walk wins", "[BotHazardEscape]")
{
    // The target the drop later charges stands 14 yd west of the bearer.
    BotHazard::CarriedQuery query;
    query.HasAway = true;
    query.AwayX = -14.0f;
    BotHazard::EscapeChoice const uncapped = BotHazard::ChooseCarriedSpot(query);
    REQUIRE_FALSE(uncapped.Safe.empty());
    query.AwayCapYd = 22.0f;
    BotHazard::EscapeChoice const capped = BotHazard::ChooseCarriedSpot(query);
    REQUIRE_FALSE(capped.Safe.empty());
    CHECK(capped.Safe.front().Travel <= 10.5f);
    CHECK(std::hypot(capped.Safe.front().X + 14.0f, capped.Safe.front().Y) >= 17.9f);
}

TEST_CASE("BotHazard: an announced impact's circle is ground a walk goes round", "[BotHazard]")
{
    BotHazard::Hazard impact;
    impact.HasPoint = true;
    impact.Radius = 6.0f;
    impact.LandsAtMs = 5000;
    REQUIRE(BotHazard::IsImpactGround(impact));
    BotHazard::Hazard point = impact;
    point.LandsAtMs = 0;
    REQUIRE_FALSE(BotHazard::IsImpactGround(point));
    BotHazard::Hazard line = impact;
    line.HalfWidth = 2.0f;
    REQUIRE_FALSE(BotHazard::IsImpactGround(line));
    BotHazard::Hazard cone = impact;
    cone.Frontal = true;
    REQUIRE_FALSE(BotHazard::IsImpactGround(cone));
}

TEST_CASE("ChooseCarriedSpot finds the pocket the rings step over", "[BotHazard]")
{
    // Areas on a 13 yd lattice round the bot with one left out: the free pocket there is about 3 yd wide.
    BotHazard::CarriedQuery query;
    query.Base.Clearance = 1.0f;
    query.MaxTravel = 24.0f;
    float const pocketX = 13.0f;
    float const pocketY = 13.0f;
    for (int32 i = -3; i <= 3; ++i)
        for (int32 j = -3; j <= 3; ++j)
            if (i != 1 || j != 1)
                query.Base.Shapes.push_back(Ground(float(i) * 13.0f, float(j) * 13.0f, 10.5f));
    BotHazard::EscapeChoice const choice = BotHazard::ChooseCarriedSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    for (BotHazard::EscapeSpot const& spot : choice.Safe)
    {
        REQUIRE(std::hypot(spot.X - pocketX, spot.Y - pocketY) < 3.0f);
        REQUIRE(BotHazard::IsCarriedSpotSafe(query, spot.X, spot.Y));
    }
}

TEST_CASE("BotHazard: an area that strikes by centre is counted without the player's reach", "[BotHazard]")
{
    BotHazard::SpellAreaRow row;
    REQUIRE(row.CountedRadius(8.0f) == 8.0f);
    row.ByCentre = true;
    // The escapes add the 1.5 yd of reach back: 8 yd from the area's centre.
    REQUIRE(row.CountedRadius(8.0f) == 6.5f);
    REQUIRE(row.CountedRadius(1.0f) == 0.0f);
}

TEST_CASE("Escape: a walk is out of a cast's area when the cast ends", "[bothazard]")
{
    BotHazard::EscapeShape area{ 0.0f, 0.0f, 12.0f };
    // An area without an end time never refuses a walk.
    CHECK(BotHazard::OutWhenItLands(area, 6.0f, 0.0f, -20.0f, 0.0f, 7.0f));
    area.StrikesInSec = 2.0f;
    // 14 yd in the time left: the near side is reached, the far side is not, though both goals lie outside.
    CHECK(BotHazard::OutWhenItLands(area, 6.0f, 0.0f, 20.0f, 0.0f, 7.0f));
    CHECK_FALSE(BotHazard::OutWhenItLands(area, 6.0f, 0.0f, -20.0f, 0.0f, 7.0f));
    // A bot that stands on a goal inside the area is not out of it.
    CHECK_FALSE(BotHazard::OutWhenItLands(area, 6.0f, 0.0f, 6.0f, 0.0f, 7.0f));
    area.StrikesInSec = 4.5f;
    CHECK(BotHazard::OutWhenItLands(area, 6.0f, 0.0f, -20.0f, 0.0f, 7.0f));
}

TEST_CASE("Escape: a walk through the area of a cast about to end comes after every other", "[bothazard]")
{
    // A melee dealer in a small reach at the origin; its boss stands 14 yd east, a creature between them ends its cast in a moment.
    BotHazard::EscapeQuery query;
    query.HasVictim = true;
    query.VictimX = 14.0f;
    query.HoldLimit = 40.0f;
    query.PreferMin = 0.0f;
    query.HasPreferDisk = true;
    query.PreferDiskX = 14.0f;
    query.PreferDiskRadius = 5.0f;
    query.Shapes.push_back({ 0.0f, 0.0f, 3.0f });
    BotHazard::EscapeShape area{ 9.0f, 0.0f, 8.0f };
    area.StrikesInSec = 0.35f;
    query.Shapes.push_back(area);
    BotHazard::EscapeChoice const waits = BotHazard::ChooseEscapeSpot(query);
    REQUIRE_FALSE(waits.Safe.empty());
    float const yd = std::hypot(waits.Safe.front().X, waits.Safe.front().Y);
    float const share = std::min(1.0f, 7.0f * 0.35f / yd);
    CHECK(std::hypot(waits.Safe.front().X * share - 9.0f, waits.Safe.front().Y * share) >= 8.0f);
}

TEST_CASE("Hazards: a charge lands in a strike when the bot walks out beside its victim in time", "[bothazard]")
{
    // Nalorakk throws the party back as Forceful Slam (6 yd) begins on the spot it stood on: where he and the slam are in
    // recorded pulls, and where each throw ends. The charge lands at his edge, inside the slam.
    struct Throw { float BossX, BossY, SlamX, SlamY, FromX, FromY; };
    Throw const recorded[] = {
        { 5009.0f, -4846.6f, 5000.2f, -4841.4f, 4992.5f, -4837.6f },
        { 5002.9f, -4843.0f, 4993.5f, -4837.4f, 4986.2f, -4833.1f },
        { 5002.9f, -4843.0f, 4993.5f, -4837.4f, 4985.5f, -4832.8f },
        { 4996.0f, -4840.4f, 4985.8f, -4836.5f, 4977.9f, -4833.1f },
        { 4989.2f, -4837.8f, 4978.6f, -4833.8f, 4969.9f, -4830.5f },
        { 5006.0f, -4845.7f, 4995.8f, -4841.6f, 4987.2f, -4838.1f },
        { 5006.0f, -4845.7f, 4995.5f, -4845.8f, 4986.9f, -4846.5f },
        { 4998.6f, -4846.5f, 4987.8f, -4847.6f, 4978.5f, -4848.5f },
        { 4991.6f, -4848.4f, 4981.1f, -4851.4f, 4972.9f, -4853.7f },
        { 4989.5f, -4846.2f, 4983.0f, -4837.5f, 4977.5f, -4830.0f },
        { 4989.5f, -4846.2f, 4983.1f, -4837.5f, 4978.4f, -4830.2f },
        { 5009.6f, -4846.9f, 4999.7f, -4844.4f, 4991.5f, -4842.1f },
        { 5009.6f, -4846.9f, 4999.1f, -4843.0f, 4991.2f, -4839.8f },
        { 5009.6f, -4846.9f, 4999.6f, -4842.8f, 4991.0f, -4839.2f },
        { 4995.6f, -4843.8f, 4984.7f, -4843.4f, 4976.1f, -4842.8f } };
    constexpr float BodyYd = 8.07f, OwnYd = 1.5f, ReachYd = 10.4f;
    for (Throw const& at : recorded)
    {
        float const away = std::hypot(at.FromX - at.BossX, at.FromY - at.BossY);
        BotHazard::ChargeWay way{ .FromX = at.FromX, .FromY = at.FromY };
        way.LandX = at.BossX + (at.FromX - at.BossX) * BodyYd / away;
        way.LandY = at.BossY + (at.FromY - at.BossY) * BodyYd / away;
        way.VictimX = at.BossX;
        way.VictimY = at.BossY;
        way.VictimReachYd = ReachYd;
        way.ExtraWalkYd = OwnYd;
        auto const leaves = [&](float strikesInSec, std::vector<BotHazard::EscapeShape> others = {})
        {
            others.push_back({ .X = at.SlamX, .Y = at.SlamY, .Radius = 6.0f + OwnYd, .StrikesInSec = strikesInSec });
            return BotHazard::ChargeLeavesInTime(others, way);
        };
        // The member is on the ground 3.9 s before the slam. With little time left it waits.
        CHECK(leaves(3.9f));
        CHECK_FALSE(leaves(1.5f));
        // An area that covers all of the victim's reach leaves no way out, whether it lasts or strikes.
        CHECK_FALSE(leaves(3.9f, { { .X = at.BossX, .Y = at.BossY, .Radius = 20.0f } }));
        CHECK_FALSE(leaves(3.9f, { { .X = at.BossX, .Y = at.BossY, .Radius = 20.0f, .StrikesInSec = 3.9f } }));
    }
}

TEST_CASE("Hazards: a charge at a target leaves the strikes still to come to their own rule, a wandering creature stays", "[bothazard]")
{
    BotHazard::Hazard slam;
    slam.HasPoint = true;
    slam.StrikesAtMs = 5000;
    BotHazard::Hazard wanderer;
    wanderer.Wanders = true;
    BotHazard::Hazard pool;
    std::vector<BotHazard::Hazard> const left = BotHazard::WithoutStrikes({ slam, wanderer, pool });
    REQUIRE(left.size() == 2);
    CHECK(left[0].Wanders);
    CHECK_FALSE(left[1].Wanders);
    CHECK(left[1].StrikesAtMs == 0);
}

TEST_CASE("Hazards: a charge's way out does not pass through the next strike", "[bothazard]")
{
    BotHazard::ChargeWay way{ .FromX = -20.0f, .LandX = -2.0f, .VictimReachYd = 4.0f };
    // A strike on the near side of a small victim: out on its far side.
    std::vector<BotHazard::EscapeShape> shapes = { { .X = -5.0f, .Y = 0.0f, .Radius = 5.0f, .StrikesInSec = 4.0f } };
    CHECK(BotHazard::ChargeLeavesInTime(shapes, way));
    // Another one covers the way there and strikes before the bot is through.
    shapes.push_back({ .X = 0.0f, .Y = 0.0f, .Radius = 1.0f, .StrikesInSec = 0.5f });
    CHECK_FALSE(BotHazard::ChargeLeavesInTime(shapes, way));
}

TEST_CASE("Escape chooser: the spots with a clear way come first, each part in its order", "[bothazard]")
{
    std::vector<BotHazard::EscapeSpot> spots(4);
    for (std::size_t i = 0; i < spots.size(); ++i)
        spots[i].X = float(i);
    std::vector<float> scores{ 0.0f, 1.0f, 2.0f, 3.0f };
    BotHazard::PreferClearWays(spots, scores, [](BotHazard::EscapeSpot const& spot) { return spot.X == 1.0f || spot.X == 3.0f; });
    REQUIRE(spots.size() == 4);
    REQUIRE((spots[0].X == 1.0f && spots[1].X == 3.0f && spots[2].X == 0.0f && spots[3].X == 2.0f));
    REQUIRE((scores == std::vector<float>{ 1.0f, 3.0f, 0.0f, 2.0f }));
}

TEST_CASE("Escape: a bot that stands on its spot beside a pool has left it, short of the spot as well", "[bothazard]")
{
    using BotHazard::SpotStand;
    using BotHazard::StandAtSpot;
    // The walk ended 0.6 yd short of a spot 2 yd clear of the pool: past the trigger, inside the release margin.
    CHECK(StandAtSpot(true, false, 1.4f) == SpotStand::Ends);
    // On the way, or still moving, the release margin decides.
    CHECK(StandAtSpot(false, false, 1.4f) == SpotStand::Walks);
    CHECK(StandAtSpot(true, true, 1.4f) == SpotStand::Walks);
    // Where the walk ends inside the trigger the escape would begin again at once: another spot.
    CHECK(StandAtSpot(true, false, BotHazard::COMBAT_TRIGGER_MARGIN) == SpotStand::Short);
    CHECK(StandAtSpot(true, false, 0.4f) == SpotStand::Short);
    // An escape starts at the trigger and nearer: where one ends none starts.
    for (float clearYd = 0.0f; clearYd <= 2.0f; clearYd += 0.05f)
        CHECK((StandAtSpot(true, false, clearYd) == SpotStand::Ends) == (clearYd > BotHazard::COMBAT_TRIGGER_MARGIN));
}

TEST_CASE("Hazards: only a pool that lies still ends its escape at the spot", "[bothazard]")
{
    // Without a source no hazard is ground; each of these keeps its own end.
    BotHazard::Hazard hazard;
    CHECK_FALSE(BotHazard::IsStandingPool(hazard));
    hazard.HasPoint = true;
    hazard.LandsAtMs = 5000;
    CHECK_FALSE(BotHazard::IsStandingPool(hazard));
}

TEST_CASE("Hazard escape: a walk that ends a little short of its spot, out of the area, has arrived", "[botescape]")
{
    CHECK(BotHazard::ArrivedAtSpot(1.4f, true, false));
    CHECK(BotHazard::ArrivedAtSpot(1.55f, false, true));
    // Still on its way, still inside, or stopped by something far from it: the walk is ordered again.
    CHECK_FALSE(BotHazard::ArrivedAtSpot(1.55f, true, true));
    CHECK_FALSE(BotHazard::ArrivedAtSpot(1.55f, false, false));
    CHECK_FALSE(BotHazard::ArrivedAtSpot(4.0f, false, true));
}

TEST_CASE("Of two bearers one keeps its drop, and a drop in the other's circle is the worst place among members", "[BotHazardEscape]")
{
    CHECK(BotHazard::KeepsDrop(true, true, true));
    CHECK(!BotHazard::KeepsDrop(true, true, false));
    CHECK(!BotHazard::KeepsDrop(false, true, true));
    CHECK(!BotHazard::KeepsDrop(true, false, true));
    float const member = BotHazard::LeastBadShapeCost(true, true, 5.0f, 10.0f, 3.0f);
    CHECK(member * BotHazard::LEAST_BAD_BEARER > BotHazard::LeastBadShapeCost(false, true, 5.0f, 10.0f, 3.0f));
    CHECK(member * BotHazard::LEAST_BAD_BEARER > 2.0f * member);
}

TEST_CASE("A jump lands in a creature's reach when the bodies overlap it", "[BotHazardEscape]")
{
    CHECK(BotHazard::InReachOf(0.3f, 5.0f, 2.0f));
    CHECK(BotHazard::InReachOf(6.9f, 5.0f, 2.0f));
    CHECK(!BotHazard::InReachOf(7.0f, 5.0f, 2.0f));
}

TEST_CASE("Hazard: the members leave the circle of a bearer that keeps its place", "[bothazard]")
{
    CHECK(LeavesCircle(true, 8000, 0));
    CHECK(LeavesCircle(true, -1, 0));
    CHECK(LeavesCircle(true, 8000, 4000));
    // A bearer that walks takes it away itself; one about to end or to be dispelled costs no step.
    CHECK_FALSE(LeavesCircle(false, 8000, 0));
    CHECK_FALSE(LeavesCircle(true, 1200, 0));
    CHECK_FALSE(LeavesCircle(true, 8000, 600));
}

TEST_CASE("Hazard: a cast is finished only when the bot is out before the strike or outlives it", "[bothazard]")
{
    // A caster at the centre of a circle that reaches 7.5 yd at it, half a second of its cast left.
    int32 const outMs = int32(BotHazard::YardsOut(0.0f, 0.0f, 1.0f, 0.0f, 7.5f) / 7.0f * 1000.0f);
    REQUIRE(outMs == 1071);
    CHECK_FALSE(FinishesCast(494, outMs, 1500, 64.0f, 0.0f, 64.5f));
    CHECK(FinishesCast(494, outMs, 2500, 64.0f, 0.0f, 64.5f));
    CHECK(FinishesCast(100, outMs, 1500, 64.0f, 0.0f, 64.5f));
    // It outlives the strike, but not with what else is on its way.
    CHECK(FinishesCast(494, outMs, 1000, 100.0f, 10.0f, 64.5f));
    CHECK_FALSE(FinishesCast(494, outMs, 1000, 100.0f, 35.0f, 64.5f));
    // Of a ground that has said nothing the bot keeps clear below half its health.
    CHECK(FinishesCast(494, outMs, -1, 60.0f, 0.0f, -1.0f));
    CHECK_FALSE(FinishesCast(494, outMs, -1, 45.0f, 0.0f, -1.0f));
    // A longer cast is broken off whatever the time.
    CHECK_FALSE(FinishesCast(501, 0, 5000, 100.0f, 0.0f, 0.0f));
}

TEST_CASE("Hazard: a cast is not finished under any area the bot would not be out of in time", "[bothazard]")
{
    using BotHazard::OutOfStrikesAfterCast;
    CHECK(OutOfStrikesAfterCast(471, {}));
    // A heal with 471 ms left, 800 ms to walk out: a strike in 1290 ms comes first, one in 1600 ms does not.
    CHECK_FALSE(OutOfStrikesAfterCast(471, { { 1290, 800 } }));
    CHECK(OutOfStrikesAfterCast(471, { { 1600, 800 } }));
    // One area among several decides.
    CHECK_FALSE(OutOfStrikesAfterCast(471, { { 1600, 800 }, { 1290, 800 } }));
    // A cast that ends this moment leaves the walk and the lag.
    CHECK(OutOfStrikesAfterCast(-20, { { 1050, 800 } }));
    CHECK_FALSE(OutOfStrikesAfterCast(0, { { 1049, 800 } }));
}

TEST_CASE("Hazard: the way out of a circle along the walk", "[bothazard]")
{
    CHECK(BotHazard::YardsOut(5.0f, 0.0f, 1.0f, 0.0f, 7.5f) == Catch::Approx(2.5f));
    CHECK(BotHazard::YardsOut(5.0f, 0.0f, -1.0f, 0.0f, 7.5f) == Catch::Approx(12.5f));
    CHECK(BotHazard::YardsOut(0.0f, 4.5f, 1.0f, 0.0f, 7.5f) == Catch::Approx(6.0f));
    CHECK(BotHazard::YardsOut(8.0f, 0.0f, -1.0f, 0.0f, 7.5f) == 0.0f);
}

TEST_CASE("Escape: a walk goes on through an area about to strike only when it ends outside in time", "[bothazard]")
{
    BotHazard::EscapeShape area{ 0.0f, 0.0f, 5.5f };
    area.StrikesInSec = 2.0f;
    CHECK(BotHazard::WalksOutOfStrike(area, 5.0f, 0.0f, -8.0f, 0.0f, 8.0f));
    CHECK_FALSE(BotHazard::WalksOutOfStrike(area, 5.0f, 0.0f, -4.0f, 0.0f, 8.0f));      // it ends inside
    area.StrikesInSec = 1.4f;
    CHECK(BotHazard::OutWhenItLands(area, 5.0f, 0.0f, -8.0f, 0.0f, 8.0f));
    CHECK_FALSE(BotHazard::WalksOutOfStrike(area, 5.0f, 0.0f, -8.0f, 0.0f, 8.0f));      // out with no time to spare
}

TEST_CASE("A charge does not lead through a creature that strikes at a touch", "[bothazard]")
{
    BotHazard::EscapeShape touch;
    touch.X = 4976.3f;
    touch.Y = -4832.3f;
    touch.Radius = 3.0f;
    touch.Touch = true;
    BotHazard::EscapeShape own = touch;
    own.X = 4968.3f;
    own.Y = -4824.1f;
    std::vector<BotHazard::EscapeShape> const shapes{ touch, own };
    CHECK(BotHazard::WayMeetsTouch(shapes, 4968.3f, -4824.1f, 4984.5f, -4841.0f));
    // Out of the one it stands on, past the other.
    CHECK_FALSE(BotHazard::WayMeetsTouch(shapes, 4968.3f, -4824.1f, 4986.0f, -4824.0f));
    // On into the reach it begins in.
    CHECK(BotHazard::WayMeetsTouch(shapes, 4974.0f, -4832.3f, 4984.0f, -4832.3f));
    // An area that is no touch is another rule's.
    std::vector<BotHazard::EscapeShape> area{ touch };
    area.front().Touch = false;
    CHECK_FALSE(BotHazard::WayMeetsTouch(area, 4968.3f, -4832.3f, 4984.5f, -4832.3f));
}

TEST_CASE("Hazard: an escape does not end up in another announced strike on its way", "[bothazard]")
{
    // Out of one circle past the centre of the next, which lands while the bot is in it.
    std::vector<std::pair<float, float>> const through = { { 0.0f, 0.0f }, { 16.0f, 0.0f } };
    REQUIRE(BotHazard::PathMeetsImpact(9.0f, 0.0f, 5.5f, 1.2f, through, 7.0f));
    // It is past the circle, or not yet at it, when it lands.
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(9.0f, 0.0f, 5.5f, 2.2f, through, 7.0f));
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(9.0f, 0.0f, 5.5f, 0.3f, through, 7.0f));
    // The way out of the circle the bot stands in is none that leads into it.
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(0.0f, 0.0f, 5.5f, 0.4f, through, 7.0f));
}

TEST_CASE("Hazard: an escape is through the next strike well before it lands", "[bothazard]")
{
    // A walk of 13.4 yd between two points of a volley that lands in 2.1 s: through them as it lands, in one of them 0.7 s before.
    std::vector<std::pair<float, float>> const between = { { 46.4f, -72.6f }, { 34.9f, -79.5f } };
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(42.8f, -79.3f, 6.5f, 2.1f, between, 7.0f));
    REQUIRE(BotHazard::PathMeetsImpact(38.9f, -73.0f, 6.5f, 2.1f - BotHazard::ESCAPE_LEAD_SEC, between, 7.0f));
    // The same way 3 s before the volley, and a walk away from it, are clear of it in time.
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(38.9f, -73.0f, 6.5f, 3.0f - BotHazard::ESCAPE_LEAD_SEC, between, 7.0f));
    REQUIRE_FALSE(BotHazard::PathMeetsImpact(38.9f, -73.0f, 6.5f, 2.1f - BotHazard::ESCAPE_LEAD_SEC, { { 46.4f, -72.6f }, { 56.0f, -72.0f } }, 7.0f));
}

TEST_CASE("Hazard: the bearer of a carried area leaves its place for an announced strike", "[bothazard]")
{
    // It stands in the strike, at its place.
    REQUIRE(BotHazard::StrikeMovesBearer(0.0f, 0.0f, 6.0f));
    // It is out of it, and its place is not: it does not walk back before the strike.
    REQUIRE(BotHazard::StrikeMovesBearer(9.0f, 0.0f, 6.0f));
    // On its way from a struck point to a place that is clear.
    REQUIRE(BotHazard::StrikeMovesBearer(2.0f, 12.0f, 6.0f));
    REQUIRE_FALSE(BotHazard::StrikeMovesBearer(9.0f, 12.0f, 6.0f));
}

