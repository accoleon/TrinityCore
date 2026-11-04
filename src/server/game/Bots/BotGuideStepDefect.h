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

#ifndef TRINITY_BOT_GUIDE_STEP_DEFECT_H
#define TRINITY_BOT_GUIDE_STEP_DEFECT_H

#include <cstdint>
#include <string>
#include <string_view>

/// A dead guide step the offline compiler found (`bot_guide_step_defect`, owner `guide`, written by
/// tools/tc-probe): the step's target cannot exist in this world data, so a bot skips the step before it
/// travels, searches or interacts. Only the five dead kinds of tools/tc-probe/defects.py `DEAD_KINDS` load.
struct BotGuideStepDefect
{
    std::string Kind;       // quest_missing | no_starter | no_ender | starter_unspawned | ender_unspawned
    uint32_t QuestId = 0;
    uint32_t Entry = 0;
    std::string SrcLine;    // "<guide>#<step_order>" of the compile that wrote the row
    std::string Detail;
};

/// The defect `src_line` column is VARCHAR(255) and the compiler truncates it there.
constexpr std::size_t BOT_GUIDE_DEFECT_SRC_LINE_MAX = 255;

/// The stale-row guard. A defect row names its step by `ref_id` = `bot_guide_step.id`, and that id is only valid
/// for the build that wrote both tables. The row is accepted only when the step with that id exists, carries the
/// row's quest, and its `guide#step_order` is the row's `src_line`; anything else is a row of another build.
inline bool BotGuideDefectRowMatchesStep(std::string_view srcLine, uint32_t rowQuest, bool stepFound,
    std::string_view stepGuide, uint32_t stepOrder, uint32_t stepQuest)
{
    if (!stepFound || rowQuest != stepQuest)
        return false;

    std::string expect(stepGuide);
    expect += '#';
    expect += std::to_string(stepOrder);
    if (expect.size() > BOT_GUIDE_DEFECT_SRC_LINE_MAX)
        expect.resize(BOT_GUIDE_DEFECT_SRC_LINE_MAX);
    return srcLine == expect;
}

#endif
