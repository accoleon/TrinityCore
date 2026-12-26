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

#include "BotHealerReach.h"

using namespace BotHealerReach;

namespace
{
    Member At(float yd, float health = 100.0f)
    {
        Member member;
        member.Yd = yd;
        member.HealthPct = health;
        return member;
    }
}

TEST_CASE("Healer reach: a member at the edge of the reach is missed before it is hurt", "[bothealerreach]")
{
    CHECK(KeepYd(40.0f) == 35.0f);
    CHECK(Missed({ At(10.0f), At(34.9f) }, 40.0f) == -1);
    CHECK(Missed({ At(10.0f), At(37.0f), At(39.0f) }, 40.0f) == 1);
    CHECK(Missed({}, 40.0f) == -1);
}

TEST_CASE("Healer reach: a member out of sight is missed at any distance", "[bothealerreach]")
{
    Member hidden = At(8.0f);
    hidden.Sees = false;
    CHECK(Missed({ At(10.0f), hidden }, 40.0f) == 1);
}

TEST_CASE("Healer reach: no stand for a member that runs back or walks for a mechanic", "[bothealerreach]")
{
    Member passing = At(38.0f);
    passing.Passing = true;
    CHECK(Missed({ passing, At(170.0f) }, 40.0f) == -1);
    CHECK(Missed({ passing, At(170.0f), At(36.0f) }, 40.0f) == 2);
}

TEST_CASE("Healer reach: a member in reach below half health is healed before the healer walks for another", "[bothealerreach]")
{
    CHECK(Missed({ At(12.0f, 40.0f), At(37.0f) }, 40.0f) == -1);
    // One it does not reach is no reason to stay.
    CHECK(Missed({ At(44.0f, 40.0f), At(12.0f) }, 40.0f) == 0);
    Member hidden = At(12.0f, 40.0f);
    hidden.Sees = false;
    CHECK(Missed({ hidden }, 40.0f) == 0);
}

TEST_CASE("Healer reach: a short heal reach keeps at least half of it", "[bothealerreach]")
{
    CHECK(KeepYd(8.0f) == 4.0f);
}

TEST_CASE("Use link: a combat elsewhere does not hold the bot at the object", "[bothealerreach]")
{
    CHECK(UseLinkInCombat(false, { 170.0f, 210.0f }));
    CHECK(UseLinkInCombat(false, {}));
    CHECK_FALSE(UseLinkInCombat(true, { 170.0f }));
    CHECK_FALSE(UseLinkInCombat(false, { 170.0f, 25.0f }));
}

TEST_CASE("Healer reach: a party's ranged members keep no distance to the target", "[bothealerreach]")
{
    CHECK_FALSE(KeepsBand(false));
    CHECK(KeepsBand(true));
}

TEST_CASE("Healer reach: a gather's stand is kept while the tank steps round its pack", "[bothealerreach]")
{
    CHECK(StackLeaveYd(12.0f, 40.0f, true) == 20.0f);
    // A damage dealer keeps a stand inside the healer's reach of the tank, and does not walk for every step of his.
    CHECK(DEALER_LEAVE_YD - DEALER_STACK_YD >= 5.0f);
    CHECK(DEALER_LEAVE_YD < 40.0f);
    CHECK(StackLeaveYd(12.0f, 15.0f, true) == 15.0f);
    CHECK(StackLeaveYd(6.0f, 40.0f, false) == 6.0f);
    CHECK(StackLeaveYd(40.0f, 40.0f, false) == 40.0f);
}

TEST_CASE("Healer reach: a melee healer thrown out of reach heals from where it stands", "[bothealerreach]")
{
    Member const hurt{ .Yd = 20.0f, .HealthPct = 45.0f };
    Member const well{ .Yd = 10.0f, .HealthPct = 95.0f };
    CHECK(StandsToHeal({ hurt, well }, 40.0f, false));
    CHECK_FALSE(StandsToHeal({ well }, 40.0f, false));
    // it stays until all are well above the health it began at
    Member const mending{ .Yd = 20.0f, .HealthPct = 75.0f };
    CHECK_FALSE(StandsToHeal({ mending, well }, 40.0f, false));
    CHECK(StandsToHeal({ mending, well }, 40.0f, true));
    // a hurt member it does not reach or see is walked to; one far away is not of its fight
    CHECK_FALSE(StandsToHeal({ hurt, { .Yd = 45.0f, .HealthPct = 30.0f } }, 40.0f, false));
    CHECK_FALSE(StandsToHeal({ hurt, { .Yd = 15.0f, .Sees = false, .HealthPct = 30.0f } }, 40.0f, false));
    CHECK(StandsToHeal({ hurt, { .Yd = 90.0f, .HealthPct = 30.0f } }, 40.0f, false));
    // the tank out of reach at 77 %: the answer is the same whether it stands already, so it does not set out and stop in turn
    Member const tank{ .Yd = 42.0f, .HealthPct = 77.0f };
    CHECK(StandsToHeal({ hurt, tank }, 40.0f, false));
    CHECK(StandsToHeal({ hurt, tank }, 40.0f, true));
}

TEST_CASE("Healer reach: a healer behind the puller stands for a member that goes down", "[bothealerreach]")
{
    Member const well{ .Yd = 25.0f, .HealthPct = 100.0f };
    Member const hurt{ .Yd = 27.0f, .HealthPct = 50.0f };
    CHECK_FALSE(StandsOnTheWay({ well }, well, 40.0f, false, false));
    CHECK(StandsOnTheWay({ well, hurt }, well, 40.0f, false, false));
    // one that dies of its auras is not left behind, and does not stop the healer while it keeps up
    CHECK(StandsOnTheWay({ { .Yd = 37.0f, .HealthPct = 90.0f, .Dying = true } }, well, 40.0f, false, false));
    CHECK(StandsOnTheWay({ { .Yd = 20.0f, .Sees = false, .HealthPct = 90.0f, .Dying = true } }, well, 40.0f, false, false));
    CHECK_FALSE(StandsOnTheWay({ { .Yd = 20.0f, .HealthPct = 90.0f, .Dying = true } }, well, 40.0f, false, false));
    CHECK(StandsOnTheWay({ { .Yd = 50.0f, .HealthPct = 90.0f, .Dying = true } }, well, 40.0f, false, false));
    CHECK_FALSE(StandsOnTheWay({ { .Yd = 65.0f, .HealthPct = 90.0f, .Dying = true } }, well, 40.0f, false, false));
    CHECK(StandsOnTheWay({ { .HealthPct = 75.0f, .Dying = true } }, well, 40.0f, false, false));
    CHECK_FALSE(StandsOnTheWay({ { .HealthPct = 75.0f, .Dying = true } }, { .Yd = 50.0f, .HealthPct = 40.0f }, 40.0f, false, true));
    // the way leads to the puller: a hurt one behind the healer is no reason to go, the hurt puller is
    CHECK(StandsOnTheWay({ hurt, { .Yd = 45.0f, .HealthPct = 30.0f } }, well, 40.0f, false, false));
    CHECK_FALSE(StandsOnTheWay({ hurt }, { .Yd = 45.0f, .HealthPct = 60.0f }, 40.0f, false, false));
}

TEST_CASE("Healer reach: a stand behind the puller ends once it is out of reach and does not begin again at that yard", "[bothealerreach]")
{
    Member const hurt{ .Yd = 27.0f, .HealthPct = 50.0f };
    Member const dying{ .HealthPct = 60.0f, .Dying = true };
    for (Member const& member : { hurt, dying })
    {
        CHECK(StandsOnTheWay({ member }, { .Yd = 39.9f }, 40.0f, true, false));
        CHECK_FALSE(StandsOnTheWay({ member }, { .Yd = 40.1f }, 40.0f, true, false));
        CHECK_FALSE(StandsOnTheWay({ member }, { .Yd = 39.9f }, 40.0f, false, false));
        CHECK(StandsOnTheWay({ member }, { .Yd = 27.0f }, 40.0f, false, false));
        // a puller that stands for its healer is not lost meanwhile
        CHECK(StandsOnTheWay({ member }, { .Yd = 55.0f }, 40.0f, false, true));
        CHECK_FALSE(StandsOnTheWay({ member }, { .Yd = 61.0f }, 40.0f, true, true));
    }
}

TEST_CASE("Healer reach: a stand for a dying member behind the healer does not turn at one yard", "[bothealerreach]")
{
    Member const puller{ .Yd = 41.0f };
    CHECK(StandsOnTheWay({ { .Yd = 35.1f, .Dying = true } }, puller, 40.0f, false, false));
    CHECK_FALSE(StandsOnTheWay({ { .Yd = 34.9f, .Dying = true } }, puller, 40.0f, false, false));
    CHECK(StandsOnTheWay({ { .Yd = 34.9f, .Dying = true } }, puller, 40.0f, true, false));
    CHECK_FALSE(StandsOnTheWay({ { .Yd = 29.9f, .Dying = true } }, puller, 40.0f, true, false));
}

TEST_CASE("Healer reach: the healer's fight is in the area most of its patients stand in", "[bothealerreach]")
{
    CHECK(HealsInside(4, 4));
    CHECK(HealsInside(2, 4));
    CHECK_FALSE(HealsInside(1, 4));
    CHECK_FALSE(HealsInside(0, 0));
}

TEST_CASE("Healer reach: a heal about to land is finished in a hazard the healer survives", "[bothealerreach]")
{
    CHECK(FinishesHeal(790, 50.0f, 89.0f, -1));
    CHECK_FALSE(FinishesHeal(1001, 50.0f, 89.0f, -1));
    // The member is not hurt enough, or the healer is hurt itself.
    CHECK_FALSE(FinishesHeal(790, 60.0f, 89.0f, -1));
    CHECK_FALSE(FinishesHeal(790, 50.0f, 49.0f, -1));
    // A strike the healer still walks out of after the heal, and one it does not.
    CHECK(FinishesHeal(790, 50.0f, 30.0f, 1790));
    CHECK_FALSE(FinishesHeal(790, 50.0f, 100.0f, 1789));
}

TEST_CASE("Healer reach: the healer goes back to a member that dies out of its reach behind the puller", "[bothealerreach]")
{
    Member const puller{ .Yd = 15.0f };
    Member const self{ .Yd = 0.0f };
    CHECK(GoesOnTheWay({ self, { .Yd = 74.0f, .HealthPct = 68.0f, .Dying = true } }, puller, 40.0f) == 1);
    // The nearest of two.
    CHECK(GoesOnTheWay({ self, { .Yd = 74.0f, .Dying = true }, { .Yd = 55.0f, .Dying = true } }, puller, 40.0f) == 2);
    // In reach it is healed from where the healer stands; one out of sight is not in reach.
    CHECK(GoesOnTheWay({ self, { .Yd = 39.0f, .Dying = true } }, puller, 40.0f) == -1);
    CHECK(GoesOnTheWay({ self, { .Yd = 20.0f, .Sees = false, .Dying = true } }, puller, 40.0f) == 1);
    // Not for one that lives, one that comes back from a mechanic, or one too far.
    CHECK(GoesOnTheWay({ self, { .Yd = 74.0f, .HealthPct = 68.0f } }, puller, 40.0f) == -1);
    CHECK(GoesOnTheWay({ self, { .Yd = 74.0f, .Passing = true, .Dying = true } }, puller, 40.0f) == -1);
    CHECK(GoesOnTheWay({ self, { .Yd = 91.0f, .Dying = true } }, puller, 40.0f) == -1);
    // Another member, the healer itself or the puller needs the heals; the puller is at the end of the reach.
    CHECK(GoesOnTheWay({ self, { .Yd = 74.0f, .Dying = true }, { .Yd = 10.0f, .HealthPct = 60.0f } }, puller, 40.0f) == -1);
    CHECK(GoesOnTheWay({ { .HealthPct = 60.0f }, { .Yd = 74.0f, .Dying = true } }, puller, 40.0f) == -1);
    CHECK(GoesOnTheWay({ self, { .Yd = 74.0f, .Dying = true } }, { .Yd = 15.0f, .HealthPct = 79.0f }, 40.0f) == -1);
    CHECK(GoesOnTheWay({ self, { .Yd = 74.0f, .Dying = true } }, { .Yd = 36.0f }, 40.0f) == -1);
}

TEST_CASE("Healer reach: a damage dealer strikes from no place the healer does not reach", "[bothealerreach]")
{
    CHECK_FALSE(BeyondHealer(40.0f, 40.0f));
    CHECK(BeyondHealer(40.5f, 40.0f));
}

TEST_CASE("Healer reach: a member struck out of reach at low health dies", "[bothealerreach]")
{
    // Of its auras, in reach or not.
    CHECK(Dies(10.0f, 100.0f, false, true));
    // Of the next hits, where no heal reaches it.
    CHECK(Dies(100.0f, 24.0f, true, false));
    CHECK_FALSE(Dies(100.0f, 24.0f, true, true));
    CHECK_FALSE(Dies(100.0f, 24.0f, false, false));
    CHECK_FALSE(Dies(100.0f, 40.0f, true, false));
    // The healer beside a puller that is well goes back to it.
    Member const puller{ .Yd = 15.0f };
    CHECK(GoesOnTheWay({ { .Yd = 60.0f, .Sees = false, .HealthPct = 24.0f, .Dying = Dies(100.0f, 24.0f, true, false) } }, puller, 40.0f) == 0);
    CHECK(GoesOnTheWay({ { .Yd = 60.0f, .Sees = false, .HealthPct = 24.0f, .Dying = Dies(100.0f, 24.0f, false, false) } }, puller, 40.0f) == -1);
}

TEST_CASE("Healer reach: no member walks to a creature that parts it from its party", "[bothealerreach]")
{
    // A damage dealer: the healer reaches it there, or the creature is the puller's.
    CHECK(PartsFromParty(false, 60.0f, 99.0f, 115.0f, 120.0f, 40.0f));
    CHECK_FALSE(PartsFromParty(false, 60.0f, 30.0f, 115.0f, 120.0f, 40.0f));
    CHECK_FALSE(PartsFromParty(false, 60.0f, 99.0f, 10.0f, 5.0f, 40.0f));
    // What it strikes from where it stands it strikes.
    CHECK_FALSE(PartsFromParty(false, 0.0f, 99.0f, 115.0f, 120.0f, 40.0f));
    // The healer keeps the puller in reach, less a step.
    CHECK(PartsFromParty(true, 10.0f, 0.0f, 36.0f, 40.0f, 40.0f));
    CHECK_FALSE(PartsFromParty(true, 10.0f, 0.0f, 35.0f, 40.0f, 40.0f));
}

TEST_CASE("Healer reach: who runs ahead to a gather's stand stops until the other closed up", "[bothealerreach]")
{
    // A damage dealer nearer the stand than its healer.
    CHECK(WaitsOnWayBack(36.0f, 60.0f, 95.0f, 40.0f, false));
    CHECK_FALSE(WaitsOnWayBack(34.0f, 60.0f, 93.0f, 40.0f, false));
    CHECK(WaitsOnWayBack(34.0f, 60.0f, 93.0f, 40.0f, true));
    CHECK_FALSE(WaitsOnWayBack(30.0f, 60.0f, 89.0f, 40.0f, true));
    // The one behind goes on, so the two never stand for each other.
    CHECK_FALSE(WaitsOnWayBack(50.0f, 95.0f, 60.0f, 40.0f, false));
    // One that is not on this way is not waited for.
    CHECK_FALSE(WaitsOnWayBack(120.0f, 10.0f, 130.0f, 40.0f, true));
    // Not only the last yards count: a member far ahead of the healer stops wherever it is.
    CHECK(WaitsOnWayBack(48.0f, 105.0f, 145.0f, 40.0f, false));
    using BotHealerReach::MayWaitOnWayBack;
    CHECK(MayWaitOnWayBack(true, false, false));
    // The puller stands with the pack: everybody goes to it, or on to the boss's floor, which it waits for.
    CHECK_FALSE(MayWaitOnWayBack(true, false, true));
    CHECK_FALSE(MayWaitOnWayBack(true, true, false));
    CHECK_FALSE(MayWaitOnWayBack(false, false, false));
}
