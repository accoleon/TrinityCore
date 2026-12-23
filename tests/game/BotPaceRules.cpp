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
#include "BotPaceRules.h"
#include <cmath>

using namespace BotPaceRules;

namespace
{
    Walk TankWalk(float leftYd)
    {
        Walk walk;
        walk.Tank = true;
        walk.TankBeside = true;
        walk.LeftYd = leftYd;
        walk.Others = 4;
        walk.Beside = 4;
        walk.FightMs = uint32(leftYd / 7.0f * 1000.0f);
        walk.BossMs = walk.FightMs + 90000;
        return walk;
    }
}

TEST_CASE("BotPaceRules: a walk shorter than the ability's worth, and a tank whose party lags", "[bots][pace]")
{
    Ability lust;
    lust.MinYd = 40.0f;
    REQUIRE(Decide(lust, Clock(), TankWalk(39.0f)) == Use::Short);
    REQUIRE(Decide(lust, Clock(), TankWalk(40.0f)) == Use::Yes);
    Walk walk = TankWalk(80.0f);
    walk.FarthestYd = 31.0f;
    REQUIRE(Decide(lust, Clock(), walk) == Use::PartyLags);
    // The member that lags runs up; a group speed takes the party along.
    walk.Tank = false;
    REQUIRE(Decide(lust, Clock(), walk) == Use::Yes);
}

TEST_CASE("BotPaceRules: a group speed waits for the tank and half of the party", "[bots][pace]")
{
    Ability roar;
    roar.MinYd = 60.0f;
    roar.Group = true;
    Walk walk = TankWalk(100.0f);
    walk.Tank = false;
    walk.Beside = 2;
    REQUIRE(Decide(roar, Clock(), walk) == Use::Yes);
    walk.Beside = 1;
    REQUIRE(Decide(roar, Clock(), walk) == Use::Alone);
    walk.Beside = 4;
    walk.TankBeside = false;
    REQUIRE(Decide(roar, Clock(), walk) == Use::Alone);
}

TEST_CASE("BotPaceRules: an ability with a use in the next fight is back for it", "[bots][pace]")
{
    Ability ability;
    ability.For = Kept::Fight;
    ability.NeedMs = 10000;
    Clock clock;
    clock.CooldownMs = 30000;
    // 140 yd are 20 s: back 10 s into the fight.
    REQUIRE(Decide(ability, clock, TankWalk(140.0f)) == Use::Yes);
    REQUIRE(Decide(ability, clock, TankWalk(133.0f)) == Use::Kept);
    // Kept for the boss two pulls on.
    ability.For = Kept::Boss;
    clock.CooldownMs = 120000;
    REQUIRE(Decide(ability, clock, TankWalk(140.0f)) == Use::Yes);
    REQUIRE(Decide(ability, clock, TankWalk(133.0f)) == Use::Kept);
}

TEST_CASE("BotPaceRules: a charged dash leaves the next gather its charges", "[bots][pace]")
{
    Ability roll;
    roll.ChargesKept = 2;
    Clock clock;
    clock.Charges = 3;
    clock.MaxCharges = 3;
    clock.RechargeMs = 20000;
    REQUIRE(Decide(roll, clock, TankWalk(40.0f)) == Use::Yes);
    clock.Charges = 2;
    REQUIRE(Decide(roll, clock, TankWalk(40.0f)) == Use::ChargesKept);
    // The walk is long enough for one to come back.
    REQUIRE(Decide(roll, clock, TankWalk(141.0f)) == Use::Yes);
    // A dash with fewer charges than the row keeps is spent from full.
    clock.Charges = 2;
    clock.MaxCharges = 2;
    REQUIRE(Decide(roll, clock, TankWalk(40.0f)) == Use::Yes);
    clock.Charges = 1;
    REQUIRE(Decide(roll, clock, TankWalk(40.0f)) == Use::ChargesKept);
}

TEST_CASE("BotPaceRules: a tank's long walk out to a pull spends a speed ability, no dash, and none over another", "[bots][pace]")
{
    Ability advance;
    advance.MinYd = 40.0f;
    Walk walk = TankWalk(59.0f);
    walk.Gathers = true;
    REQUIRE(Decide(advance, Clock(), walk) == Use::Short);
    walk.LeftYd = 60.0f;
    REQUIRE(Decide(advance, Clock(), walk) == Use::Yes);
    walk.SpedUp = true;
    REQUIRE(Decide(advance, Clock(), walk) == Use::SpedUp);
    walk.SpedUp = false;
    advance.Jump = true;
    REQUIRE(Decide(advance, Clock(), walk) == Use::Kept);
}

TEST_CASE("BotPaceRules: a ride has to beat the walk with its summon counted", "[bots][pace][ride]")
{
    // 7 yd/s on foot, 14 on the mount: 21 yd pay for the summon.
    REQUIRE(std::fabs(RideSavesSec(21.0f, 7.0f, 14.0f)) < 0.01f);
    REQUIRE(std::fabs(RideSavesSec(140.0f, 7.0f, 14.0f) - 8.5f) < 0.01f);
    REQUIRE(RideSavesSec(0.0f, 7.0f, 14.0f) == 0.0f);
    RideWay way;
    way.Mountable = true;
    way.LeftYd = 48.0f;
    REQUIRE(DecideRide(way) == Ride::Short);
    way.LeftYd = 50.0f;
    REQUIRE(DecideRide(way) == Ride::Yes);
    // A member whose own speed ability is ready spends that on a short walk and rides a long one.
    way.AbilitySec = SPEED_ABILITY_SEC;
    REQUIRE(DecideRide(way) == Ride::Short);
    way.LeftYd = 92.0f;
    REQUIRE(DecideRide(way) == Ride::Yes);
    // A member that runs faster on foot gains less.
    way.AbilitySec = 0.0f;
    way.LeftYd = 50.0f;
    way.RunYdS = 9.8f;
    REQUIRE(DecideRide(way) == Ride::Short);
}

TEST_CASE("BotPaceRules: who may not ride", "[bots][pace][ride]")
{
    RideWay way;
    way.LeftYd = 200.0f;
    REQUIRE(DecideRide(way) == Ride::NoMount);
    way.Mountable = true;
    way.Fights = true;
    REQUIRE(DecideRide(way) == Ride::Fights);
    way.Fights = false;
    way.Wakes = true;
    REQUIRE(DecideRide(way) == Ride::Wakes);
}

TEST_CASE("BotPaceRules: the tank rides with its whole party or walks", "[bots][pace][ride]")
{
    RideWay way;
    way.Mountable = true;
    way.LeftYd = 120.0f;
    way.Together = true;
    REQUIRE(DecideRide(way) == Ride::PartyLags);
    way.PartyRides = true;
    REQUIRE(DecideRide(way) == Ride::Yes);
    way.FarthestYd = 31.0f;
    REQUIRE(DecideRide(way) == Ride::PartyLags);
    // The member far behind rides alone.
    way.Together = false;
    way.PartyRides = false;
    REQUIRE(DecideRide(way) == Ride::Yes);
}

TEST_CASE("BotPaceRules: where a rider goes on foot", "[bots][pace][ride]")
{
    Rider rider;
    rider.LeftYd = 60.0f;
    REQUIRE(EndOf(rider) == RideEnd::Rides);
    // A healer's spells reach the fight from there.
    rider.FightYd = 41.0f;
    REQUIRE(EndOf(rider) == RideEnd::Rides);
    rider.FightYd = 40.0f;
    REQUIRE(EndOf(rider) == RideEnd::FightNear);
    rider.FightYd = -1.0f;
    rider.PackNear = true;
    REQUIRE(EndOf(rider) == RideEnd::PackNear);
    rider.PackNear = false;
    rider.LeftYd = 0.0f;
    REQUIRE(EndOf(rider) == RideEnd::Arrived);
    rider.Struck = true;
    REQUIRE(EndOf(rider) == RideEnd::Struck);
}

TEST_CASE("BotPaceRules: a rider that stands goes on foot, one held on its run back does not", "[bots][pace][ride]")
{
    Rider rider;
    rider.LeftYd = 60.0f;
    // One held before its first step waits longer than one that rode.
    rider.StandsMs = FOOT_STAND_FIRST_MS - 1;
    REQUIRE(EndOf(rider) == RideEnd::Rides);
    rider.StandsMs = FOOT_STAND_FIRST_MS;
    REQUIRE(EndOf(rider) == RideEnd::Stands);
    rider.RodeYd = RIDE_BEGUN_YD;
    rider.StandsMs = FOOT_STAND_MS - 1;
    REQUIRE(EndOf(rider) == RideEnd::Rides);
    rider.StandsMs = FOOT_STAND_MS;
    REQUIRE(EndOf(rider) == RideEnd::Stands);
    rider.Route = true;
    REQUIRE(EndOf(rider) == RideEnd::Rides);
    rider.Rests = true;
    REQUIRE(EndOf(rider) == RideEnd::Rests);
}

TEST_CASE("BotPaceRules: a puller that rides to its creature goes to the creature's place", "[bots][pace][ride]")
{
    // A chase stands while its creature is not the chaser's victim, and a rider has none.
    REQUIRE(RidesToPoint(true, false));
    REQUIRE_FALSE(RidesToPoint(true, true));
    REQUIRE_FALSE(RidesToPoint(false, false));
    REQUIRE_FALSE(RidesToPoint(false, true));
}

TEST_CASE("BotPaceRules: the way back of a member that released", "[bots][pace][ride]")
{
    // 350 yd: 50 s on foot; ridden up to 40 yd before the fight 29.4 s.
    REQUIRE(std::fabs(WayBackSec(350.0f, 0.0f, 7.0f, 14.0f) - 50.0f) < 0.01f);
    REQUIRE(std::fabs(WayBackSec(350.0f, 350.0f, 7.0f, 14.0f) - 29.36f) < 0.05f);
    // Half of it indoors.
    REQUIRE(std::fabs(WayBackSec(350.0f, 180.0f, 7.0f, 14.0f) - 41.5f) < 0.05f);
    // A short stretch is walked.
    REQUIRE(std::fabs(WayBackSec(100.0f, 80.0f, 7.0f, 14.0f) - 100.0f / 7.0f) < 0.01f);
}

TEST_CASE("BotPaceRules: who rides after the tank during a gather", "[bots][pace][ride]")
{
    // Between pulls every member may, one on an errand of its own never.
    REQUIRE(CatchUpRides(false, false, false, false));
    REQUIRE_FALSE(CatchUpRides(true, false, false, true));
    // During a gather the members keep behind the tank on foot; a ride that has begun goes on.
    REQUIRE_FALSE(CatchUpRides(false, true, false, false));
    REQUIRE(CatchUpRides(false, true, true, false));
    // The one that comes back from a boon or a gate's spawn has the whole way before it.
    REQUIRE(CatchUpRides(false, true, false, true));
    REQUIRE_FALSE(CatchUpRides(true, true, false, true));
}

TEST_CASE("BotPaceRules: the part of a way that is walked", "[bots][pace][ride]")
{
    // 150 yd: ridden up to the fight's reach.
    REQUIRE(FootYd(true, 150.0f, 8.0f, 14.0f) == FOOT_FIGHT_YD);
    // No mount can be summoned, or the ride would save too little.
    REQUIRE(FootYd(false, 150.0f, 8.0f, 14.0f) == 150.0f);
    REQUIRE(FootYd(true, 80.0f, 8.0f, 14.0f) == 80.0f);
    REQUIRE(FootYd(true, 0.0f, 8.0f, 14.0f) == 0.0f);
}
