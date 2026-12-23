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

#ifndef TRINITYCORE_WORLD_QUEST_MGR_H
#define TRINITYCORE_WORLD_QUEST_MGR_H

#include "Define.h"
#include "Optional.h"
#include <ctime>
#include <map>
#include <unordered_map>
#include <vector>

class Player;

namespace WorldPackets::Quest
{
    class WorldQuestUpdateResponse;
}

// Which world quests are active. The client shows a world quest while a world state has the quest's value (`world_quest`),
// so the quests of one world state take turns: one value is active for its duration (`world_quest_duration`), then another
// is drawn. Only quests the server can start (a quest giver or a task quest area) take part. A world quest without rows in
// both tables is not managed: it is always available and is not reset.
class TC_GAME_API WorldQuestMgr
{
public:
    WorldQuestMgr(WorldQuestMgr const&) = delete;
    WorldQuestMgr(WorldQuestMgr&&) = delete;
    WorldQuestMgr& operator=(WorldQuestMgr const&) = delete;
    WorldQuestMgr& operator=(WorldQuestMgr&&) = delete;

    static WorldQuestMgr* instance();

    // after the quests, their starters, the world states and the quest reset times
    void LoadFromDB();
    void Update();

    // true for a quest that is not managed
    bool IsAvailable(uint32 questId) const;
    // the quest was accepted before its current activation, or is not active
    bool IsExpired(uint32 questId, time_t acceptTime) const;
    // start of the current activation, 0 for a quest that is not active or not managed
    time_t GetActivationTime(uint32 questId) const;

    void FillUpdate(Player const* player, WorldPackets::Quest::WorldQuestUpdateResponse& response) const;

private:
    WorldQuestMgr() = default;
    ~WorldQuestMgr() = default;

    struct Schedule
    {
        uint32 Duration = 0;
        uint32 DownTime = 0;
    };

    struct Variable
    {
        std::map<int32 /*value*/, std::vector<uint32>> Quests;
        std::map<int32 /*value*/, Schedule> Schedules;
        int32 IdleValue = 0;                    // a value no quest has
        Optional<int32> ActiveValue;
        time_t StartTime = 0;
        time_t EndTime = 0;
    };

    static time_t GetEndTime(time_t startTime, uint32 duration);
    void Advance(int32 variableId, Variable& variable, time_t now);
    void ApplyChanges(std::vector<int32> const& changedVariables, std::vector<uint32> const& endedQuests) const;
    Variable const* GetVariable(uint32 questId) const;

    std::map<int32 /*variableId*/, Variable> _variables;
    std::unordered_map<uint32 /*questId*/, std::pair<int32 /*variableId*/, int32 /*value*/>> _quests;
};

#define sWorldQuestMgr WorldQuestMgr::instance()

#endif // TRINITYCORE_WORLD_QUEST_MGR_H
