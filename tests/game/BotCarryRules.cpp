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
#include "BotCarryRules.h"
#include "BotPullApproach.h"

TEST_CASE("Carry rules: a boss its script makes attackable soon has its pack fetched", "[botcarry]")
{
    using namespace BotCarryRules;
    CHECK(ComesSoon(22000));
    CHECK(ComesSoon(SOON_MS));
    // An intro without a known end, and a boss no script holds.
    CHECK_FALSE(ComesSoon(60000));
    CHECK_FALSE(ComesSoon(0));
}

TEST_CASE("Carry rules: a door the boss shuts parts who stands before it", "[botcarry]")
{
    using namespace BotCarryRules;
    // An arena's entrance, 61 yd before its boss.
    constexpr Point Boss{ 5015.96f, -4846.0f, -23.4f }, Door{ 4954.7f, -4853.3f, -23.0f };
    CHECK(DoorShutsBetween({ 4940.0f, -4855.0f, -25.0f }, Boss, Door));
    CHECK(DoorShutsBetween({ 4880.0f, -4860.0f, -40.0f }, Boss, Door));
    // On the sill, on either side.
    CHECK(DoorShutsBetween({ 4954.0f, -4853.0f, -23.0f }, Boss, Door));
    CHECK(DoorShutsBetween({ 4957.0f, -4853.0f, -23.0f }, Boss, Door));
    // The pack's stand, inside.
    CHECK_FALSE(DoorShutsBetween({ 4971.0f, -4851.0f, -23.0f }, Boss, Door));
    // A door off the way, and one behind the boss.
    CHECK_FALSE(DoorShutsBetween({ 4990.0f, -4900.0f, -23.0f }, Boss, Door));
    CHECK_FALSE(DoorShutsBetween({ 5000.0f, -4850.0f, -23.0f }, Boss, { 5060.0f, -4846.0f, -23.0f }));
    CHECK_FALSE(DoorShutsBetween(Boss, Boss, Door));
}

TEST_CASE("Carry rules: a pack that stands with its puller in the boss's door comes in with it", "[botcarry]")
{
    using namespace BotCarryRules;
    // The puller stands on the sill, 58 yd from the boss, his door 61 yd from him.
    CHECK(InsideByPull(58.0f, 58.0f, 61.7f));
    CHECK(InsideByPull(63.0f, 58.0f, 61.7f));
    // A creature that lags outside is waited for.
    CHECK_FALSE(InsideByPull(80.0f, 58.0f, 61.7f));
    // A puller within reach of the boss walks no further, so nothing comes in with it.
    CHECK_FALSE(InsideByPull(58.0f, 28.0f, 61.7f));
    // A door closer to the boss than the pull is struck from outside.
    CHECK_FALSE(InsideByPull(40.0f, 40.0f, 32.0f));
}

TEST_CASE("Carry rules: the puller strikes the pack it drew before it leaves it", "[botcarry]")
{
    using namespace BotCarryRules;
    // Three creatures woken by one taunt: two have no damage from the puller yet.
    CHECK(StrikesOn(2, 0));
    CHECK(StrikesOn(1, 3999));
    CHECK_FALSE(StrikesOn(0, 0));
    // A creature that cannot be struck does not hold the walk.
    CHECK_FALSE(StrikesOn(1, 4000));
    // A gather drawn to its stand waits less, and not at a health that stops the drawing.
    CHECK(GatherStrikesOn(1, 0, 2499, true));
    CHECK_FALSE(GatherStrikesOn(1, 0, 2500, true));
    CHECK_FALSE(GatherStrikesOn(0, 0, 0, true));
    CHECK_FALSE(GatherStrikesOn(1, 0, 0, false));
    // A creature of it on a member behind the puller keeps it longer, whatever its health.
    CHECK(GatherStrikesOn(0, 1, 4999, false));
    CHECK_FALSE(GatherStrikesOn(0, 1, 5000, true));
    // the stand is next: what it drew comes along
    CHECK(GatherStrikesOn(1, 0, 999, true, true));
    CHECK_FALSE(GatherStrikesOn(1, 0, 1000, true, true));
    CHECK_FALSE(GatherStrikesOn(0, 1, 0, true, true));
}

TEST_CASE("Carry rules: the stand lies on the way, short of the boss", "[botcarry]")
{
    using namespace BotCarryRules;
    // A way with a corner: 60 yd east, then 30 yd north to the boss.
    std::vector<Point> const way{ { 0.0f, 0.0f, 10.0f }, { 60.0f, 0.0f, 10.0f }, { 60.0f, 30.0f, 4.0f } };
    Point const past = PointBefore(way, 45.0f);
    CHECK(past.X == Catch::Approx(45.0f));
    CHECK(past.Y == Catch::Approx(0.0f));
    CHECK(past.Z == Catch::Approx(10.0f));
    Point const last = PointBefore(way, 10.0f);
    CHECK(last.X == Catch::Approx(60.0f));
    CHECK(last.Y == Catch::Approx(20.0f));
    CHECK(last.Z == Catch::Approx(6.0f));
    // The puller is nearer than that: it stands where it is. No way: no point to fall over.
    CHECK(PointBefore(way, 200.0f).X == Catch::Approx(0.0f));
    CHECK(PointBefore({}, 45.0f).X == Catch::Approx(0.0f));
    // Two equal points in a row are no division by zero.
    CHECK(PointBefore({ { 1.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } }, 0.0f).X == Catch::Approx(1.0f));
}

TEST_CASE("Carry rules: the puller's walk that stays shut ends the wait, one shut answer does not", "[botcarry]")
{
    BotCarryRules::Shut shut;
    CHECK_FALSE(shut.Ends(10000));
    // A walk asks about once a second.
    shut.Note(10000);
    shut.Note(11100);
    CHECK_FALSE(shut.Ends(11200));
    shut.Note(12200);
    shut.Note(13300);
    CHECK(shut.Ends(13400));
    // The walk ended: its answers count no more, and the next walk starts anew.
    CHECK_FALSE(shut.Ends(17000));
    shut.Note(20000);
    CHECK_FALSE(shut.Ends(20100));
}

TEST_CASE("BotCarryRules: a run back goes round the packs the route left alive", "[BotCarryRules]")
{
    // Beside the tank a member follows it; apart from it, and after a wipe (the tank too), it looks out for itself.
    CHECK_FALSE(BotCarryRules::GoesRoundAll(false, 12.0f, 30.0f));
    CHECK_FALSE(BotCarryRules::GoesRoundAll(false, -1.0f, 30.0f));
    CHECK(BotCarryRules::GoesRoundAll(false, 45.0f, 30.0f));
    CHECK(BotCarryRules::GoesRoundAll(true, 12.0f, 30.0f));
    CHECK(BotCarryRules::GoesRoundAll(true, -1.0f, 30.0f));
    // The run back from Den of Nalorakk's entrance: the tank's way passes the Matriarchs' pack outside their reach, the walk to a point
    // farther along it does not.
    std::vector<BotPullApproach::Threat> const pack = { { 4221.7f, -5487.2f, 16.5f, 1 } };
    CHECK(BotPullApproach::FirstOnWalk({ 4234.0f, -5461.0f }, { { 4239.0f, -5485.0f }, { 4242.0f, -5497.0f } }, pack) == -1);
    CHECK(BotPullApproach::FirstOnWalk({ 4221.0f, -5463.0f }, { { 4242.0f, -5497.0f } }, pack) == 0);
}

TEST_CASE("BotCarryRules: a carry gather goes on to a boss that can be pulled without waiting for its pack", "[Bots]")
{
    using BotCarryRules::GoesOnToBoss;
    REQUIRE(GoesOnToBoss(true, 0, true, true));
    REQUIRE_FALSE(GoesOnToBoss(false, 0, true, true));   // its gate is short: the pack is fought at the stand
    REQUIRE_FALSE(GoesOnToBoss(true, 1, true, true));    // a creature on a member would stay with it
    REQUIRE_FALSE(GoesOnToBoss(true, 0, false, true));
    REQUIRE_FALSE(GoesOnToBoss(true, 0, true, false));
}

TEST_CASE("BotCarryRules: the puller sets out for its boss with the pack close enough to be there with it", "[Bots]")
{
    using BotCarryRules::PackFollows;
    constexpr float SHARE = 0.8f;
    // The boss is 40 yd away, five seconds of the puller: a creature as fast as it follows from 24 yd at most.
    REQUIRE(PackFollows({ { 5.0f, 8.0f }, { 20.0f, 8.0f }, { 24.0f, 8.0f } }, 40.0f, 8.0f, SHARE));
    REQUIRE_FALSE(PackFollows({ { 5.0f, 8.0f }, { 20.0f, 8.0f }, { 60.0f, 8.0f } }, 40.0f, 8.0f, SHARE));
    // One of five that lags holds nobody up, and a slowed one lags.
    REQUIRE(PackFollows({ { 5.0f, 8.0f }, { 5.0f, 8.0f }, { 5.0f, 8.0f }, { 5.0f, 8.0f }, { 90.0f, 8.0f } }, 40.0f, 8.0f, SHARE));
    REQUIRE_FALSE(PackFollows({ { 5.0f, 8.0f }, { 5.0f, 4.0f } }, 40.0f, 8.0f, SHARE));
    REQUIRE(PackFollows({}, 40.0f, 8.0f, SHARE));
}

TEST_CASE("BotCarryRules: the puller sets out for a boss that wakes at a known moment in time to be there", "[Bots]")
{
    using BotCarryRules::LeavesForBoss;
    REQUIRE_FALSE(LeavesForBoss(0, 50.0f, 7.0f));       // no moment is known
    REQUIRE_FALSE(LeavesForBoss(14700, 56.0f, 7.0f));   // the walk is over long before
    REQUIRE_FALSE(LeavesForBoss(9100, 56.0f, 7.0f));
    REQUIRE(LeavesForBoss(9000, 56.0f, 7.0f));          // there a second before he can be struck
    REQUIRE(LeavesForBoss(3000, 56.0f, 7.0f));
    REQUIRE(LeavesForBoss(900, 0.0f, 7.0f));
    REQUIRE_FALSE(LeavesForBoss(900, 50.0f, 0.0f));
}

TEST_CASE("Carry rules: the puller pulls a carried caster that stands off to the boss, between his casts", "[botcarry]")
{
    using BotCarryRules::PullsBeside;
    CHECK(PullsBeside(true, false, 21.0f, 1000));       // a Bonded Beasttamer 21 yd from Nalorakk shoots on out of the cleave
    CHECK_FALSE(PullsBeside(true, false, 10.0f, 5000)); // the cleave reaches it
    CHECK_FALSE(PullsBeside(true, false, 21.0f, 500));  // it still comes in
    CHECK_FALSE(PullsBeside(false, false, 21.0f, 5000)); // the boss is led to where he is fought
    CHECK_FALSE(PullsBeside(true, true, 21.0f, 5000));  // the puller faces his cast
}

TEST_CASE("Carry rules: the pull is kept for the boss that is pulled next", "[botcarry]")
{
    using BotCarryRules::KeepsPull;
    CHECK(KeepsPull(true, true, 0));
    CHECK(KeepsPull(true, false, 5000));
    CHECK_FALSE(KeepsPull(true, false, 30000));     // the pull is ready again by then
    CHECK_FALSE(KeepsPull(true, false, 0));         // his gate is short: the pack is fought at the stand
    CHECK_FALSE(KeepsPull(false, true, 5000));      // a gather with no boss, or he fights already
}

TEST_CASE("Carry rules: no boss is begun beside a summoner or a pack the party is projected to die to", "[botcarry]")
{
    using BotCarryRules::BeginsBeside;
    CHECK(BeginsBeside(true, false, 0.20));
    CHECK_FALSE(BeginsBeside(true, true, 0.20));
    CHECK_FALSE(BeginsBeside(true, false, 0.56));   // the pack adds little, the boss is most of it
    CHECK_FALSE(BeginsBeside(false, false, 0.10));
    // The pack the guide brings to the boss has a bound of its own; what summons beside it has not.
    CHECK_FALSE(BeginsBeside(true, false, 0.39));
    CHECK(BeginsBeside(true, false, 0.39, false, 0.45));
    CHECK_FALSE(BeginsBeside(true, false, 0.46, false, 0.45));
    CHECK_FALSE(BeginsBeside(true, true, 0.20, false, 0.45));
}

TEST_CASE("Carry rules: a gather that drew nothing is walked once more", "[botcarry]")
{
    CHECK(BotCarryRules::GathersAgain(1));
    CHECK_FALSE(BotCarryRules::GathersAgain(2));
}

TEST_CASE("Carry rules: a boss is begun beside a summoner that dies before it summons again", "[botcarry]")
{
    using namespace BotCarryRules;
    CHECK(SummonsNoMore(false, 17000, 10.0));
    CHECK_FALSE(SummonsNoMore(false, 4500, 13.5));   // the next one comes while it lives
    CHECK_FALSE(SummonsNoMore(true, 17000, 10.0));   // one it summoned is killed first
    CHECK_FALSE(SummonsNoMore(false, -1, 10.0));     // no timer tells when
    CHECK_FALSE(SummonsNoMore(false, 17000, -1.0));  // no projected end
    CHECK(LeavesSummoner(false, false, -1, -1.0, -1.0));       // nobody summons
    CHECK(LeavesSummoner(true, false, 17000, 60.0, 10.0));     // back before the next summon
    CHECK_FALSE(LeavesSummoner(true, false, 17000, 60.0, 27.0));
    CHECK_FALSE(LeavesSummoner(true, true, 24000, 60.0, 10.0)); // what it summoned lives
    CHECK_FALSE(LeavesSummoner(false, true, -1, 5.0, 10.0));
    CHECK(BeginsBeside(true, true, 0.03, true));
    CHECK_FALSE(BeginsBeside(true, true, 0.03, false));
    CHECK_FALSE(BeginsBeside(true, true, 0.09, true));
    CHECK_FALSE(BeginsBeside(false, true, 0.03, true));
}

TEST_CASE("Carry rules: a path that is cut short does not end at the boss", "[botcarry]")
{
    using namespace BotCarryRules;
    Point const boss{ 4255.0f, -5250.0f, 109.0f };
    CHECK(EndsAt({ { 4166.0f, -4972.0f, 87.0f }, { 4255.0f, -5245.0f, 109.0f } }, boss));
    CHECK_FALSE(EndsAt({ { 4166.0f, -4972.0f, 87.0f }, { 4283.0f, -5110.0f, 98.0f } }, boss));
    CHECK_FALSE(EndsAt({}, boss));
}

TEST_CASE("BotCarryRules: the members are asked to a boss's floor before the puller leaves for it", "[bots][carry]")
{
    using namespace BotCarryRules;
    REQUIRE(WithLead(0, MEMBERS_LEAD_MS) == 0);
    REQUIRE(WithLead(9000, MEMBERS_LEAD_MS) == 5000);
    REQUIRE(WithLead(3000, MEMBERS_LEAD_MS) == 1);
    REQUIRE_FALSE(LeavesForBoss(11000, 56.0f, 7.0f));
    REQUIRE(LeavesForBoss(WithLead(11000, MEMBERS_LEAD_MS), 56.0f, 7.0f));
}
