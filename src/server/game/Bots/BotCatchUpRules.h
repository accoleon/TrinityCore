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

#ifndef BOT_CATCH_UP_RULES_H
#define BOT_CATCH_UP_RULES_H

#include "Define.h"
#include <set>
#include <string>
#include <string_view>

/// The rules a bot reads its guide again by: which row behind its cursor it goes back to, and the text that keeps a catch-up
/// over a restart.
namespace BotCatchUpRules
{
    enum class Status : uint8 { None, Incomplete, Complete, Failed, Rewarded };
    enum class Kind : uint8 { Accept, TurnIn, Objective, Other };

    struct Row
    {
        Status Quest = Status::None;
        Kind Work = Kind::Other;
        bool Done = false;          // the forward pass passes the row
        bool Working = false;       // the catch-up is at work on the quest
        bool Takeable = false;      // the row takes the quest and the server gives it to this bot now
        bool OwnObjective = false;  // the row names an objective of the quest
        bool OwnOpen = false;       // that objective is open and takes credit now
        bool Later = false;         // a row from the kept one on does the same work
    };

    /// The bot goes back to this row. A quest at work is played like any other: each of its open rows counts.
    inline bool GoesBackTo(Row const& row)
    {
        if (row.Done)
            return false;
        switch (row.Quest)
        {
            case Status::None:
                return row.Takeable && (row.Working || !row.Later);
            case Status::Incomplete:
                return row.Working || (row.Work == Kind::Objective && !row.Later && (!row.OwnObjective || row.OwnOpen));
            case Status::Complete:
                return row.Working || (row.Work == Kind::TurnIn && !row.Later);
            default:
                return false;
        }
    }

    /// What `character_bot_route.catch_up` holds: `<build>;<step_order to return to, or ->;<quests at work>;<quests that failed on that build>`.
    struct Kept
    {
        static constexpr uint32 NO_RETURN = UINT32_MAX;
        std::string Build;
        uint32 ReturnOrder = NO_RETURN;
        std::set<uint32> Working;
        std::set<uint32> Tried;
    };

    TC_GAME_API std::string Write(Kept const& kept);
    /// A text of another build keeps the step to return to only: what failed there is tried again.
    TC_GAME_API Kept Read(std::string_view text, std::string_view build);
    /// One name for the server's code and the SQL its databases have applied.
    TC_GAME_API std::string BuildName(std::string_view revision, std::string_view applied);
}

#endif // BOT_CATCH_UP_RULES_H
