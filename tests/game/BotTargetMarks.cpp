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
#include "BotAssistRules.h"
#include "BotFinishRules.h"
#include "BotPriorityEnemy.h"
#include "BotReachTarget.h"
#include "BotTargetMarks.h"

using namespace BotTargetMarks;

TEST_CASE("Target marks: a dealer stays in the cleave of the wanted enemy while nothing puts that one first", "[bottargetmarks]")
{
    CHECK(Keeps({ STRIKES + TICKS, TICKS, false, 5.0f }));
    // Marks alike on both, the other one more urgent, and one that stands out of the cleave.
    CHECK_FALSE(Keeps({ TICKS, TICKS, false, 5.0f }));
    CHECK_FALSE(Keeps({ STRIKES, 0, true, 5.0f }));
    CHECK_FALSE(Keeps({ STRIKES, 0, false, CLEAVE_YARDS + 1.0f }));
}

TEST_CASE("Target marks: those of a specialization that only tick never take strikes", "[bottargetmarks]")
{
    for (Mark const& of : MARKS)
    {
        uint32 ticks = 0;
        for (Mark const& mark : MARKS)
            if (mark.Spec == of.Spec && mark.Worth == TICKS)
                ticks += TICKS;
        CHECK_FALSE(TakesStrikes(ticks));
    }
    CHECK(TakesStrikes(STRIKES));
    CHECK(CleaveQuarters(0, 0) == 0);
    CHECK(CleaveQuarters(12, 12) > CleaveQuarters(6, 12));
    CHECK(CleaveQuarters(7, 12) == CleaveQuarters(6, 12));
}

TEST_CASE("Target marks: what presses in the kill order", "[bottargetmarks]")
{
    using namespace BotPriorityEnemy;
    Stand stand;
    for (int i = 0; i < 4; ++i)
    {
        Enemy enemy;
        enemy.Health = enemy.MaxHealth = 20e6;
        enemy.HarmPerSec = 0.05;
        stand.Enemies.push_back(enemy);
    }
    CHECK_FALSE(Presses(stand, 0, 1));
    // Somewhat more health is no reason to leave the marks, much more damage on the party is.
    stand.Enemies[1].Health = 16e6;
    CHECK_FALSE(Presses(stand, 0, 1));
    stand.Enemies[0].HarmPerSec = 0.5;
    CHECK(Presses(stand, 0, 1));
    stand.Enemies[0].HarmPerSec = 0.05;
    stand.Enemies[0].Focus = 1;
    CHECK(Presses(stand, 0, 1));
    stand.Enemies[1].Focus = 0;
    CHECK_FALSE(Presses(stand, 0, 1));
    stand.Enemies[0].Ends = true;
    CHECK(Presses(stand, 0, 1));
}

TEST_CASE("Target marks: the picks in reach take the marked enemy before the one with the most health", "[bottargetmarks]")
{
    using Enemy = BotReachTarget::Enemy;
    CHECK(BotReachTarget::Pick({ Enemy{ 100, true, true, false, 0 }, Enemy{ 50, true, true, false, STRIKES } }) == 1);
    CHECK(BotReachTarget::Pick({ Enemy{ 100, true, true, false, 0 }, Enemy{ 50, true, false, false, STRIKES } }) == 0);
    CHECK(BotReachTarget::Pick({ Enemy{ 100, true, true, true, 0 }, Enemy{ 50, true, true, false, STRIKES } }) == 0);

    std::vector<BotAssistRules::HeldSpotView> views(3);
    for (BotAssistRules::HeldSpotView& view : views)
        view.InReach = true;
    views[0].Health = 100;
    views[1].Marks = STRIKES;
    CHECK(BotAssistRules::HeldSpotPick(views) == 1);
    views[2].Ordered = true;
    CHECK(BotAssistRules::HeldSpotPick(views) == 2);
    views[2].Ordered = false;
    views[2].Marks = BEFORE_ALL;
    CHECK(BotAssistRules::HeldSpotPick(views) == 2);
}

TEST_CASE("Target marks: a member without marks elsewhere ends the last creature", "[bottargetmarks]")
{
    std::vector<BotFinish::Left> const left = { { 100.0, 1.0, 0.0 } };
    std::vector<BotFinish::Hand> hands(2);
    for (BotFinish::Hand& hand : hands)
        hand.Reaches = { true };
    hands[0].PerSec = 40.0;
    hands[1].PerSec = 30.0;
    CHECK(BotFinish::Plan(left, hands) == std::vector<int>{ 0, -1 });
    hands[0].Bound = { true };
    CHECK(BotFinish::Plan(left, hands) == std::vector<int>{ -1, 0 });
}
