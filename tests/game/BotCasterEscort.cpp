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
#include "BotCasterEscort.h"

TEST_CASE("Caster escort: a standing caster away from the tank has escorts until it is in the stack", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(Straggles(false, 20.0f, true));
    // It walks by itself, or stands in the tank's reach.
    CHECK_FALSE(Straggles(false, 20.0f, false));
    CHECK_FALSE(Straggles(false, 11.0f, true));
    // Its escort stays with it while it walks, up to the stack.
    CHECK(Straggles(true, 20.0f, false));
    CHECK(Straggles(true, 8.0f, true));
    CHECK_FALSE(Straggles(true, 5.0f, true));
}

TEST_CASE("Caster escort: a member goes with its interrupt ready and leaves with it spent", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(Escorts(13.0f) == 1);
    CHECK(Escorts(55.0f) == 1);
    CHECK(Escorts(65.0f) == 2);
    CHECK(InterruptServes(false, 0, 0));
    CHECK(InterruptServes(false, 5000, 4000));
    CHECK_FALSE(InterruptServes(false, 7000, 4000));
    CHECK(InterruptServes(true, 3000, 0));
    CHECK_FALSE(InterruptServes(true, 15000, 0));
    // One sent for the interrupt it has on arrival is kept while it walks.
    CHECK(InterruptServes(false, 9900, 8000));
    CHECK(InterruptServes(true, 9900, 8000));
    CHECK(MaxAway(3) == 2);
    CHECK(MaxAway(2) == 1);
    CHECK(MaxAway(1) == 1);
    // While the party strikes a summoner one dealer is away at most.
    CHECK(MaxAway(3, true) == 1);
    CHECK(MaxAway(1, true) == 1);
    // While the tank draws a gather nobody walks out among the creatures it runs from.
    CHECK(MaxWalkYd(false) == MAX_WALK_YD);
    CHECK(MaxWalkYd(true) < 25.0f);
}

TEST_CASE("Caster escort: the way out passes no unpulled creature", "[botescort]")
{
    using namespace BotCasterEscort;
    std::vector<Disk> const disks = { { 20.0f, 5.0f, 10.0f } };
    CHECK_FALSE(WayClear(0.0f, 0.0f, 40.0f, 0.0f, disks));
    CHECK(WayClear(0.0f, 0.0f, 40.0f, -30.0f, disks));
    CHECK_FALSE(WayClear(0.0f, 0.0f, 20.0f, 0.0f, disks));
    // Standing in one already, the way out of it is clear and the way through it is not.
    CHECK(WayClear(20.0f, 0.0f, 20.0f, -40.0f, disks));
    CHECK_FALSE(WayClear(20.0f, 0.0f, 20.0f, 40.0f, disks));
    CHECK(WayClear(0.0f, 0.0f, 0.0f, 0.0f, disks));
}

TEST_CASE("Caster escort: only the ground up to where the interrupt reaches has to be clear", "[botescort]")
{
    using namespace BotCasterEscort;
    // An unpulled creature 20 yd behind the caster.
    std::vector<Disk> const behind = { { 60.0f, 0.0f, 26.0f } };
    CHECK_FALSE(WayClear(0.0f, 0.0f, 40.0f, 0.0f, behind));
    CHECK(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, KickWalkYd(37.0f, 30.0f), behind));
    CHECK_FALSE(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, KickWalkYd(37.0f, 0.0f), behind));
    // One on the way stops both; a member that has not to walk is stopped by none.
    CHECK_FALSE(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, 13.0f, { { 10.0f, 0.0f, 5.0f } }));
    CHECK(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, 0.0f, behind));
    CHECK(KickWayClear(0.0f, 0.0f, 0.0f, 0.0f, 5.0f, behind));
}

TEST_CASE("Caster escort: a caster on its escort is led to the tank between its casts", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(Next(true, false) == Step::Lead);
    CHECK(Next(true, true) == Step::Reach);
    CHECK(Next(false, false) == Step::Reach);
}

TEST_CASE("Caster escort: the walk of an interrupt ends where its range begins", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(KickWalkYd(25.0f, 0.0f) == 25.0f);
    CHECK(KickWalkYd(25.0f, 5.0f) == 25.0f);
    CHECK(KickWalkYd(25.0f, 30.0f) == 0.0f);
    CHECK(KickWalkYd(40.0f, 30.0f) == 13.0f);
    CHECK(KickWalkYd(-2.0f, 0.0f) == 0.0f);
}

TEST_CASE("Caster escort: a ranged member strikes the stack while it is out, a melee one does not", "[botescort]")
{
    using namespace BotCasterEscort;
    REQUIRE(AwaySec(true, 0.0f, 7.0f) == 0.0);
    REQUIRE(AwaySec(true, 14.0f, 7.0f) == 2.0);
    REQUIRE(AwaySec(false, 14.0f, 7.0f) == 4.0 + STRIKE_SEC);
    // Ten creatures: all but the 1.4 a single target is worth is lost; one creature: nothing.
    REQUIRE(Lost(100.0, 6.0, 1.4f, 10) > 515.0);
    REQUIRE(Lost(100.0, 6.0, 1.4f, 10) < 517.0);
    REQUIRE(Lost(100.0, 6.0, 1.4f, 1) == 0.0);

    // It turns to its caster only for an interrupt nobody ordered.
    REQUIRE(StrikesStack(false, false, true, false));
    REQUIRE_FALSE(StrikesStack(false, true, true, false));
    REQUIRE(StrikesStack(false, true, true, true));
    REQUIRE(StrikesStack(false, true, false, false));
    REQUIRE_FALSE(StrikesStack(true, false, true, false));
}

TEST_CASE("Caster escort: a caster is worth the way while the fight at the stack goes on", "[botescort]")
{
    using namespace BotCasterEscort;
    // Nine others with 3000 each left, the party deals 300 a second over ten creatures: 30 on each.
    double const early = Brings(4000.0, 27000.0, 9, 300.0, 6.0);
    REQUIRE(early == 2820.0);
    REQUIRE(Pays(early, 516.0, false));
    // Never more than the caster has, nor less than nothing.
    REQUIRE(Brings(1000.0, 27000.0, 9, 300.0, 6.0) == 1000.0);
    REQUIRE(Brings(4000.0, 900.0, 9, 300.0, 6.0) == 0.0);
    // The others are nearly dead: only one that heals is still worth it, a little later that one neither.
    double const late = Brings(4000.0, 4500.0, 9, 300.0, 6.0);
    REQUIRE_FALSE(Pays(late, 516.0, false));
    REQUIRE(Pays(late, 516.0, true));
    REQUIRE_FALSE(Pays(Brings(4000.0, 2700.0, 9, 300.0, 6.0), 516.0, true));
}

TEST_CASE("Caster escort: on a slope a member stands where its interrupt reaches the caster", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(StandLevelYd(4.0f, 0.0f) == 4.0f);
    // The ramp before Nalorakk's door: 3.5 yd off on the flat and 3.6 yd below the caster is 5.02 yd, past a 5 yd interrupt.
    float const dz = 3.6f;
    CHECK(std::hypot(3.5f, dz) > 5.0f);
    CHECK(std::hypot(StandLevelYd(4.0f, dz), dz) <= 4.01f);
    CHECK(StandLevelYd(4.0f, -dz) == StandLevelYd(4.0f, dz));
    // Far above or below there is no such place: straight under it.
    CHECK(StandLevelYd(4.0f, 20.0f) == 1.0f);
}

TEST_CASE("Caster escort: a tag creature is its tagger's while the gather is drawn", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK_FALSE(GoesToTagged(true, true, true, false));
    CHECK(GoesToTagged(true, true, true, true));
    CHECK(GoesToTagged(true, true, false, false));     // the tagger is dead
    CHECK(GoesToTagged(true, false, true, false));     // a creature the puller drew
    CHECK(GoesToTagged(false, true, true, false));     // the stand began
}

TEST_CASE("Caster escort: a ranged member in reach of a caster that comes after the tank does not fall behind", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(FollowsTank(true, true, false, 40.0f, false));
    CHECK_FALSE(FollowsTank(true, true, false, 20.0f, false));
    CHECK(FollowsTank(true, true, false, 20.0f, true));     // it goes on until it is back with the tank
    CHECK_FALSE(FollowsTank(true, true, false, 12.0f, true));
    CHECK_FALSE(FollowsTank(true, true, true, 40.0f, true));    // it interrupts the cast first
    CHECK_FALSE(FollowsTank(true, false, false, 40.0f, false));     // the caster is on somebody else
    CHECK_FALSE(FollowsTank(false, true, false, 40.0f, false));     // a melee one has to stand beside it
}

TEST_CASE("Caster escort: only while the tank is near the caster", "[botescort]")
{
    REQUIRE(BotCasterEscort::TankNear(false, 46.0f));
    REQUIRE_FALSE(BotCasterEscort::TankNear(false, 86.0f));
    REQUIRE(BotCasterEscort::TankNear(true, 20.0f));
    REQUIRE_FALSE(BotCasterEscort::TankNear(true, 46.0f));
    // One that interrupts from afar stands between the caster and the tank; while a gather is drawn that counts for nothing.
    REQUIRE(BotCasterEscort::TankNear(false, 70.0f, 40.0f));
    REQUIRE_FALSE(BotCasterEscort::TankNear(false, 90.0f, 40.0f));
    REQUIRE_FALSE(BotCasterEscort::TankNear(false, 70.0f, 5.0f));
    REQUIRE_FALSE(BotCasterEscort::TankNear(true, 46.0f, 40.0f));
}

TEST_CASE("Caster escort: while the party strikes a summoner only a ranged member a short walk away goes", "[botescort]")
{
    CHECK(BotCasterEscort::LeavesSummoner(true, 0.0f));
    CHECK(BotCasterEscort::LeavesSummoner(true, BotCasterEscort::SUMMONER_WALK_YD));
    CHECK_FALSE(BotCasterEscort::LeavesSummoner(true, BotCasterEscort::SUMMONER_WALK_YD + 1.0f));
    CHECK_FALSE(BotCasterEscort::LeavesSummoner(false, 5.0f));
}
