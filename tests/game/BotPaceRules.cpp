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
