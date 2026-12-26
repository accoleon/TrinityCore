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
#include "tc_catch2.h"

#include "BotAfterTankRules.h"

using namespace BotAfterTankRules;

TEST_CASE("After the tank: the hardest to kill with its defensives holds, never the healer, the raiser last", "[botaftertank]")
{
    std::vector<Member> party(4);
    party[0] = { .Healer = true, .Defensive = true, .Toughness = 900.0f };
    party[1] = { .Melee = true, .Defensive = true, .Toughness = 300.0f };
    party[2] = { .Melee = true, .Toughness = 500.0f };
    party[3] = { .Toughness = 100.0f };
    CHECK(HolderOf(party, -1) == 1);
    party[1].Raiser = true;
    CHECK(HolderOf(party, -1) == 2);
    party[2].Alive = party[3].Alive = false;
    CHECK(HolderOf(party, -1) == 1);
    party[1].Alive = false;
    CHECK(HolderOf(party, -1) == -1);
}

TEST_CASE("After the tank: the holder stays while nobody is much better", "[botaftertank]")
{
    std::vector<Member> party(2);
    party[0].Toughness = 100.0f;
    party[1].Toughness = 120.0f;
    CHECK(HolderOf(party, 0) == 0);
    party[1].Toughness = 140.0f;
    CHECK(HolderOf(party, 0) == 1);
    party[1].Alive = false;
    CHECK(HolderOf(party, 1) == 0);
}

TEST_CASE("After the tank: of two alike the one the creatures turned to holds", "[botaftertank]")
{
    std::vector<Member> party(2);
    party[0].Toughness = 120.0f;
    party[1].Toughness = 100.0f;
    party[1].OnIt = 3;
    CHECK(HolderOf(party, -1) == 1);
    party[0].Defensive = true;
    CHECK(HolderOf(party, -1) == 0);
}

TEST_CASE("After the tank: every living member has one task", "[botaftertank]")
{
    CHECK(TaskOf({ .Alive = false }, false, true) == Task::None);
    CHECK(TaskOf({ .Raiser = true, .OnIt = 2 }, true, false) == Task::Raise);
    CHECK(TaskOf({ .Melee = true, .OnIt = 3 }, true, false) == Task::Hold);
    CHECK(TaskOf({ .Drops = true, .OnIt = 1 }, false, true) == Task::Drop);
    // Nobody to hand the creatures to.
    CHECK(TaskOf({ .Drops = true, .OnIt = 1 }, false, false) == Task::Away);
    CHECK(TaskOf({ .Melee = true, .OnIt = 1 }, false, true) == Task::Away);
    CHECK(TaskOf({ .Melee = true, .Defensive = true, .OnIt = 1 }, false, true) == Task::Fight);
    CHECK(TaskOf({ .Melee = true, .NearestYd = 2.0f }, false, true) == Task::Fight);
    CHECK(TaskOf({ .Healer = true, .NearestYd = 9.0f }, false, true) == Task::Away);
    CHECK(TaskOf({ .Healer = true, .NearestYd = 14.0f }, false, true) == Task::Fight);
    CHECK(TaskOf({ .Healer = true, .NearestYd = 14.0f, .Out = true }, false, true) == Task::Away);
}

TEST_CASE("After the tank: the wipe is called with nobody to heal or raise and creatures that live on", "[botaftertank]")
{
    Hope hope{ .Members = 5, .Living = 3 };
    CHECK(CallsWipe(hope));
    hope.FightLeftSec = 5.0f;
    CHECK_FALSE(CallsWipe(hope));
    hope.FightLeftSec = 40.0f;
    CHECK(CallsWipe(hope));
    hope.Raise = true;
    CHECK_FALSE(CallsWipe(hope));
    hope.Raise = false;
    hope.HealerLives = true;
    CHECK_FALSE(CallsWipe(hope));
    CHECK_FALSE(CallsWipe({ .Members = 2, .Living = 1 }));
}

TEST_CASE("The last member of a lost boss fight lets go", "[botaftertank]")
{
    Hope hope{ .Members = 5, .Living = 1, .FightLeftSec = 600.0f };
    CHECK(LastLetsGo(hope, true, 12000));
    CHECK_FALSE(LastLetsGo(hope, true, 5000));      // the pace still holds the others' damage
    CHECK_FALSE(LastLetsGo(hope, false, 12000));    // the dead run back into another fight
    hope.FightLeftSec = 60.0f;
    CHECK_FALSE(LastLetsGo(hope, true, 12000));
    hope.FightLeftSec = -1.0f;
    CHECK_FALSE(LastLetsGo(hope, true, 12000));
    hope.FightLeftSec = 600.0f;
    hope.Raise = true;
    CHECK_FALSE(LastLetsGo(hope, true, 12000));
    hope.Raise = false;
    hope.Living = 2;
    CHECK_FALSE(LastLetsGo(hope, true, 12000));
}

TEST_CASE("After the tank: the fight's pace from the damage its creatures took", "[botaftertank]")
{
    Pace pace;
    CHECK(pace.LeftSec(100.0f) < 0.0f);
    for (int i = 0; i < 100; ++i)
        pace.Note(20.0f, 0.2f);
    CHECK(pace.DamagePerSec > 95.0f);
    CHECK(pace.LeftSec(1000.0f) < 10.6f);
    float const before = pace.DamagePerSec;
    pace.Note(50.0f, 0.0f);
    CHECK(pace.DamagePerSec == before);
}

TEST_CASE("After the tank: one defensive at a time, a raised tank's before the creatures are on it", "[botaftertank]")
{
    CHECK(Shields(1, false));
    CHECK_FALSE(Shields(1, true));
    CHECK_FALSE(Shields(0, false));
    CHECK(RaisedShields(1000, true, 0, 6.0f, 60.0f));
    CHECK_FALSE(RaisedShields(1000, false, 0, 6.0f, 60.0f));
    CHECK(RaisedShields(1000, false, 1, 6.0f, 60.0f));
    CHECK_FALSE(RaisedShields(1000, true, 0, 30.0f, 60.0f));
    CHECK_FALSE(RaisedShields(7000, true, 1, 2.0f, 60.0f));
    CHECK_FALSE(RaisedShields(1000, true, 1, 2.0f, 95.0f));
}

TEST_CASE("After the tank: the last member fights again when somebody can be raised or the boss dies", "[botaftertank]")
{
    Hope hope{ .Members = 5, .Living = 1, .FightLeftSec = 600.0f };
    CHECK(LastStillLetsGo(hope, true));
    hope.FightLeftSec = -1.0f;                                                  // it casts nothing: the kill time is unknown
    CHECK(LastStillLetsGo(hope, true));
    hope.FightLeftSec = 4.0f;
    CHECK_FALSE(LastStillLetsGo(hope, true));
    hope.FightLeftSec = 600.0f;
    hope.Raise = true;
    CHECK_FALSE(LastStillLetsGo(hope, true));
    hope.Raise = false;
    CHECK_FALSE(LastStillLetsGo(hope, false));
    hope.Living = 2;
    CHECK_FALSE(LastStillLetsGo(hope, true));
}
