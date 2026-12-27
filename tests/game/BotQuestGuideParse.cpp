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

// The quest and guide text parsers: pure functions, no Player or World.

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
