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

// The quest/guide text parsers and the guide route's cursor math: pure functions, no Player or World.

#include "tc_catch2.h"
#include "BotGuideMgr.h"
#include "BotQuestMgr.h"
#include "BotTravelMgr.h"

TEST_CASE("ParseBotIdList reads space-separated unsigned ids", "[BotQuestGuide]")
{
    CHECK(ParseBotIdList("").empty());
    CHECK(ParseBotIdList("1 2 3") == std::vector<uint32>{ 1, 2, 3 });
    CHECK(ParseBotIdList("  7   9 ") == std::vector<uint32>{ 7, 9 });
    // a word that is not an unsigned id is skipped, the rest are kept
    CHECK(ParseBotIdList("4 x 5 -6 7.5 8") == std::vector<uint32>{ 4, 5, 8 });
    CHECK(ParseBotIdList("4294967295") == std::vector<uint32>{ 4294967295u });
    CHECK(ParseBotIdList("4294967296").empty());
}

TEST_CASE("ParseBotFastForwardDest needs map and three coordinates", "[BotQuestGuide]")
{
    WorldLocation loc;
    CHECK_FALSE(ParseBotFastForwardDest("", loc));
    CHECK_FALSE(ParseBotFastForwardDest("1 2 3", loc));
    CHECK_FALSE(ParseBotFastForwardDest("a b c d", loc));

    REQUIRE(ParseBotFastForwardDest("1 -616.5 -4188.25 38.0", loc));
    CHECK(loc.GetMapId() == 1);
    CHECK(loc.GetPositionX() == Catch::Approx(-616.5f));
    CHECK(loc.GetPositionY() == Catch::Approx(-4188.25f));
    CHECK(loc.GetPositionZ() == Catch::Approx(38.0f));
    CHECK(loc.GetOrientation() == Catch::Approx(0.0f));

    REQUIRE(ParseBotFastForwardDest("0 1 2 3 1.5", loc));
    CHECK(loc.GetMapId() == 0);
    CHECK(loc.GetOrientation() == Catch::Approx(1.5f));
}

TEST_CASE("ParseGuideAction maps the guide token", "[BotQuestGuide]")
{
    CHECK(ParseGuideAction("goto") == BotGuideAction::Goto);
    CHECK(ParseGuideAction("fpath") == BotGuideAction::Goto);
    CHECK(ParseGuideAction("accept") == BotGuideAction::Accept);
    CHECK(ParseGuideAction("turnin") == BotGuideAction::TurnIn);
    CHECK(ParseGuideAction("kill") == BotGuideAction::Kill);
    CHECK(ParseGuideAction("mob") == BotGuideAction::Mob);
    CHECK(ParseGuideAction("collect") == BotGuideAction::Collect);
    CHECK(ParseGuideAction("complete") == BotGuideAction::Complete);
    CHECK(ParseGuideAction("objective") == BotGuideAction::Objective);
    CHECK(ParseGuideAction("target") == BotGuideAction::Target);
    CHECK(ParseGuideAction("talk") == BotGuideAction::Talk);
    CHECK(ParseGuideAction("use") == BotGuideAction::Use);
    CHECK(ParseGuideAction("home") == BotGuideAction::Home);
    CHECK(ParseGuideAction("buy") == BotGuideAction::Buy);
    CHECK(ParseGuideAction("click") == BotGuideAction::Click);
    CHECK(ParseGuideAction("cast") == BotGuideAction::Cast);
    CHECK(ParseGuideAction("zone") == BotGuideAction::Zone);
    CHECK(ParseGuideAction("ding") == BotGuideAction::Ding);
    CHECK(ParseGuideAction("tip") == BotGuideAction::Tip);
    CHECK(ParseGuideAction("") == BotGuideAction::Other);
    CHECK(ParseGuideAction("Goto") == BotGuideAction::Other);
    CHECK(ParseGuideAction("fly") == BotGuideAction::Other);
}

namespace
{
    BotGuideRoute RouteOf(std::vector<std::pair<uint32, uint16>> const& steps)
    {
        BotGuideRoute route;
        for (auto const& [order, minLevel] : steps)
        {
            BotGuideStep step;
            step.Order = order;
            step.ContentMinLevel = minLevel;
            route.Steps.push_back(step);
        }
        return route;
    }
}

TEST_CASE("BotGuideRoute::IndexOfOrder finds the first row of a step group", "[BotQuestGuide]")
{
    BotGuideRoute const route = RouteOf({ { 1, 0 }, { 1, 0 }, { 3, 0 }, { 5, 0 }, { 5, 0 } });
    CHECK(route.IndexOfOrder(0) == 0);
    CHECK(route.IndexOfOrder(1) == 0);
    CHECK(route.IndexOfOrder(2) == 2);   // no step 2: the first step after it
    CHECK(route.IndexOfOrder(3) == 2);
    CHECK(route.IndexOfOrder(5) == 3);
    CHECK(route.IndexOfOrder(6) == 5);   // past the end: Steps.size()
    CHECK(BotGuideRoute().IndexOfOrder(1) == 0);
}

TEST_CASE("BotGuideRoute::NextStepsFitLevel looks at the next resolved content level", "[BotQuestGuide]")
{
    BotGuideRoute const route = RouteOf({ { 1, 0 }, { 2, 10 }, { 3, 0 }, { 4, 20 } });
    CHECK(route.NextStepsFitLevel(0, 10));    // first resolved level at or after 0 is 10
    CHECK_FALSE(route.NextStepsFitLevel(0, 9));
    CHECK(route.NextStepsFitLevel(2, 20));    // step 3 has none, step 4 needs 20
    CHECK_FALSE(route.NextStepsFitLevel(2, 19));
    CHECK(route.NextStepsFitLevel(4, 1));     // cursor past the end fits
    CHECK(route.NextStepsFitLevel(99, 1));
    CHECK(BotGuideRoute().NextStepsFitLevel(0, 1));

    BotGuideRoute const unresolved = RouteOf({ { 1, 0 }, { 2, 0 } });
    CHECK(unresolved.NextStepsFitLevel(0, 1));
    CHECK(route.ContentFitsLevel(1));         // route's own band is unresolved (0): fits
}

TEST_CASE("BotTravelMgr::SameTarget is horizontal distance plus the same floor", "[BotQuestGuide]")
{
    float const floor = BotTravelMgr::FLOOR_YD;
    CHECK(BotTravelMgr::SameTarget(0, 0, 0, 0, 0, 0, 3.0f));
    CHECK(BotTravelMgr::SameTarget(0, 0, 0, 3, 0, 0, 3.0f));          // exactly the radius
    CHECK_FALSE(BotTravelMgr::SameTarget(0, 0, 0, 3.01f, 0, 0, 3.0f));
    CHECK(BotTravelMgr::SameTarget(0, 0, 0, 2, 2, 0, 3.0f));          // 2.83 yd
    CHECK_FALSE(BotTravelMgr::SameTarget(0, 0, 0, 3, 3, 0, 3.0f));    // 4.24 yd
    CHECK(BotTravelMgr::SameTarget(0, 0, 0, 0, 0, floor, 3.0f));      // within a floor
    CHECK_FALSE(BotTravelMgr::SameTarget(0, 0, 0, 0, 0, floor + 0.1f, 3.0f));   // another floor
    CHECK(BotTravelMgr::SameTarget(0, 0, floor, 0, 0, 0, 3.0f));
}
