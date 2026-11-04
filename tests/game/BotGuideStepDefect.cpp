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
#include "BotGuideStepDefect.h"

#include <string>

// Item 887: the stale-row guard of `bot_guide_step_defect` (BotGuideMgr::LoadStepDefects). A row is the step's
// only while the step with its ref_id carries the row's quest and `guide#step_order` is the row's src_line.
TEST_CASE("Bot guide step defect stale-row guard", "[botguide]")
{
    std::string const guide = "Leveling Guides\\Starter Guides\\Night Elf Starter";
    std::string const src = guide + "#104";

    SECTION("the step of the same build is accepted")
    {
        CHECK(BotGuideDefectRowMatchesStep(src, 26385, true, guide, 104, 26385));
    }
    SECTION("a ref_id that names no step is stale")
    {
        CHECK_FALSE(BotGuideDefectRowMatchesStep(src, 26385, false, "", 0, 0));
    }
    SECTION("a step with another quest is stale")
    {
        CHECK_FALSE(BotGuideDefectRowMatchesStep(src, 26385, true, guide, 104, 14039));
        CHECK_FALSE(BotGuideDefectRowMatchesStep(src, 26385, true, guide, 104, 0));
    }
    SECTION("a step at another order or in another guide is stale")
    {
        CHECK_FALSE(BotGuideDefectRowMatchesStep(src, 26385, true, guide, 105, 26385));
        CHECK_FALSE(BotGuideDefectRowMatchesStep(src, 26385, true, guide, 10, 26385));
        CHECK_FALSE(BotGuideDefectRowMatchesStep(src, 26385, true, "Leveling Guides\\Starter Guides\\Draenei Starter", 104, 26385));
    }
    SECTION("a src_line the compiler cut at 255 characters still matches its step")
    {
        std::string const longGuide(260, 'g');
        std::string const cut = (longGuide + "#7").substr(0, BOT_GUIDE_DEFECT_SRC_LINE_MAX);
        CHECK(BotGuideDefectRowMatchesStep(cut, 1, true, longGuide, 7, 1));
        CHECK_FALSE(BotGuideDefectRowMatchesStep(cut, 2, true, longGuide, 7, 1));
    }
}
