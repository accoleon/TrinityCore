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

#include "BotPullerRules.h"
#include <string_view>

using namespace BotPullerRules;

TEST_CASE("BotPullerRules: an engaged pick finishes a fight, every other pick opens one", "[bots][puller]")
{
    REQUIRE_FALSE(OpensFight(Picker::Engaged));
    for (Picker const picker : { Picker::Route, Picker::WalkClear, Picker::BossRoom, Picker::Guide, Picker::Proximity })
        REQUIRE(OpensFight(picker));
    REQUIRE(SkippedWhenGivenUp(Picker::Route));
    REQUIRE(SkippedWhenGivenUp(Picker::WalkClear));
    REQUIRE_FALSE(SkippedWhenGivenUp(Picker::Guide));
    REQUIRE(std::string_view(PickerName(Picker::WalkClear)) == "walk_clear");
}

TEST_CASE("BotPullerRules: at the cap only what fights the party is picked", "[bots][puller]")
{
    REQUIRE_FALSE(EngagedOnly(2, 3));
    REQUIRE(EngagedOnly(3, 3));
    REQUIRE_FALSE(EngagedOnly(9, 0));
    REQUIRE(EngagedElsewhere(3, 3, false));
    REQUIRE_FALSE(EngagedElsewhere(3, 3, true));
    REQUIRE_FALSE(EngagedElsewhere(2, 3, false));
}

TEST_CASE("BotPullerRules: a bounded hold gives up once and stays over until it is cleared", "[bots][puller]")
{
    HoldClock clock;
    REQUIRE(StepHold(clock, 1000, 500, true) == HoldStep::Hold);
    REQUIRE(StepHold(clock, 1499, 500, true) == HoldStep::Hold);
    REQUIRE(StepHold(clock, 1500, 500, true) == HoldStep::GiveUp);
    REQUIRE(StepHold(clock, 1600, 500, true) == HoldStep::Over);
    clock = {};
    REQUIRE(StepHold(clock, 1700, 500, true) == HoldStep::Hold);
}

TEST_CASE("BotPullerRules: a hold without a bound waits for the engaged creatures and never for a boss room", "[bots][puller]")
{
    HoldClock engaged;
    REQUIRE(StepHold(engaged, 1000, 0, true) == HoldStep::Hold);
    REQUIRE(StepHold(engaged, 900000, 0, true) == HoldStep::Hold);
    HoldClock room;
    REQUIRE(StepHold(room, 1000, 0, false) == HoldStep::GiveUp);
    REQUIRE(StepHold(room, 1001, 0, false) == HoldStep::Over);
    HoldClock zero;
    REQUIRE(StepHold(zero, 0, 500, true) == HoldStep::Hold);
}

TEST_CASE("BotPullerRules: a committed pack is let go behind a carry only while all of it waits", "[bots][puller]")
{
    REQUIRE(CarryDefers(2, 0));
    REQUIRE_FALSE(CarryDefers(2, 1));
    REQUIRE_FALSE(CarryDefers(0, 0));
}

TEST_CASE("BotPullerRules: the idle time runs without progress and stands still while the puller is held", "[bots][puller]")
{
    REQUIRE(IdleAfter(4000, 100, false, false, false) == 4100);
    REQUIRE(IdleAfter(4000, 100, true, true, true) == 0);
    REQUIRE(IdleAfter(4000, 100, false, true, false) == 4000);
    REQUIRE(IdleAfter(4000, 100, false, false, true) == 4000);
    REQUIRE(HurtInFight(100, 90, true));
    REQUIRE_FALSE(HurtInFight(100, 90, false));
    REQUIRE_FALSE(HurtInFight(90, 100, true));
    REQUIRE(std::string_view(IdleReason(false, true)) == "gone");
    REQUIRE(std::string_view(IdleReason(true, true)) == "disengaged");
    REQUIRE(std::string_view(IdleReason(true, false)) == "never_engaged");
}

TEST_CASE("BotPullerRules: the pull brought to a fight waits while the puller's health would stop its gather", "[bots][puller]")
{
    // 80.9 percent as the fight was left for route pull 6, 44.6 as it was picked: the chain began and ended five times in 0.8 s.
    REQUIRE_FALSE(OverlapWaits(6, 80.9f, 45.0f));
    REQUIRE(OverlapWaits(6, 44.6f, 45.0f));
    REQUIRE_FALSE(OverlapWaits(6, 50.8f, 45.0f));
    // A pull out of a fight has its own holds.
    REQUIRE_FALSE(OverlapWaits(0, 44.6f, 45.0f));
}

TEST_CASE("BotPullerRules: an overlap pull takes the route's pick only, a boss overlap goes on to the step", "[bots][puller]")
{
    constexpr uint32 BOSS = 0xFFFFFFFF;
    REQUIRE(RouteOnly(true, 0, BOSS));
    REQUIRE(RouteOnly(false, 7, BOSS));
    REQUIRE_FALSE(RouteOnly(false, BOSS, BOSS));
    REQUIRE_FALSE(RouteOnly(false, 0, BOSS));
    REQUIRE(RefusalHoldsWalk(1, false));
    REQUIRE_FALSE(RefusalHoldsWalk(1, true));
    REQUIRE_FALSE(RefusalHoldsWalk(0, false));
}

TEST_CASE("BotPullerRules: a creature deeper below the floor than the taunt reaches is not pulled from it", "[bots][puller]")
{
    REQUIRE(TauntReachesBelow(12.0f, 30.0f));
    REQUIRE_FALSE(TauntReachesBelow(158.0f, 30.0f));
}

TEST_CASE("BotPullerRules: the give-up clock stands still while the puller is not asked", "[bots][puller]")
{
    REQUIRE(UnaskedMs(0, 90000) == 0);                  // never asked: the clock begins now
    REQUIRE(UnaskedMs(10000, 10400) == 0);              // asked tick by tick
    REQUIRE(UnaskedMs(10000, 71441) == 61441);          // the party walked a passage for a minute
}

TEST_CASE("BotPullerRules: a keystone's living boss is never given up", "[bots][puller]")
{
    REQUIRE(GivesStepUp(60000, 60000, false, true));
    REQUIRE(GivesStepUp(60000, 60000, true, false));    // no boss, or a dead one
    REQUIRE_FALSE(GivesStepUp(59999, 60000, true, false));
    REQUIRE_FALSE(GivesStepUp(600000, 60000, true, true));
    REQUIRE_FALSE(GivesStepUp(600000, 0, false, false)); // no bound configured
}

TEST_CASE("BotPullerRules: the boss of a kill step lives until its encounter is done", "[bots][puller]")
{
    constexpr uint32 NotStarted = 0, InProgress = 1, Done = 3, None = 5;
    REQUIRE(LivingBoss(NotStarted, Done, None));
    REQUIRE(LivingBoss(InProgress, Done, None));
    REQUIRE_FALSE(LivingBoss(Done, Done, None));
    REQUIRE_FALSE(LivingBoss(None, Done, None));
}
