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

#include "WorldSession.h"
#include "ChallengeModeRun.h"
#include "CharacterDatabase.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceLockMgr.h"
#include "InstanceScript.h"
#include "Item.h"
#include "ItemDefines.h"
#include "Log.h"
#include "Map.h"
#include "MythicPlusMgr.h"
#include "MythicPlusPackets.h"
#include "Player.h"
#include "QueryHolder.h"
#include <unordered_map>

void WorldSession::HandleRequestMythicPlusSeasonData(WorldPackets::MythicPlus::RequestMythicPlusSeasonData& /*requestMythicPlusSeasonData*/)
{
    WorldPackets::MythicPlus::MythicPlusSeasonData seasonData;
    seasonData.IsMythicPlusActive = sMythicPlusMgr->IsActive();
    SendPacket(seasonData.Write());
}

void WorldSession::HandleRequestMythicPlusAffixes(WorldPackets::MythicPlus::RequestMythicPlusAffixes& /*requestMythicPlusAffixes*/)
{
    WorldPackets::MythicPlus::MythicPlusCurrentAffixes currentAffixes;
    if (sMythicPlusMgr->IsActive())
        for (int32 affixId : sMythicPlusMgr->GetWeeklyAffixes())
            if (affixId)
                currentAffixes.Affixes.push_back({ .KeystoneAffixID = affixId, .RequiredSeason = 0 });

    SendPacket(currentAffixes.Write());
}

void WorldSession::HandleMythicPlusRequestMapStats(WorldPackets::MythicPlus::MythicPlusRequestMapStats& /*mythicPlusRequestMapStats*/)
{
    SendMythicPlusAllMapStats();
}

// The client takes C_MythicPlus.GetCurrentSeason() and GetCurrentSeasonValues() from this packet's Season and Subseason.
void WorldSession::SendMythicPlusAllMapStats()
{
    int32 season = sMythicPlusMgr->GetSeasonNumber();
    int32 subseason = sMythicPlusMgr->IsActive() ? sDB2Manager.GetActiveMythicPlusMilestoneSeason() : 0;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_MYTHIC_PLUS_RUNS_BY_SEASON);
    stmt->setUInt64(0, GetPlayer()->GetGUID().GetCounter());
    stmt->setInt32(1, season);

    GetQueryProcessor().AddCallback(CharacterDatabase.AsyncQuery(stmt).WithPreparedCallback([this, season, subseason](PreparedQueryResult result)
    {
        if (!GetPlayer())
            return;

        WorldPackets::MythicPlus::MythicPlusAllMapStats allMapStats;
        allMapStats.Season = season;
        allMapStats.Subseason = subseason;

        // the season best per map: the highest level finished in time, and the highest level overall when it is not in time
        std::unordered_map<int32, WorldPackets::MythicPlus::MythicPlusRun> bestInTime;
        std::unordered_map<int32, WorldPackets::MythicPlus::MythicPlusRun> bestOverTime;
        auto isBetter = [](WorldPackets::MythicPlus::MythicPlusRun const& candidate, WorldPackets::MythicPlus::MythicPlusRun const& current)
        {
            return candidate.Level > current.Level || (candidate.Level == current.Level && candidate.DurationMs < current.DurationMs);
        };

        if (result)
        {
            do
            {
                //          0                   1      2           3          4               5
                // SELECT mapChallengeModeId, level, durationMs, startTime, completionTime, completedInTime,
                //          6       7       8       9       10        11
                //        affix1, affix2, affix3, affix4, runScore, season
                Field* fields = result->Fetch();
                WorldPackets::MythicPlus::MythicPlusRun run;
                run.MapChallengeModeID = fields[0].GetInt32();
                run.Level = fields[1].GetUInt32();
                run.DurationMs = fields[2].GetInt32();
                run.StartDate = fields[3].GetInt64();
                run.CompletionDate = fields[4].GetInt64();
                run.Completed = fields[5].GetUInt8() != 0;
                for (std::size_t i = 0; i < MAX_KEYSTONE_AFFIXES; ++i)
                    run.KeystoneAffixIDs[i] = fields[6 + i].GetInt32();
                run.RunScore = sMythicPlusMgr->GetStoredRunScore(run.MapChallengeModeID, run.Level, run.DurationMs, fields[10].GetFloat());
                run.Season = fields[11].GetInt32();

                auto& best = run.Completed ? bestInTime : bestOverTime;
                auto itr = best.find(run.MapChallengeModeID);
                if (itr == best.end() || isBetter(run, itr->second))
                    best[run.MapChallengeModeID] = run;
            } while (result->NextRow());
        }

        for (auto const& [mapChallengeModeId, run] : bestInTime)
            allMapStats.Runs.push_back(run);

        for (auto const& [mapChallengeModeId, run] : bestOverTime)
        {
            auto inTime = bestInTime.find(mapChallengeModeId);
            if (inTime == bestInTime.end() || run.Level > inTime->second.Level)
                allMapStats.Runs.push_back(run);
        }

        SendPacket(allMapStats.Write());
    }));
}

void WorldSession::HandleChallengeModeRequestLeaders(WorldPackets::MythicPlus::ChallengeModeRequestLeaders& challengeModeRequestLeaders)
{
    WorldPackets::MythicPlus::ChallengeModeRequestLeadersResult result;
    result.MapID = challengeModeRequestLeaders.MapID;
    result.ChallengeID = challengeModeRequestLeaders.ChallengeID;
    result.LastGuildUpdate = GameTime::GetGameTime();
    result.LastRealmUpdate = GameTime::GetGameTime();
    SendPacket(result.Write());
}

void WorldSession::HandleStartChallengeMode(WorldPackets::MythicPlus::StartChallengeMode& startChallengeMode)
{
    Player* player = GetPlayer();
    TC_LOG_INFO("server.mythicplus", "CMSG_START_CHALLENGE_MODE from {}: bag {} slot {} gameobject {}", player->GetName(),
        startChallengeMode.Bag, startChallengeMode.Slot, startChallengeMode.GameObjectGUID.ToString());

    auto refuse = [&](std::string const& reason)
    {
        TC_LOG_INFO("server.mythicplus", "Mythic+: {} cannot start a keystone: {}", player->GetName(), reason);
        ChatHandler(this).SendSysMessage(reason);
    };

    if (!sMythicPlusMgr->IsActive())
        return refuse("Mythic+ is not active.");

    if (!player->GetGameObjectIfCanInteractWith(startChallengeMode.GameObjectGUID, GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE))
        return refuse("You are not at a Font of Power.");

    InstanceMap* map = player->GetMap()->ToInstanceMap();
    if (!map || !map->IsDungeon())
        return refuse("A keystone starts only inside a dungeon.");

    if (map->GetChallengeModeRun())
        return refuse("A keystone was already started in this instance.");

    if (map->GetDifficultyID() != DIFFICULTY_MYTHIC)
        return refuse("The dungeon must be on Mythic difficulty.");

    Item* keystone = nullptr;
    if (startChallengeMode.Slot >= 0 && startChallengeMode.Slot < 256)
        keystone = player->GetItemByPos(startChallengeMode.Bag, uint8(startChallengeMode.Slot));
    if (!keystone || keystone->GetEntry() != MYTHIC_KEYSTONE_ITEM_ID)
        return refuse(Trinity::StringFormat("No Mythic Keystone in bag {} slot {}.", startChallengeMode.Bag, startChallengeMode.Slot));

    if (keystone->GetOwnerGUID() != player->GetGUID())
        return refuse("That keystone is not yours.");

    MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID));
    if (!challengeMode || uint32(challengeMode->MapID) != map->GetId())
        return refuse("This keystone is for another dungeon.");

    uint32 level = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL);
    if (level < 2)
        return refuse("This keystone has no level.");

    if (InstanceScript const* instanceScript = map->GetInstanceScript())
        for (uint32 i = 0; i < instanceScript->GetEncounterCount(); ++i)
            if (instanceScript->GetBossState(i) == DONE)
                return refuse("A boss of this instance is already defeated; reset the dungeon first.");

    if (InstanceLock const* instanceLock = map->GetInstanceLock())
        if (instanceLock->GetData()->CompletedEncountersMask)
            return refuse("A boss of this instance is already defeated; reset the dungeon first.");

    if (Group const* group = player->GetGroup())
    {
        if (group->GetMembersCount() > 5)
            return refuse("A keystone party has at most 5 members.");

        for (GroupReference const& itr : group->GetMembers())
        {
            Player const* member = itr.GetSource();
            if (!member->IsInWorld() || member->GetMap() != map)
                return refuse(Trinity::StringFormat("{} is not in the instance.", member->GetName()));
        }
    }

    KeystoneAffixes affixes = { };
    affixes[0] = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_1);
    affixes[1] = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_2);
    affixes[2] = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_3);
    affixes[3] = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_4);

    map->StartChallengeMode(std::make_unique<ChallengeModeRun>(map, challengeMode, level, affixes, player->GetGUID(), keystone->GetGUID()));
}

void WorldSession::HandleResetChallengeMode(WorldPackets::MythicPlus::ResetChallengeMode& /*resetChallengeMode*/)
{
    Player* player = GetPlayer();
    InstanceMap* map = player->GetMap()->ToInstanceMap();
    ChallengeModeRun* run = map ? map->GetChallengeModeRun() : nullptr;
    TC_LOG_INFO("server.mythicplus", "CMSG_RESET_CHALLENGE_MODE from {}: {}", player->GetName(), run ? run->GetDebugInfo() : std::string("no keystone run"));
    if (!run || !run->IsActive())
        return;

    Group const* group = player->GetGroup();
    if (player->GetGUID() != run->GetKeystoneOwner() && !(group && group->IsLeader(player->GetGUID())))
        return;

    run->Abandon(player);
}
