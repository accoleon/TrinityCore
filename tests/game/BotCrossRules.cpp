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
#include "BotCrossRules.h"

using namespace BotCrossRules;

namespace
{
    Walk NormalTo(Point end) { Walk walk; walk.Built = true; walk.Normal = true; walk.End = end; return walk; }
    Walk ShortOf(Point end) { Walk walk; walk.Built = true; walk.Incomplete = true; walk.End = end; return walk; }
    Walk None() { Walk walk; walk.NoPath = true; return walk; }
}

TEST_CASE("BotCrossRules: the first mouth that holds the bot is taken, of a pool's the nearest", "[bots][cross]")
{
    Mouth mouth;
    mouth.DistSq = 25.0f;
    mouth.Radius = 5.0f;
    REQUIRE(TakesMouth(false, false, 0.0f, mouth));
    // One is chosen: a nearer mouth of another kind does not replace it.
    REQUIRE_FALSE(TakesMouth(true, false, 36.0f, mouth));
    mouth.Cooling = true;
    REQUIRE_FALSE(TakesMouth(false, false, 0.0f, mouth));
    mouth.Cooling = false;
    mouth.DistSq = 25.1f;
    REQUIRE_FALSE(TakesMouth(false, false, 0.0f, mouth));

    Mouth swim;
    swim.DistSq = 100.0f;
    swim.Radius = 30.0f;
    swim.Swim = true;
    // A bot at the surface or on the shore is in no swim mouth.
    REQUIRE_FALSE(TakesMouth(false, false, 0.0f, swim));
    swim.Sunk = true;
    REQUIRE(TakesMouth(false, false, 0.0f, swim));
    REQUIRE(TakesMouth(true, true, 144.0f, swim));
    REQUIRE_FALSE(TakesMouth(true, true, 100.0f, swim));
    REQUIRE_FALSE(TakesMouth(true, false, 144.0f, swim));
    REQUIRE(SunkBelow(463.6f, 468.6f));
    REQUIRE_FALSE(SunkBelow(464.0f, 468.6f));
}

TEST_CASE("BotCrossRules: a use link's mouth is the tank's while it stands there", "[bots][cross]")
{
    REQUIRE(TankHoldsMouth(9.0f, 6.0f));
    REQUIRE_FALSE(TankHoldsMouth(9.1f, 6.0f));
}

TEST_CASE("BotCrossRules: a member does not go over a use link ahead of its tank", "[bots][cross]")
{
    REQUIRE(WaitsForTank(false, false, false, true, false));
    REQUIRE(WaitsForTank(false, false, false, false, true));
    // A member parted from its tank, one beside it on the link, a run back and the tank itself go.
    REQUIRE_FALSE(WaitsForTank(false, false, false, false, false));
    REQUIRE_FALSE(WaitsForTank(false, true, false, true, true));
    REQUIRE_FALSE(WaitsForTank(false, false, true, true, true));
    REQUIRE_FALSE(WaitsForTank(true, false, false, true, true));
}

TEST_CASE("BotCrossRules: the link is taken when the walk does not reach the target", "[bots][cross]")
{
    Walk const reaches = NormalTo({});
    REQUIRE(TakeOf(false, false, false, reaches, false, 50.0f, 0.0f) == Take::No);
    REQUIRE(TakeOf(false, false, false, None(), false, 50.0f, 50.0f) == Take::Yes);
    Walk far = ShortOf({});
    far.FarFromPoly = true;
    REQUIRE(TakeOf(false, false, false, far, false, 50.0f, 10.0f) == Take::Yes);
    // A use link is no free hop: the far mouth has to be nearer.
    REQUIRE(TakeOf(false, false, false, None(), true, 50.0f, 50.0f) == Take::AskFarSide);
    // A walk that stops short: no ground gained takes the link, else the mesh is asked.
    REQUIRE(TakeOf(false, false, false, ShortOf({}), false, 50.0f, 49.0f) == Take::Yes);
    REQUIRE(TakeOf(false, false, false, ShortOf({}), false, 50.0f, 48.9f) == Take::AskMesh);
    // A pool's link is taken whatever the walk says.
    REQUIRE(TakeOf(true, false, false, reaches, false, 50.0f, 0.0f) == Take::Yes);
    // A chain decides alone: the bot in the far mouth of the link it has just crossed does not take it back.
    REQUIRE(TakeOf(false, true, true, ShortOf({}), false, 50.0f, 10.0f) == Take::Yes);
    REQUIRE(TakeOf(false, true, false, None(), false, 50.0f, 50.0f) == Take::No);

    REQUIRE(FarSideTakes(48.9f, 50.0f));
    REQUIRE_FALSE(FarSideTakes(49.0f, 50.0f));
    REQUIRE_FALSE(FarSideTakes(NO_WAY, 50.0f));
    REQUIRE(MeshCrosses(NormalTo({ 0.0f, 3.0f, 4.0f }), {}, 5.0f));
    REQUIRE_FALSE(MeshCrosses(NormalTo({ 0.0f, 3.0f, 4.1f }), {}, 5.0f));
    REQUIRE_FALSE(MeshCrosses(ShortOf({}), {}, 5.0f));
}

TEST_CASE("BotCrossRules: a ramp and a drop start at the near mouth, a swimmer rises", "[bots][cross]")
{
    REQUIRE(ViaMouth(false, true, false, 0.6f));
    REQUIRE_FALSE(ViaMouth(false, true, false, 0.5f));
    REQUIRE_FALSE(ViaMouth(false, false, false, 10.0f));
    REQUIRE(ViaMouth(false, false, true, 0.0f));
    REQUIRE_FALSE(ViaMouth(true, true, true, 10.0f));
}

TEST_CASE("BotCrossRules: what the bot's own walk leaves to the target", "[bots][cross]")
{
    REQUIRE_FALSE(OwnWalkOf(NormalTo({}), 100.0f, 0.0f).NeedsLink);
    OwnWalk const cut = OwnWalkOf(ShortOf({}), 100.0f, 30.0f);
    REQUIRE(cut.NeedsLink);
    REQUIRE_FALSE(cut.Capped);
    REQUIRE(cut.Gap == 30.0f);
    REQUIRE_FALSE(OwnWalkOf(ShortOf({}), 100.0f, 5.0f).NeedsLink);
    // One polygon: the walk goes nowhere although it ends at the target.
    Walk stuck = ShortOf({});
    stuck.OnePolygon = true;
    REQUIRE(OwnWalkOf(stuck, 100.0f, 0.0f).Gap == 100.0f);
    Walk capped = ShortOf({});
    capped.Capped = true;
    REQUIRE(OwnWalkOf(capped, 100.0f, 30.0f).Capped);
    REQUIRE(OwnWalkOf(capped, 100.0f, 30.0f).Gap == 100.0f);
    REQUIRE(OwnWalkOf(None(), 100.0f, 0.0f).Gap == 100.0f);
}

TEST_CASE("BotCrossRules: which near mouth is walked to", "[bots][cross]")
{
    REQUIRE_FALSE(InApproachReach(6.0f, 6.0f, false));
    REQUIRE(InApproachReach(40.0f, 6.0f, false));
    REQUIRE_FALSE(InApproachReach(40.1f, 6.0f, false));
    REQUIRE(InApproachReach(352.0f, 6.0f, true));
    REQUIRE_FALSE(InApproachReach(400.1f, 6.0f, true));
    // Past the polygon cap only a use link whose far mouth is nearer.
    REQUIRE(CappedAllows(false, false, 500.0f, 100.0f));
    REQUIRE_FALSE(CappedAllows(true, false, 10.0f, 100.0f));
    REQUIRE(CappedAllows(true, true, 97.9f, 100.0f));
    REQUIRE_FALSE(CappedAllows(true, true, 98.0f, 100.0f));
    REQUIRE(FarSideWins(97.9f, 100.0f, false, 0.0f));
    REQUIRE_FALSE(FarSideWins(98.0f, 100.0f, false, 0.0f));
    REQUIRE_FALSE(FarSideWins(50.0f, 100.0f, true, 50.0f));
    REQUIRE(FarSideWins(49.0f, 100.0f, true, 50.0f));

    REQUIRE(NearWalkOf(NormalTo({}), 6.0f, 6.0f, false) == NearWalk::Reaches);
    REQUIRE(NearWalkOf(NormalTo({}), 6.1f, 6.0f, true) == NearWalk::None);
    REQUIRE(NearWalkOf(ShortOf({}), 1.0f, 6.0f, false) == NearWalk::None);
    REQUIRE(NearWalkOf(ShortOf({}), 200.0f, 6.0f, true) == NearWalk::AskLong);
    REQUIRE(NearWalkOf(None(), 0.0f, 6.0f, true) == NearWalk::None);

    REQUIRE(ApproachMs(false, false, false) == 20000);
    REQUIRE(ApproachMs(false, true, false) == 120000);
    REQUIRE(ApproachMs(false, false, true) == 120000);
    REQUIRE(ApproachMs(true, true, false) == 300000);
}

TEST_CASE("BotCrossRules: a held approach stays for its target", "[bots][cross]")
{
    // use link, chain, a chase asks, held for a creature, asks for a creature, the same one, moved x and y
    HeldFor held = HeldForOf(false, false, false, false, false, true, 2.0f, -2.0f);
    REQUIRE((held.Same && !held.ChaseChanged));
    held = HeldForOf(false, false, false, false, false, true, 2.1f, 0.0f);
    REQUIRE((!held.Same && !held.ChaseChanged));
    // A use link's and a chain's stay while the target moves; a chase ends the chain's.
    REQUIRE(HeldForOf(true, false, false, false, false, true, 90.0f, 0.0f).Same);
    REQUIRE(HeldForOf(false, true, false, false, false, true, 90.0f, 0.0f).Same);
    REQUIRE(HeldForOf(false, true, true, false, true, false, 0.0f, 0.0f).ChaseChanged);
    // A chase follows its creature; another creature or another caller ends it.
    REQUIRE(HeldForOf(false, false, true, true, true, true, 90.0f, 0.0f).Same);
    REQUIRE(HeldForOf(false, false, true, true, true, false, 0.0f, 0.0f).ChaseChanged);
    REQUIRE(HeldForOf(false, false, false, true, false, false, 0.0f, 0.0f).ChaseChanged);
    REQUIRE_FALSE(HeldForOf(false, false, false, true, false, false, 0.0f, 0.0f).Same);
}

TEST_CASE("BotCrossRules: a held approach is released when the link stopped being the way", "[bots][cross]")
{
    REQUIRE(Fell(true, 100.0f, 89.9f));
    REQUIRE(Fell(true, 100.0f, 110.1f));
    REQUIRE_FALSE(Fell(true, 100.0f, 90.0f));
    REQUIRE_FALSE(Fell(false, 0.0f, 90.0f));

    REQUIRE(ReleaseOf(NormalTo({}), 0.0f, false, 10.0f, 100.0f) == Release::OwnPathNormal);
    REQUIRE(ReleaseOf(ShortOf({}), 5.0f, false, 10.0f, 100.0f) == Release::OwnPathShort);
    REQUIRE(ReleaseOf(ShortOf({}), 5.1f, false, 10.0f, 100.0f) == Release::None);
    REQUIRE(ReleaseOf(None(), 0.0f, false, 100.0f, 100.0f) == Release::FarNoNearer);
    // A chain's first far mouth may lead away from the target.
    REQUIRE(ReleaseOf(None(), 0.0f, true, 150.0f, 100.0f) == Release::None);
    Walk stuck = ShortOf({});
    stuck.OnePolygon = true;
    REQUIRE(ReleaseOf(stuck, 0.0f, false, 10.0f, 100.0f) == Release::None);

    REQUIRE(ProgressOf(false, 30.0f, 0.0f, 0) == Progress::Gained);
    REQUIRE(ProgressOf(true, 28.9f, 30.0f, 9000) == Progress::Gained);
    REQUIRE(ProgressOf(true, 29.0f, 30.0f, 5999) == Progress::Waits);
    REQUIRE(ProgressOf(true, 29.0f, 30.0f, 6000) == Progress::Stuck);

    REQUIRE(AfterOf(true, false, false, false) == After::ProbeNow);
    REQUIRE(AfterOf(false, true, false, false) == After::ProbeNow);
    REQUIRE(AfterOf(false, false, false, false) == After::Cooldown);
    REQUIRE(AfterOf(false, false, true, false) == After::Open);
    REQUIRE(AfterOf(false, false, false, true) == After::Open);
}

TEST_CASE("BotCrossRules: a hop's ends", "[bots][cross]")
{
    REQUIRE(HopYields(true, false, false));
    REQUIRE(HopYields(false, true, false));
    // The member's own recovery order crosses the link in a wipe.
    REQUIRE_FALSE(HopYields(false, true, true));
    REQUIRE(HopYields(true, true, true));
    REQUIRE(HopEndOf(3.0f, true) == HopEnd::Crossed);
    REQUIRE(HopEndOf(3.1f, true) == HopEnd::TimedOut);
    REQUIRE(HopEndOf(3.1f, false) == HopEnd::Open);

    // Teleported 320 yd off while it walked to the object of a link of 162 yd: the hop is over. After the use the script moves it.
    REQUIRE(TakenElsewhere(false, 320.0f, 354.0f, 162.0f));
    REQUIRE_FALSE(TakenElsewhere(true, 320.0f, 354.0f, 162.0f));
    REQUIRE_FALSE(TakenElsewhere(false, 6.0f, 160.0f, 162.0f));
    REQUIRE_FALSE(TakenElsewhere(false, 320.0f, 5.0f, 162.0f));

    REQUIRE(FirstLegDone(false, 9.0f, 0.5f, 20.0f, 10.0f));
    REQUIRE(FirstLegDone(false, 9.0f, 5.0f, 10.0f, 10.0f));
    REQUIRE_FALSE(FirstLegDone(false, 0.5f, 0.6f, 10.1f, 10.0f));
    // A swimmer under the surface point is not there yet.
    REQUIRE_FALSE(FirstLegDone(true, 20.0f, 0.0f, 5.0f, 10.0f));
    REQUIRE(FirstLegDone(true, 1.0f, 0.9f, 20.0f, 10.0f));
}

TEST_CASE("BotCrossRules: a member parted by the tank's use link follows it", "[bots][cross]")
{
    REQUIRE(FollowOf(true, false, 0, 50.0f, 10.0f, 0.0f) == Follow::InMouth);
    REQUIRE(FollowOf(false, true, 119999, 20.0f, 300.0f, 15.1f) == Follow::Crossed);
    REQUIRE(FollowOf(false, true, 120000, 20.0f, 300.0f, 200.0f) == Follow::None);
    REQUIRE(FollowOf(false, false, 0, 20.0f, 300.0f, 200.0f) == Follow::None);
    // On the far side already, or beside the tank.
    REQUIRE(FollowOf(false, true, 0, 300.0f, 20.0f, 200.0f) == Follow::None);
    REQUIRE(FollowOf(false, true, 0, 20.0f, 300.0f, 15.0f) == Follow::None);
}

TEST_CASE("BotCrossRules: a bot that stood four seconds asks", "[bots][cross]")
{
    REQUIRE(StallOf(false, 0.0f, 90000) == Stall::Moved);
    REQUIRE(StallOf(true, 1.1f, 90000) == Stall::Moved);
    REQUIRE(StallOf(true, 1.0f, 3999) == Stall::Waits);
    REQUIRE(StallOf(true, 1.0f, 4000) == Stall::Asks);
}

TEST_CASE("BotCrossRules: the shortest chain of links joins two islands", "[bots][cross]")
{
    // Island 0 -> 1 -> 3 over the west bridge and the causeway, and 0 -> 2 -> 3 a longer way round.
    std::vector<Crossing> links = {
        { { 10.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, 0, 1, false },
        { { 30.0f, 0.0f, 0.0f }, { 40.0f, 0.0f, 0.0f }, 1, 3, false },
        { { 0.0f, 50.0f, 0.0f }, { 0.0f, 60.0f, 0.0f }, 0, 2, false },
        { { 0.0f, 90.0f, 0.0f }, { 40.0f, 90.0f, 0.0f }, 2, 3, false },
        // The west bridge's way back.
        { { 20.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 0.0f }, 1, 0, false },
    };
    Point const from{}, to{ 50.0f, 0.0f, 0.0f };
    float total = 0.0f;
    REQUIRE(ShortestChain(links, 0, 3, from, to, total) == std::vector<std::size_t>{ 0, 1 });
    REQUIRE(total == Catch::Approx(50.0f));
    // The first crossing on the bot's cooldown is no start; a later one's cooldown does not matter.
    links[1].Cooling = true;
    REQUIRE(ShortestChain(links, 0, 3, from, to, total) == std::vector<std::size_t>{ 0, 1 });
    links[0].Cooling = true;
    REQUIRE(ShortestChain(links, 0, 3, from, to, total) == std::vector<std::size_t>{ 2, 3 });
    links[2].Cooling = true;
    REQUIRE(ShortestChain(links, 0, 3, from, to, total).empty());
    REQUIRE(ShortestChain({}, 0, 3, from, to, total).empty());
    REQUIRE(ShortestChain(links, 1, 4, from, to, total).empty());
}
