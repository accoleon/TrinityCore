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
    // At the door's edge, a step off its middle.
    CHECK(DoorShutsBetween({ 4954.7f, -4848.0f, -23.0f }, Boss, Door));
    CHECK(DoorShutsBetween({ 4957.0f, -4847.0f, -23.0f }, Boss, Door));
    // The pack's stand, inside.
    CHECK_FALSE(DoorShutsBetween({ 4971.0f, -4851.0f, -23.0f }, Boss, Door));
    // A door off the way, and one behind the boss.
    CHECK_FALSE(DoorShutsBetween({ 4990.0f, -4900.0f, -23.0f }, Boss, Door));
    CHECK_FALSE(DoorShutsBetween({ 5000.0f, -4850.0f, -23.0f }, Boss, { 5060.0f, -4846.0f, -23.0f }));
    CHECK_FALSE(DoorShutsBetween(Boss, Boss, Door));
}

TEST_CASE("Carry rules: a puller at the sill is past the door by the time it strikes the boss", "[botcarry]")
{
    using namespace BotCarryRules;
    CHECK(InsideByPull(61.0f, 58.6f, 61.7f));
    // Too near the boss already to walk clear of a door beside it.
    CHECK_FALSE(InsideByPull(32.0f, 32.0f, 34.0f));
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

TEST_CASE("Carry rules: the puller pulls a carried caster that stands off to the boss, between his casts", "[botcarry]")
{
    using BotCarryRules::PullsBeside;
    CHECK(PullsBeside(true, false, 21.0f, 1000));       // a Bonded Beasttamer 21 yd from Nalorakk shoots on out of the cleave
    CHECK_FALSE(PullsBeside(true, false, 10.0f, 5000)); // the cleave reaches it
    CHECK_FALSE(PullsBeside(true, false, 21.0f, 500));  // it still comes in
    CHECK_FALSE(PullsBeside(false, false, 21.0f, 5000)); // the boss is led to where he is fought
    CHECK_FALSE(PullsBeside(true, true, 21.0f, 5000));  // the puller faces his cast
}

TEST_CASE("Carry rules: a member waits for a patrol rather than go far round it", "[botcarry]")
{
    using namespace BotCarryRules;
    CHECK(GoesRoundWalk(95.0f, 60.0f));
    CHECK_FALSE(GoesRoundWalk(170.0f, 60.0f));
}

TEST_CASE("Carry rules: a member goes on along the way it found", "[botcarry]")
{
    using namespace BotCarryRules;
    // West of the Strikers beside the lake to its northern Salmon Pool.
    std::vector<Point> const way = { { 4179.0f, -5150.0f, 98.0f }, { 4185.0f, -5132.0f, 98.0f }, { 4198.0f, -5103.0f, 98.0f } };
    CHECK(WayLeft({ 4204.0f, -5174.0f, 98.0f }, way, 3.0f).size() == 3);
    std::vector<Point> const left = WayLeft({ 4184.0f, -5133.0f, 98.0f }, way, 3.0f);
    REQUIRE(left.size() == 1);
    CHECK(left.front().X == 4198.0f);
    CHECK(WayLeft({ 4198.0f, -5102.0f, 98.0f }, way, 3.0f).empty());
}

TEST_CASE("Carry rules: a puller draws a pack beside a summoner from its taunt's reach", "[botcarry]")
{
    using namespace BotCarryRules;
    CHECK(DrawnFromYd(-1.0f, 28.0f) == -1.0f);
    CHECK(DrawnFromYd(20.0f, 28.0f) == 0.0f);
    CHECK(DrawnFromYd(49.0f, 28.0f) == 21.0f);
    // A summon due in 8 s leaves the time for the way to where the taunt reaches, not for the way to the creature.
    CHECK(LeavesSummoner(true, false, 8000, 60.0, 2.0 * DrawnFromYd(49.0f, 28.0f) / 7.0));
    CHECK_FALSE(LeavesSummoner(true, false, 8000, 60.0, 2.0 * 49.0 / 7.0));
    CHECK_FALSE(LeavesSummoner(true, true, 8000, 60.0, 0.0));
}
