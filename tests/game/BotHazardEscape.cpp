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

TEST_CASE("Least-bad score: a still creature's reach counts less than an area landing on everyone in it", "[bothazard]")
{
    BotHazard::EscapeQuery query;
    query.Clearance = 0.0f;
    BotHazard::EscapeShape impact;
    impact.X = 0.0f;
    impact.Y = 0.0f;
    impact.Radius = 6.0f;
    BotHazard::EscapeShape reach;
    reach.X = 10.0f;
    reach.Y = 0.0f;
    reach.Radius = 6.0f;
    reach.Weight = BotHazard::REACH_SHAPE_WEIGHT;
    query.Shapes = { impact, reach };

    float const inImpact = BotHazard::ScoreSpotDepth(query, -2.0f, 0.0f);
    float const inReach = BotHazard::ScoreSpotDepth(query, 12.0f, 0.0f);
    float const inBoth = BotHazard::ScoreSpotDepth(query, 5.0f, 0.0f);
    float const clear = BotHazard::ScoreSpotDepth(query, 0.0f, 20.0f);
    REQUIRE(clear == 0.0f);
    REQUIRE(inReach < inImpact);
    REQUIRE(inImpact < inBoth);

    // Equal weights keep the shape count first, as before.
    query.Shapes[1].Weight = 1.0f;
    REQUIRE(BotHazard::ScoreSpotDepth(query, 12.0f, 0.0f) >= 1000.0f);
    REQUIRE(BotHazard::ScoreSpotDepth(query, 5.0f, 0.0f) >= 2000.0f);
}
