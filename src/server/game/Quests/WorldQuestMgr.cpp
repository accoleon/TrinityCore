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


#include "WorldQuestMgr.h"
#include "Containers.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Log.h"
#include "MapUtils.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include "WorldStateMgr.h"
#include <fmt/ranges.h>
#include <algorithm>
#include <set>
#include <unordered_set>

namespace
{
std::unordered_set<uint32> GetStartableQuests()
{
    std::unordered_set<uint32> quests;
    for (auto const& [entry, questId] : *sObjectMgr->GetCreatureQuestRelationMapHACK())
        quests.insert(questId);
    for (auto const& [entry, questId] : *sObjectMgr->GetGOQuestRelationMapHACK())
        quests.insert(questId);
    if (QueryResult result = WorldDatabase.Query("SELECT DISTINCT QuestId FROM areatrigger_task_quest"))
        do
            quests.insert(result->Fetch()[0].GetUInt32());
        while (result->NextRow());
    return quests;
}

// the character's part of an ended activation: the quest leaves the log and can be done again
void ResetQuest(Player* player, uint32 questId)
{
    if (player->IsQuestRewarded(questId))
        player->RemoveRewardedQuest(questId);

    if (player->FindQuestSlot(questId) >= MAX_QUEST_LOG_SIZE)
        return;

    player->RemoveActiveQuest(questId);
    player->AbandonQuest(questId);
    player->DespawnPersonalSummonsForQuest(questId);

    if (sObjectMgr->GetQuestTemplate(questId)->GetLimitTime())
        player->RemoveTimedQuest(questId);

    player->SendDirectMessage(WorldPackets::Quest::QuestForceRemoved(questId).Write());
    TC_LOG_INFO("server.worldquest", "World quest {} ended and left the log of {} ({})", questId, player->GetName(), player->GetGUID().ToString());
}
}

WorldQuestMgr* WorldQuestMgr::instance()
{
    static WorldQuestMgr instance;
    return &instance;
}

time_t WorldQuestMgr::GetEndTime(time_t startTime, uint32 duration)
{
    // whole weeks end at the weekly reset
    if (duration % WEEK == 0)
    {
        time_t end = sWorld->GetNextWeeklyQuestsResetTime();
        while (end - WEEK > startTime)
            end -= WEEK;
        return end + duration - WEEK;
    }
    return startTime + duration;
}

void WorldQuestMgr::LoadFromDB()
{
    uint32 const oldMSTime = getMSTime();

    std::map<std::pair<uint32 /*questInfoId*/, int32 /*variableId*/>, Schedule> schedules;
    if (QueryResult result = WorldDatabase.Query("SELECT QuestInfoId, VariableId, Duration, DownTime FROM world_quest_duration"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 const questInfoId = fields[0].GetUInt32();
            int32 const variableId = fields[1].GetInt32();
            Schedule const schedule = { .Duration = fields[2].GetUInt32(), .DownTime = fields[3].GetUInt32() };
            if (!schedule.Duration)
            {
                TC_LOG_ERROR("sql.sql", "Table `world_quest_duration` has a row (QuestInfoId {}, VariableId {}) without a duration, ignored", questInfoId, variableId);
                continue;
            }
            schedules[{ questInfoId, variableId }] = schedule;
        } while (result->NextRow());
    }

    std::map<int32, std::set<int32>> usedValues;
    if (QueryResult result = WorldDatabase.Query("SELECT QuestId, VariableId, Value FROM world_quest"))
    {
        std::unordered_set<uint32> const startable = GetStartableQuests();
        do
        {
            Field* fields = result->Fetch();
            uint32 const questId = fields[0].GetUInt32();
            int32 const variableId = fields[1].GetInt32();
            int32 const value = fields[2].GetInt32();

            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            if (!quest)
            {
                TC_LOG_ERROR("sql.sql", "Table `world_quest` has a quest {} that does not exist, ignored", questId);
                continue;
            }

            usedValues[variableId].insert(value);
            if (!startable.contains(questId))
                continue;

            Schedule const* schedule = Trinity::Containers::MapGetValuePtr(schedules, { 0u, variableId });
            if (!schedule)
                schedule = Trinity::Containers::MapGetValuePtr(schedules, { uint32(quest->GetQuestInfoID()), 0 });
            if (!schedule)
                continue;

            Variable& variable = _variables[variableId];
            variable.Quests[value].push_back(questId);
            variable.Schedules[value] = *schedule;
            _quests[questId] = { variableId, value };
        } while (result->NextRow());
    }

    for (auto& [variableId, variable] : _variables)
        while (usedValues[variableId].contains(variable.IdleValue))
            ++variable.IdleValue;

    std::vector<int32> changedVariables;
    std::vector<uint32> endedQuests;
    if (QueryResult result = CharacterDatabase.Query("SELECT variableId, value, startTime, endTime FROM world_quest_variable"))
    {
        do
        {
            Field* fields = result->Fetch();
            int32 const variableId = fields[0].GetInt32();
            Variable* variable = Trinity::Containers::MapGetValuePtr(_variables, variableId);
            if (!variable)
                continue;

            variable->StartTime = time_t(fields[2].GetInt64());
            variable->EndTime = time_t(fields[3].GetInt64());
            if (fields[1].IsNull())
                continue;

            int32 const value = fields[1].GetInt32();
            Schedule const* schedule = Trinity::Containers::MapGetValuePtr(variable->Schedules, value);
            if (!schedule)
            {
                variable->EndTime = 0;              // its quests are gone from the data
                continue;
            }

            variable->ActiveValue = value;
            if (time_t const endTime = GetEndTime(variable->StartTime, schedule->Duration); endTime < variable->EndTime)
            {
                variable->EndTime = endTime;        // the duration was shortened
                changedVariables.push_back(variableId);
            }
        } while (result->NextRow());
    }

    // a variable met for the first time: its quests may have been done while they were always available
    for (auto const& [variableId, variable] : _variables)
        if (!variable.StartTime)
            for (auto const& [value, quests] : variable.Quests)
                endedQuests.insert(endedQuests.end(), quests.begin(), quests.end());

    time_t const now = GameTime::GetGameTime();
    for (auto& [variableId, variable] : _variables)
    {
        if (variable.EndTime <= now)
        {
            if (variable.ActiveValue)
            {
                std::vector<uint32> const& quests = variable.Quests[*variable.ActiveValue];
                endedQuests.insert(endedQuests.end(), quests.begin(), quests.end());
            }
            Advance(variableId, variable, now);
            changedVariables.push_back(variableId);
        }
        WorldStateMgr::SetValue(variableId, variable.ActiveValue.value_or(variable.IdleValue), false, nullptr);
    }
    ApplyChanges(changedVariables, endedQuests);

    TC_LOG_INFO("server.loading", ">> Loaded {} world quests of {} world states, {} changed, in {} ms", _quests.size(), _variables.size(),
        changedVariables.size(), GetMSTimeDiffToNow(oldMSTime));
}

void WorldQuestMgr::Update()
{
    time_t const now = GameTime::GetGameTime();
    std::vector<int32> changedVariables;
    std::vector<uint32> endedQuests;
    for (auto& [variableId, variable] : _variables)
    {
        if (variable.EndTime > now)
            continue;

        if (variable.ActiveValue)
        {
            std::vector<uint32> const& quests = variable.Quests[*variable.ActiveValue];
            endedQuests.insert(endedQuests.end(), quests.begin(), quests.end());
        }
        Advance(variableId, variable, now);
        WorldStateMgr::SetValue(variableId, variable.ActiveValue.value_or(variable.IdleValue), false, nullptr);
        changedVariables.push_back(variableId);
    }

    if (changedVariables.empty())
        return;

    ApplyChanges(changedVariables, endedQuests);

    for (auto const& [accountId, session] : sWorld->GetAllSessions())
    {
        Player* player = session->GetPlayer();
        if (!player)
            continue;

        for (uint32 questId : endedQuests)
            ResetQuest(player, questId);

        WorldPackets::Quest::WorldQuestUpdateResponse response;
        FillUpdate(player, response);
        player->SendDirectMessage(response.Write());
    }
}

void WorldQuestMgr::Advance(int32 variableId, Variable& variable, time_t now)
{
    variable.StartTime = now;
    if (variable.ActiveValue)
        if (uint32 const downTime = variable.Schedules[*variable.ActiveValue].DownTime)
        {
            TC_LOG_INFO("server.worldquest", "World quest variable {}: value {} ended, none active for {} s", variableId, *variable.ActiveValue, downTime);
            variable.ActiveValue.reset();
            variable.EndTime = now + downTime;
            return;
        }

    std::vector<int32> candidates;
    for (auto const& [value, quests] : variable.Quests)
        if (value != variable.ActiveValue || variable.Quests.size() == 1)
            candidates.push_back(value);

    int32 const value = Trinity::Containers::SelectRandomContainerElement(candidates);
    variable.ActiveValue = value;
    variable.EndTime = GetEndTime(now, variable.Schedules[value].Duration);
    TC_LOG_INFO("server.worldquest", "World quest variable {}: value {} active for {} s (quests {})", variableId, value, variable.EndTime - now,
        fmt::join(variable.Quests[value], ", "));
}

void WorldQuestMgr::ApplyChanges(std::vector<int32> const& changedVariables, std::vector<uint32> const& endedQuests) const
{
    if (changedVariables.empty() && endedQuests.empty())
        return;

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    for (int32 variableId : changedVariables)
    {
        Variable const& variable = _variables.at(variableId);
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_WORLD_QUEST_VARIABLE);
        stmt->setInt32(0, variableId);
        if (variable.ActiveValue)
            stmt->setInt32(1, *variable.ActiveValue);
        else
            stmt->setNull(1);
        stmt->setInt64(2, variable.StartTime);
        stmt->setInt64(3, variable.EndTime);
        trans->Append(stmt);
    }

    if (!endedQuests.empty())
    {
        std::string const quests = Trinity::StringFormat("{}", fmt::join(endedQuests, ","));
        trans->PAppend("DELETE FROM character_queststatus_rewarded WHERE quest IN ({})", quests);
        trans->PAppend("DELETE FROM character_task_quest_objectives WHERE quest IN ({})", quests);
    }
    CharacterDatabase.CommitTransaction(trans);
}

WorldQuestMgr::Variable const* WorldQuestMgr::GetVariable(uint32 questId) const
{
    auto itr = _quests.find(questId);
    return itr != _quests.end() ? &_variables.at(itr->second.first) : nullptr;
}

bool WorldQuestMgr::IsAvailable(uint32 questId) const
{
    return !GetVariable(questId) || GetActivationTime(questId);
}

bool WorldQuestMgr::IsExpired(uint32 questId, time_t acceptTime) const
{
    return GetVariable(questId) && (!GetActivationTime(questId) || acceptTime < GetActivationTime(questId));
}

time_t WorldQuestMgr::GetActivationTime(uint32 questId) const
{
    auto itr = _quests.find(questId);
    if (itr == _quests.end())
        return 0;

    Variable const& variable = _variables.at(itr->second.first);
    return variable.ActiveValue == itr->second.second ? variable.StartTime : 0;
}

void WorldQuestMgr::FillUpdate(Player const* player, WorldPackets::Quest::WorldQuestUpdateResponse& response) const
{
    for (auto const& [variableId, variable] : _variables)
        if (variable.ActiveValue)
            for (uint32 questId : variable.Quests.at(*variable.ActiveValue))
                if (!player->IsQuestRewarded(questId))
                    response.WorldQuestUpdates.emplace_back(variable.StartTime, questId, uint32(variable.EndTime - variable.StartTime),
                        variableId, *variable.ActiveValue);
}
