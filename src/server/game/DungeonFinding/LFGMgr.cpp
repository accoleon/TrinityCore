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

#include "LFGMgr.h"
#include "BotLfgMgr.h"
#include "BotPoolMgr.h"
#include "Config.h"
#include "Conditions/ConditionMgr.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "GameEventMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceLockMgr.h"
#include "LFGGroupData.h"
#include "LFGPlayerData.h"
#include "LFGQueue.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "RBAC.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "World.h"
#include "WorldSession.h"
#include <array>
#include <atomic>
#include <sstream>

namespace lfg
{

namespace
{
    // How often a player's roles were set or dropped; from 1 on, so an empty answer of `GetRoles` matches none.
    std::atomic<uint32> PlayerRoleChanges{ 1 };
}

namespace
{
// The last boss of the one Encounter Journal instance on a dungeon map: the journal encounter with the highest
// OrderIndex, as its DungeonEncounter. 0 when no journal instance, or more than one, sits on the map.
uint32 GetLastJournalDungeonEncounter(uint32 mapId)
{
    JournalInstanceEntry const* mapJournalInstance = nullptr;
    for (JournalInstanceEntry const* journalInstance : sJournalInstanceStore)
    {
        if (journalInstance->MapID != mapId)
            continue;

        if (mapJournalInstance)
            return 0;

        mapJournalInstance = journalInstance;
    }

    if (!mapJournalInstance)
        return 0;

    JournalEncounterEntry const* lastJournalEncounter = nullptr;
    for (JournalEncounterEntry const* journalEncounter : sJournalEncounterStore)
    {
        if (journalEncounter->JournalInstanceID != mapJournalInstance->ID || !journalEncounter->DungeonEncounterID)
            continue;

        DungeonEncounterEntry const* dungeonEncounter = sDungeonEncounterStore.LookupEntry(journalEncounter->DungeonEncounterID);
        if (!dungeonEncounter || dungeonEncounter->MapID != mapId)
            continue;

        if (!lastJournalEncounter || journalEncounter->OrderIndex > lastJournalEncounter->OrderIndex)
            lastJournalEncounter = journalEncounter;
    }

    return lastJournalEncounter ? lastJournalEncounter->DungeonEncounterID : 0;
}
}

LFGDungeonData::LFGDungeonData() : id(0), name(), map(0), type(0), expansion(0), group(0), contentTuningId(0),
    difficulty(DIFFICULTY_NONE), seasonal(false), x(0.0f), y(0.0f), z(0.0f), o(0.0f), requiredItemLevel(0), minGear(0),
    requiredPlayerConditionId(0), finalDungeonEncounterId(0),
    tanksNeeded(LFG_TANKS_NEEDED), healersNeeded(LFG_HEALERS_NEEDED), dpsNeeded(LFG_DPS_NEEDED), raid(false)
{
}

LFGDungeonData::LFGDungeonData(LFGDungeonsEntry const* dbc) : id(dbc->ID), name(dbc->Name[sWorld->GetDefaultDbcLocale()]), map(dbc->MapID),
    type(uint8(dbc->TypeID)), expansion(uint8(dbc->ExpansionLevel)), group(uint8(dbc->GroupID)),
    contentTuningId(uint32(dbc->ContentTuningID)), difficulty(Difficulty(dbc->DifficultyID)),
    seasonal((dbc->Flags[0] & LFG_FLAG_SEASONAL) != 0), x(0.0f), y(0.0f), z(0.0f), o(0.0f),
    requiredItemLevel(0), minGear(uint16(std::max(dbc->MinGear, 0.0f))), requiredPlayerConditionId(0),
    finalDungeonEncounterId(0), tanksNeeded(LFG_TANKS_NEEDED), healersNeeded(LFG_HEALERS_NEEDED), dpsNeeded(LFG_DPS_NEEDED), raid(false)
{
    // The composition is the row's own: a raid finder wing asks for 2/5/18 (Arcing Aqueducts), a
    // 5-player dungeon for 1/1/3. A row with no counts (some random and legacy entries) keeps 1/1/3.
    if (dbc->CountTank + dbc->CountHealer + dbc->CountDamage > 0)
    {
        tanksNeeded = dbc->CountTank;
        healersNeeded = dbc->CountHealer;
        dpsNeeded = dbc->CountDamage;
    }

    // The row's PlayerCondition is applied to the current expansion's rows only. Older rows' conditions read
    // world states this server does not set (a raid finder wing's release, a Timewalking week, a dungeon's
    // availability), so evaluating them would lock content that is open.
    if (dbc->ExpansionLevel == sWorld->getIntConfig(CONFIG_EXPANSION))
        requiredPlayerConditionId = dbc->RequiredPlayerConditionId;

    MapEntry const* mapEntry = dbc->MapID >= 0 ? sMapStore.LookupEntry(uint32(dbc->MapID)) : nullptr;
    raid = dbc->Subtype == 2 || (mapEntry && mapEntry->IsRaid());

    if (JournalEncounterEntry const* journalEncounter = sJournalEncounterStore.LookupEntry(dbc->FinalEncounterID))
        finalDungeonEncounterId = journalEncounter->DungeonEncounterID;
    else if (!dbc->FinalEncounterID && !dbc->ScenarioID && !seasonal && !raid && mapEntry)
    {
        // A 5-player dungeon row without a FinalEncounterID (every Midnight dungeon, The Stonevault) never finishes
        // on a kill: its final encounter is the last boss in the dungeon's Encounter Journal instead. A seasonal row
        // (a holiday boss on a dungeon's map) is left out: its boss is not the map's journal's last.
        finalDungeonEncounterId = GetLastJournalDungeonEncounter(mapEntry->ID);
        if (finalDungeonEncounterId)
            TC_LOG_DEBUG("lfg", "LFGDungeons {} ({}) has no FinalEncounterID: its final encounter is the journal's last boss, DungeonEncounter {}",
                id, name, finalDungeonEncounterId);
    }
}

LFGMgr::LFGMgr() : m_QueueTimer(0), m_lfgProposalId(1),
    m_options(sWorld->getIntConfig(CONFIG_LFG_OPTIONSMASK))
{
}

LFGMgr::~LFGMgr()
{
    for (LfgRewardContainer::iterator itr = RewardMapStore.begin(); itr != RewardMapStore.end(); ++itr)
        delete itr->second;
}

void LFGMgr::_LoadFromDB(Field* fields, ObjectGuid guid)
{
    if (!fields)
        return;

    if (!guid.IsParty())
        return;

    SetLeader(guid, ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64()));

    uint32 dungeon = fields[19].GetUInt32();
    uint8 state = fields[20].GetUInt8();

    if (!dungeon || !state)
        return;

    SetDungeon(guid, dungeon);

    switch (state)
    {
        case LFG_STATE_DUNGEON:
        case LFG_STATE_FINISHED_DUNGEON:
            SetState(guid, (LfgState)state);
            break;
        default:
            break;
    }
}

void LFGMgr::_SaveToDB(ObjectGuid guid, uint32 db_guid)
{
    if (!guid.IsParty())
        return;

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_LFG_DATA);
    stmt->setUInt32(0, db_guid);
    trans->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_LFG_DATA);
    stmt->setUInt32(0, db_guid);
    stmt->setUInt32(1, GetDungeon(guid));
    stmt->setUInt32(2, GetState(guid));
    trans->Append(stmt);

    CharacterDatabase.CommitTransaction(trans);
}

/// Load rewards for completing dungeons
void LFGMgr::LoadRewards()
{
    uint32 oldMSTime = getMSTime();

    for (LfgRewardContainer::iterator itr = RewardMapStore.begin(); itr != RewardMapStore.end(); ++itr)
        delete itr->second;
    RewardMapStore.clear();

    // ORDER BY is very important for GetRandomDungeonReward!
    QueryResult result = WorldDatabase.Query("SELECT dungeonId, maxLevel, firstQuestId, otherQuestId FROM lfg_dungeon_rewards ORDER BY dungeonId, maxLevel ASC");

    if (!result)
    {
        TC_LOG_INFO("server.loading", ">> Loaded 0 lfg dungeon rewards. DB table `lfg_dungeon_rewards` is empty!");
        return;
    }

    uint32 count = 0;

    Field* fields = nullptr;
    do
    {
        fields = result->Fetch();
        uint32 dungeonId = fields[0].GetUInt32();
        uint32 maxLevel = fields[1].GetUInt8();
        uint32 firstQuestId = fields[2].GetUInt32();
        uint32 otherQuestId = fields[3].GetUInt32();

        if (!GetLFGDungeonEntry(dungeonId))
        {
            TC_LOG_ERROR("sql.sql", "Dungeon {} specified in table `lfg_dungeon_rewards` does not exist!", dungeonId);
            continue;
        }

        if (!maxLevel || maxLevel > sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
        {
            TC_LOG_ERROR("sql.sql", "Level {} specified for dungeon {} in table `lfg_dungeon_rewards` can never be reached!", maxLevel, dungeonId);
            maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
        }

        if (!firstQuestId || !sObjectMgr->GetQuestTemplate(firstQuestId))
        {
            TC_LOG_ERROR("sql.sql", "First quest {} specified for dungeon {} in table `lfg_dungeon_rewards` does not exist!", firstQuestId, dungeonId);
            continue;
        }

        if (otherQuestId && !sObjectMgr->GetQuestTemplate(otherQuestId))
        {
            TC_LOG_ERROR("sql.sql", "Other quest {} specified for dungeon {} in table `lfg_dungeon_rewards` does not exist!", otherQuestId, dungeonId);
            otherQuestId = 0;
        }

        RewardMapStore.insert(LfgRewardContainer::value_type(dungeonId, new LfgReward(maxLevel, firstQuestId, otherQuestId)));
        ++count;
    }
    while (result->NextRow());

    TC_LOG_INFO("server.loading", ">> Loaded {} lfg dungeon rewards in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
}

LFGDungeonData const* LFGMgr::GetLFGDungeon(uint32 id)
{
    LFGDungeonContainer::const_iterator itr = LfgDungeonStore.find(id);
    if (itr != LfgDungeonStore.end())
        return &(itr->second);

    return nullptr;
}

void LFGMgr::LoadLFGDungeons()
{
    uint32 oldMSTime = getMSTime();

    LfgDungeonStore.clear();

    // Initialize Dungeon map with data from dbcs
    for (uint32 i = 0; i < sLFGDungeonsStore.GetNumRows(); ++i)
    {
        LFGDungeonsEntry const* dungeon = sLFGDungeonsStore.LookupEntry(i);
        if (!dungeon)
            continue;

        if (dungeon->TypeID != LFG_TYPE_RANDOM && !sDB2Manager.GetMapDifficultyData(dungeon->MapID, Difficulty(dungeon->DifficultyID)))
            continue;

        switch (dungeon->TypeID)
        {
            case LFG_TYPE_DUNGEON:
            case LFG_TYPE_HEROIC:
            case LFG_TYPE_RAID:
            case LFG_TYPE_RANDOM:
                LfgDungeonStore[dungeon->ID] = LFGDungeonData(dungeon);
                break;
        }
    }

    // The encounter that finishes a dungeon where LFGDungeons.FinalEncounterID names another one (a raid finder wing
    // whose row names its first boss): `lfg_dungeon_final_encounter` holds the DungeonEncounter id.
    if (QueryResult finals = WorldDatabase.Query("SELECT dungeonId, dungeonEncounterId FROM lfg_dungeon_final_encounter"))
    {
        uint32 finalCount = 0;
        do
        {
            Field* fields = finals->Fetch();
            uint32 const dungeonId = fields[0].GetUInt32();
            uint32 const encounterId = fields[1].GetUInt32();
            LFGDungeonContainer::iterator dungeonItr = LfgDungeonStore.find(dungeonId);
            if (dungeonItr == LfgDungeonStore.end())
            {
                TC_LOG_ERROR("sql.sql", "table `lfg_dungeon_final_encounter` names dungeon {}, which is not a loaded LFGDungeons row", dungeonId);
                continue;
            }
            if (!sDungeonEncounterStore.LookupEntry(encounterId))
            {
                TC_LOG_ERROR("sql.sql", "table `lfg_dungeon_final_encounter`: dungeon {} names DungeonEncounter {}, which does not exist", dungeonId, encounterId);
                continue;
            }
            TC_LOG_DEBUG("lfg", "LFGDungeons {} ({}) finishes on DungeonEncounter {} (LFGDungeons.FinalEncounterID gives {})",
                dungeonId, dungeonItr->second.name, encounterId, dungeonItr->second.finalDungeonEncounterId);
            dungeonItr->second.finalDungeonEncounterId = encounterId;
            ++finalCount;
        } while (finals->NextRow());
        TC_LOG_INFO("server.loading", ">> Loaded {} lfg dungeon final encounters", finalCount);
    }

    // Fill teleport locations from DB
    QueryResult result = WorldDatabase.Query("SELECT dungeonId, position_x, position_y, position_z, orientation, requiredItemLevel FROM lfg_dungeon_template");
    if (!result)
    {
        TC_LOG_INFO("server.loading", ">> Loaded 0 lfg dungeon templates. DB table `lfg_dungeon_template` is empty!");
        return;
    }

    uint32 count = 0;
    uint32 rejected = 0;

    do
    {
        Field* fields = result->Fetch();
        uint32 dungeonId = fields[0].GetUInt32();
        LFGDungeonContainer::iterator dungeonItr = LfgDungeonStore.find(dungeonId);
        if (dungeonItr == LfgDungeonStore.end())
        {
            TC_LOG_ERROR("sql.sql", "table `lfg_dungeon_template` contains coordinates for wrong dungeon {}", dungeonId);
            continue;
        }

        LFGDungeonData& data    = dungeonItr->second;

        // requiredItemLevel is not part of the teleport target - it gates the join - so it is taken
        // from the row even when the target below is rejected.
        data.requiredItemLevel  = fields[5].GetUInt16();

        float x = fields[1].GetFloat();
        float y = fields[2].GetFloat();
        float z = fields[3].GetFloat();
        float o = fields[4].GetFloat();

        // `LFGMgr::TeleportPlayer` hands this target to `Player::TeleportTo`, which refuses a map
        // that is not in Map.db2 and coordinates outside the core's own `+-MAP_HALFSIZE` bound
        // (`Trinity::IsValidMapCoord`); a refused teleport costs the member its dungeon run
        //. Both are properties of *this row*, so name them here, at load, and drop
        // the target: the dungeon keeps the areatrigger fallback below instead of a target that
        // would refuse every teleport. An all-zero row is not an error - that is this table's own
        // "no coordinates" sentinel, and the fallback is written on it.
        if (data.map != uint32(-1) && !sMapStore.LookupEntry(data.map))
        {
            TC_LOG_ERROR("sql.sql", "table `lfg_dungeon_template`: dungeon {} ({}) is on map {}, which is not in Map.db2; "
                "its teleport target ({}, {}, {}, {}) is ignored.", dungeonId, data.name, data.map, x, y, z, o);
            ++rejected;
            continue;
        }

        if (!Trinity::IsValidMapCoord(x, y, z, o))
        {
            TC_LOG_ERROR("sql.sql", "table `lfg_dungeon_template`: dungeon {} ({}) has a teleport target outside the map "
                "bounds on map {} ({}, {}, {}, {} is not within +/-{}); the target is ignored.",
                dungeonId, data.name, data.map, x, y, z, o, MAP_HALFSIZE - 0.5f);
            ++rejected;
            continue;
        }

        data.x                  = x;
        data.y                  = y;
        data.z                  = z;
        data.o                  = o;

        ++count;
    }
    while (result->NextRow());

    TC_LOG_INFO("server.loading", ">> Loaded {} lfg dungeon templates in {} ms", count, GetMSTimeDiffToNow(oldMSTime));

    if (rejected)
        TC_LOG_ERROR("sql.sql", "table `lfg_dungeon_template`: {} of the {} row(s) naming a loaded dungeon had an unusable "
            "teleport target and were ignored; those dungeons fall back to their areatrigger, and one without an "
            "areatrigger is missing from the finder's pool.", rejected, count + rejected);

    CachedDungeonMapStore.clear();

    // Fill all other teleport coords from areatriggers
    for (LFGDungeonContainer::iterator itr = LfgDungeonStore.begin(); itr != LfgDungeonStore.end(); ++itr)
    {
        LFGDungeonData& dungeon = itr->second;

        // No teleport coords in database, load from areatriggers
        if (dungeon.type != LFG_TYPE_RANDOM && dungeon.x == 0.0f && dungeon.y == 0.0f && dungeon.z == 0.0f)
        {
            AreaTriggerTeleport const* at = sObjectMgr->GetMapEntranceTrigger(dungeon.map);
            if (!at)
            {
                // The finder has nowhere to teleport a run for this dungeon, so it must not be
                // selectable. Keep it in the "every dungeon" set - the one `GetLockedDungeons` reads,
                // which is what makes the client draw it locked and what filters a specific-dungeon
                // join out - but leave it out of its group's pool, so no random category expands to
                // it. (Left in the store but skipped for *every*
                // cached pool, a specific-dungeon join would pass the lock filter, form a group,
                // and be refused at the teleport - past the point the client can leave cleanly.)
                TC_LOG_ERROR("sql.sql", "Failed to load dungeon {} (Id: {}), cant find areatrigger for map {}; "
                    "it has no usable teleport target and is locked out of the finder's queue.", dungeon.name, dungeon.id, dungeon.map);
                CachedDungeonMapStore[0].insert(dungeon.id);
                continue;
            }

            dungeon.map = at->Loc.GetMapId();
            dungeon.x = at->Loc.GetPositionX();
            dungeon.y = at->Loc.GetPositionY();
            dungeon.z = at->Loc.GetPositionZ();
            dungeon.o = at->Loc.GetOrientation();
        }

        if (dungeon.type != LFG_TYPE_RANDOM)
            CachedDungeonMapStore[dungeon.group].insert(dungeon.id);
        CachedDungeonMapStore[0].insert(dungeon.id);
    }
}

LFGMgr* LFGMgr::instance()
{
    static LFGMgr instance;
    return &instance;
}

void LFGMgr::Update(uint32 diff)
{
    if (!isOptionEnabled(LFG_OPTION_ENABLE_DUNGEON_FINDER | LFG_OPTION_ENABLE_RAID_BROWSER))
        return;

    time_t currTime = GameTime::GetGameTime();

    // Remove obsolete role checks
    for (LfgRoleCheckContainer::iterator it = RoleChecksStore.begin(); it != RoleChecksStore.end();)
    {
        LfgRoleCheckContainer::iterator itRoleCheck = it++;
        LfgRoleCheck& roleCheck = itRoleCheck->second;
        if (currTime < roleCheck.cancelTime)
            continue;
        roleCheck.state = LFG_ROLECHECK_MISSING_ROLE;

        for (LfgRolesMap::const_iterator itRoles = roleCheck.roles.begin(); itRoles != roleCheck.roles.end(); ++itRoles)
        {
            ObjectGuid guid = itRoles->first;
            RestoreState(guid, "Remove Obsolete RoleCheck");
            SendLfgRoleCheckUpdate(guid, roleCheck);
            if (guid == roleCheck.leader)
                SendLfgJoinResult(guid, LfgJoinResultData(LFG_JOIN_ROLE_CHECK_FAILED, LFG_ROLECHECK_MISSING_ROLE));
        }

        RestoreState(itRoleCheck->first, "Remove Obsolete RoleCheck");
        RoleChecksStore.erase(itRoleCheck);
    }

    // Remove obsolete proposals
    for (LfgProposalContainer::iterator it = ProposalsStore.begin(); it != ProposalsStore.end();)
    {
        LfgProposalContainer::iterator itRemove = it++;
        if (itRemove->second.cancelTime < currTime)
            RemoveProposal(itRemove, LFG_UPDATETYPE_PROPOSAL_FAILED);
    }

    // Remove obsolete kicks
    for (LfgPlayerBootContainer::iterator it = BootsStore.begin(); it != BootsStore.end();)
    {
        LfgPlayerBootContainer::iterator itBoot = it++;
        LfgPlayerBoot& boot = itBoot->second;
        if (boot.cancelTime < currTime)
        {
            boot.inProgress = false;
            for (LfgAnswerContainer::const_iterator itVotes = boot.votes.begin(); itVotes != boot.votes.end(); ++itVotes)
            {
                ObjectGuid pguid = itVotes->first;
                if (pguid != boot.victim)
                    SendLfgBootProposalUpdate(pguid, boot);
            }
            SetVoteKick(itBoot->first, false);
            BootsStore.erase(itBoot);
        }
    }

    uint32 lastProposalId = m_lfgProposalId;
    // Check if a proposal can be formed with the new groups being added
    for (LfgQueueContainer::iterator it = QueuesStore.begin(); it != QueuesStore.end(); ++it)
        if (uint8 newProposals = it->second.FindGroups())
            TC_LOG_DEBUG("lfg.update", "Found {} new groups in queue {}", newProposals, it->first);

    if (lastProposalId != m_lfgProposalId)
    {
        for (LfgProposalContainer::const_iterator itProposal = ProposalsStore.upper_bound(lastProposalId); itProposal != ProposalsStore.end(); ++itProposal)
        {
            uint32 proposalId = itProposal->first;
            LfgProposal& proposal = ProposalsStore[proposalId];

            ObjectGuid guid;
            for (LfgProposalPlayerContainer::const_iterator itPlayers = proposal.players.begin(); itPlayers != proposal.players.end(); ++itPlayers)
            {
                guid = itPlayers->first;
                SetState(guid, LFG_STATE_PROPOSAL);
                ObjectGuid gguid = GetGroup(guid);
                if (!gguid.IsEmpty())
                {
                    SetState(gguid, LFG_STATE_PROPOSAL);
                    SendLfgUpdateStatus(guid, LfgUpdateData(LFG_UPDATETYPE_PROPOSAL_BEGIN, GetSelectedDungeons(guid)), true);
                }
                else
                    SendLfgUpdateStatus(guid, LfgUpdateData(LFG_UPDATETYPE_PROPOSAL_BEGIN, GetSelectedDungeons(guid)), false);
                SendLfgUpdateProposal(guid, proposal);

                // The instant the finder sends a proposal to a candidate: a
                // server-side bot has no socket to answer `CMSG_LFG_PROPOSAL_RESPONSE`
                // with, and this is the point the popup would reach a real client's
                // UI. The bot layer only *records* the sighting here and answers from
                // its own tick - never inline, the proposal table is mid-iteration.
                sBotLfgMgr->OnProposalReceived(guid, proposalId);
            }

            if (proposal.state == LFG_PROPOSAL_SUCCESS)
                UpdateProposal(proposalId, guid, true);
        }
    }

    // Update all players status queue info
    if (m_QueueTimer > LFG_QUEUEUPDATE_INTERVAL)
    {
        m_QueueTimer = 0;
        for (LfgQueueContainer::iterator it = QueuesStore.begin(); it != QueuesStore.end(); ++it)
            it->second.UpdateQueueTimers(it->first, currTime);
    }
    else
        m_QueueTimer += diff;
}

/**
    Adds the player/group to lfg queue. If player is in a group then it is the leader
    of the group tying to join the group. Join conditions are checked before adding
    to the new queue.

   @param[in]     player Player trying to join (or leader of group trying to join)
   @param[in]     roles Player selected roles
   @param[in]     dungeons Dungeons the player/group is applying for
*/
void LFGMgr::JoinLfg(Player* player, uint8 roles, LfgDungeonSet& dungeons, LfgJoinResultData* result)
{
    if (!player || !player->GetSession() || dungeons.empty())
        return;

    // Sanitize input roles
    roles &= PLAYER_ROLE_ANY;
    roles = FilterClassRoles(player, roles);

    // At least 1 role must be selected
    if (!(roles & (PLAYER_ROLE_TANK | PLAYER_ROLE_HEALER | PLAYER_ROLE_DAMAGE)))
        return;

    Group* grp = player->GetGroup();
    ObjectGuid guid = player->GetGUID();
    ObjectGuid gguid = grp ? grp->GetGUID() : guid;
    LfgJoinResultData joinData;
    GuidSet players;
    uint32 rDungeonId = 0;
    bool isContinue = grp && grp->isLFGGroup() && GetState(gguid) != LFG_STATE_FINISHED_DUNGEON;

    // Do not allow to change dungeon in the middle of a current dungeon
    if (isContinue)
    {
        dungeons.clear();
        dungeons.insert(GetDungeon(gguid));
    }

    // Already in queue?
    LfgState state = GetState(gguid);
    if (state == LFG_STATE_QUEUED)
    {
        LFGQueue& queue = GetQueue(gguid);
        queue.RemoveFromQueue(gguid);
    }

    // Check player or group member restrictions
    if (!player->GetSession()->HasPermission(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER))
        joinData.result = LFG_JOIN_NO_SLOTS;
    else if (player->InBattleground() || player->InArena() || player->InBattlegroundQueue())
        joinData.result = LFG_JOIN_CANT_USE_DUNGEONS;
    else if (player->HasAura(LFG_SPELL_DUNGEON_DESERTER))
        joinData.result = LFG_JOIN_DESERTER_PLAYER;
    else if (!isContinue && player->HasAura(LFG_SPELL_DUNGEON_COOLDOWN))
        joinData.result = LFG_JOIN_RANDOM_COOLDOWN_PLAYER;
    else if (dungeons.empty())
        joinData.result = LFG_JOIN_NO_SLOTS;
    else if (player->HasAura(9454)) // check Freeze debuff
        joinData.result = LFG_JOIN_NO_SLOTS;
    else if (grp)
    {
        // A raid finder wing takes a party up to its own size; every other entry stays at MAX_GROUP_SIZE.
        uint32 maxMembers = MAX_GROUP_SIZE;
        if (uint32 raidDungeonId = GetRaidFinderDungeon(dungeons))
            maxMembers = GetLFGDungeon(raidDungeonId)->GroupSize();

        if (grp->GetMembersCount() > maxMembers)
            joinData.result = LFG_JOIN_TOO_MANY_MEMBERS;
        else
        {
            uint8 memberCount = 0;
            for (GroupReference const& itr : grp->GetMembers())
            {
                Player* plrg = itr.GetSource();
                if (!plrg->GetSession()->HasPermission(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER))
                    joinData.result = LFG_JOIN_NO_LFG_OBJECT;
                if (plrg->HasAura(LFG_SPELL_DUNGEON_DESERTER))
                    joinData.result = LFG_JOIN_DESERTER_PARTY;
                else if (!isContinue && plrg->HasAura(LFG_SPELL_DUNGEON_COOLDOWN))
                    joinData.result = LFG_JOIN_RANDOM_COOLDOWN_PARTY;
                else if (plrg->InBattleground() || plrg->InArena() || plrg->InBattlegroundQueue())
                    joinData.result = LFG_JOIN_CANT_USE_DUNGEONS;
                else if (plrg->HasAura(9454)) // check Freeze debuff
                {
                    joinData.result = LFG_JOIN_NO_SLOTS;
                    joinData.playersMissingRequirement.push_back(plrg->GetName());
                }
                ++memberCount;
                players.insert(plrg->GetGUID());

                if (joinData.result != LFG_JOIN_OK)
                    break;
            }

            if (joinData.result == LFG_JOIN_OK && memberCount != grp->GetMembersCount())
                joinData.result = LFG_JOIN_MEMBERS_NOT_PRESENT;
        }
    }
    else
        players.insert(player->GetGUID());

    // Check if all dungeons are valid
    bool isRaid = false;
    if (joinData.result == LFG_JOIN_OK)
    {
        bool isDungeon = false;
        for (LfgDungeonSet::const_iterator it = dungeons.begin(); it != dungeons.end() && joinData.result == LFG_JOIN_OK; ++it)
        {
            LfgType type = GetDungeonType(*it);
            switch (type)
            {
                case LFG_TYPE_RANDOM:
                    if (dungeons.size() > 1)               // Only allow 1 random dungeon
                        joinData.result = LFG_JOIN_INVALID_SLOT;
                    else
                        rDungeonId = (*dungeons.begin());
                    [[fallthrough]]; // Random can only be dungeon or heroic dungeon
                case LFG_TYPE_HEROIC:
                case LFG_TYPE_DUNGEON:
                    if (isRaid)
                        joinData.result = LFG_JOIN_MISMATCHED_SLOTS;
                    isDungeon = true;
                    break;
                case LFG_TYPE_RAID:
                    if (isDungeon)
                        joinData.result = LFG_JOIN_MISMATCHED_SLOTS;
                    isRaid = true;
                    break;
                default:
                    joinData.result = LFG_JOIN_INVALID_SLOT;
                    break;
            }
        }

        // A raid finder wing is matched by its own role counts in its own pass of the queue, so it
        // is not queued together with a 5-player dungeon.
        if (joinData.result == LFG_JOIN_OK && dungeons.size() > 1 && GetRaidFinderDungeon(dungeons))
            for (uint32 dungeonId : dungeons)
                if (LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId); !dungeon || !dungeon->IsRaidFinder())
                    joinData.result = LFG_JOIN_MISMATCHED_SLOTS;

        // it could be changed
        if (joinData.result == LFG_JOIN_OK)
        {
            // The random entry carries its own locks (its season's PlayerCondition, the season's Heroic
            // item level): a random a member is locked out of is refused before it is expanded.
            if (rDungeonId)
            {
                LfgDungeonSet randomOnly = { rDungeonId };
                GetCompatibleDungeons(&randomOnly, players, &joinData.lockmap, &joinData.playersMissingRequirement, isContinue);
                if (randomOnly.empty())
                {
                    joinData.result = LFG_JOIN_NO_SLOTS;
                    dungeons.clear();
                }
            }

            // Expand random dungeons and check restrictions
            if (rDungeonId && joinData.result == LFG_JOIN_OK)
                dungeons = GetDungeonsByRandom(rDungeonId);

            // if we have lockmap then there are no compatible dungeons
            if (joinData.result == LFG_JOIN_OK)
            {
                GetCompatibleDungeons(&dungeons, players, &joinData.lockmap, &joinData.playersMissingRequirement, isContinue);
                if (dungeons.empty())
                    joinData.result = LFG_JOIN_NO_SLOTS;
            }
        }
    }

    // Can't join. Send result
    if (joinData.result != LFG_JOIN_OK)
    {
        TC_LOG_DEBUG("lfg.join", "{} joining with {} members. Result: {}, Dungeons: {}",
            guid.ToString(), grp ? grp->GetMembersCount() : 1, joinData.result, ConcatenateDungeons(dungeons));

        if (!dungeons.empty())                             // Only should show lockmap when have no dungeons available
            joinData.lockmap.clear();
        player->GetSession()->SendLfgJoinResult(joinData);
        if (result)
            *result = joinData;
        return;
    }

    if (isRaid)
    {
        TC_LOG_DEBUG("lfg.join", "{} trying to join raid browser and it's disabled.", guid.ToString());
        if (result)
            *result = LfgJoinResultData(LFG_JOIN_INVALID_SLOT);
        return;
    }

    WorldPackets::LFG::RideTicket ticket;
    ticket.RequesterGuid = guid;
    ticket.Id = GetQueueId(gguid);
    ticket.Type = WorldPackets::LFG::RideType::Lfg;
    ticket.Time = int32(GameTime::GetGameTime());
    std::string debugNames = "";
    if (grp)                                               // Begin rolecheck
    {
        // Create new rolecheck
        LfgRoleCheck& roleCheck = RoleChecksStore[gguid];
        roleCheck.cancelTime = GameTime::GetGameTime() + LFG_TIME_ROLECHECK;
        roleCheck.state = LFG_ROLECHECK_INITIALITING;
        roleCheck.leader = guid;
        roleCheck.dungeons = dungeons;
        roleCheck.rDungeonId = rDungeonId;

        if (rDungeonId)
        {
            dungeons.clear();
            dungeons.insert(rDungeonId);
        }

        SetState(gguid, LFG_STATE_ROLECHECK);
        // Send update to player
        LfgUpdateData updateData = LfgUpdateData(LFG_UPDATETYPE_JOIN_QUEUE, dungeons);
        for (GroupReference const& itr : grp->GetMembers())
        {
            Player* plrg = itr.GetSource();
            ObjectGuid pguid = plrg->GetGUID();
            plrg->GetSession()->SendLfgUpdateStatus(updateData, true);
            SetState(pguid, LFG_STATE_ROLECHECK);
            SetTicket(pguid, ticket);
            if (!isContinue)
                SetSelectedDungeons(pguid, dungeons);
            roleCheck.roles[pguid] = 0;
            if (!debugNames.empty())
                debugNames.append(", ");
            debugNames.append(plrg->GetName());
        }
        // Update leader role
        UpdateRoleCheck(gguid, guid, roles);
    }
    else                                                   // Add player to queue
    {
        LfgRolesMap rolesMap;
        rolesMap[guid] = roles;
        LFGQueue& queue = GetQueue(guid);
        queue.AddQueueData(guid, GameTime::GetGameTime(), dungeons, rolesMap);

        if (!isContinue)
        {
            if (rDungeonId)
            {
                dungeons.clear();
                dungeons.insert(rDungeonId);
            }
            SetSelectedDungeons(guid, dungeons);
        }
        // Send update to player
        SetTicket(guid, ticket);
        SetRoles(guid, roles);
        player->GetSession()->SendLfgUpdateStatus(LfgUpdateData(LFG_UPDATETYPE_JOIN_QUEUE_INITIAL, dungeons), false);
        SetState(guid, LFG_STATE_QUEUED);
        player->GetSession()->SendLfgUpdateStatus(LfgUpdateData(LFG_UPDATETYPE_ADDED_TO_QUEUE, dungeons), false);
        player->GetSession()->SendLfgJoinResult(joinData);
        debugNames.append(player->GetName());
    }

    if (result)
        *result = LfgJoinResultData(LFG_JOIN_OK, grp ? LFG_ROLECHECK_INITIALITING : LFG_ROLECHECK_DEFAULT);

    TC_LOG_DEBUG("lfg.join", "{} joined ({}), Members: {}. Dungeons ({}): {}", guid.ToString(),
        grp ? "group" : "player", debugNames, uint32(dungeons.size()), ConcatenateDungeons(dungeons));
}

/**
    Leaves Dungeon System. Player/Group is removed from queue, rolechecks, proposals
    or votekicks. Player or group needs to be not NULL and using Dungeon System

   @param[in]     guid Player or group guid
*/
void LFGMgr::LeaveLfg(ObjectGuid guid, bool disconnected)
{
    ObjectGuid gguid = guid.IsParty() ? guid : GetGroup(guid);

    TC_LOG_DEBUG("lfg.leave", "{} left ({})", guid.ToString(), guid == gguid ? "group" : "player");

    LfgState state = GetState(guid);
    switch (state)
    {
        case LFG_STATE_QUEUED:
            if (!gguid.IsEmpty())
            {
                LfgState newState = LFG_STATE_NONE;
                LfgState oldState = GetOldState(gguid);

                // Set the new state to LFG_STATE_DUNGEON/LFG_STATE_FINISHED_DUNGEON if the group is already in a dungeon
                // This is required in case a LFG group vote-kicks a player in a dungeon, queues, then leaves the queue (maybe to queue later again)
                if (Group* group = sGroupMgr->GetGroupByGUID(gguid))
                    if (group->isLFGGroup() && GetDungeon(gguid) && (oldState == LFG_STATE_DUNGEON || oldState == LFG_STATE_FINISHED_DUNGEON))
                        newState = oldState;

                LFGQueue& queue = GetQueue(gguid);
                queue.RemoveFromQueue(gguid);
                SetState(gguid, newState);
                GuidSet const& players = GetPlayers(gguid);
                for (GuidSet::const_iterator it = players.begin(); it != players.end(); ++it)
                {
                    SetState(*it, newState);
                    SendLfgUpdateStatus(*it, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE), true);
                }
            }
            else
            {
                LFGQueue& queue = GetQueue(guid);
                queue.RemoveFromQueue(guid);
                SendLfgUpdateStatus(guid, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE), false);
                SetState(guid, LFG_STATE_NONE);
            }
            break;
        case LFG_STATE_ROLECHECK:
            if (!gguid.IsEmpty())
                UpdateRoleCheck(gguid);                    // No player to update role = LFG_ROLECHECK_ABORTED
            break;
        case LFG_STATE_PROPOSAL:
        {
            // Remove from Proposals
            LfgProposalContainer::iterator it = ProposalsStore.begin();
            ObjectGuid pguid = gguid == guid ? GetLeader(gguid) : guid;
            while (it != ProposalsStore.end())
            {
                LfgProposalPlayerContainer::iterator itPlayer = it->second.players.find(pguid);
                if (itPlayer != it->second.players.end())
                {
                    // Mark the player/leader of group who left as didn't accept the proposal
                    itPlayer->second.accept = LFG_ANSWER_DENY;
                    break;
                }
                ++it;
            }

            // Remove from queue - if proposal is found, RemoveProposal will call RemoveFromQueue
            if (it != ProposalsStore.end())
                RemoveProposal(it, LFG_UPDATETYPE_PROPOSAL_DECLINED);
            break;
        }
        case LFG_STATE_NONE:
        case LFG_STATE_RAIDBROWSER:
            break;
        case LFG_STATE_DUNGEON:
        case LFG_STATE_FINISHED_DUNGEON:
            if (guid != gguid && !disconnected) // Player
            {
                SetState(guid, LFG_STATE_NONE);
                // The client has to be *told* the wait is gone, or its Dungeon
                // Finder frame keeps drawing a queue it can no longer leave: it
                // only tears that down on `LFG_UPDATETYPE_REMOVED_FROM_QUEUE`, which
                // the queue/rolecheck/proposal branches above send. After leaving a run whose
                // teardown never ran (the state survived on the player) the frame would show a
                // queue whose `leave queue` button is disabled until a relog.
                SendLfgUpdateStatus(guid, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE), false);
            }
            break;
    }
}

WorldPackets::LFG::RideTicket const* LFGMgr::GetTicket(ObjectGuid guid) const
{
    auto itr = PlayersStore.find(guid);
    if (itr != PlayersStore.end())
        return &itr->second.GetTicket();

    return nullptr;
}

/**
   Update the Role check info with the player selected role.

   @param[in]     grp Group guid to update rolecheck
   @param[in]     guid Player guid (0 = rolecheck failed)
   @param[in]     roles Player selected roles
*/
void LFGMgr::UpdateRoleCheck(ObjectGuid gguid, ObjectGuid guid /* = ObjectGuid::Empty */, uint8 roles /* = PLAYER_ROLE_NONE */)
{
    if (!gguid)
        return;

    LfgRolesMap check_roles;
    LfgRoleCheckContainer::iterator itRoleCheck = RoleChecksStore.find(gguid);
    if (itRoleCheck == RoleChecksStore.end())
        return;

    // Sanitize input roles
    roles &= PLAYER_ROLE_ANY;

    if (!guid.IsEmpty())
    {
        if (Player* player = ObjectAccessor::FindPlayer(guid))
            roles = FilterClassRoles(player, roles);
        else
            return;
    }

    LfgRoleCheck& roleCheck = itRoleCheck->second;
    bool sendRoleChosen = roleCheck.state != LFG_ROLECHECK_DEFAULT && !guid.IsEmpty();

    if (!guid)
        roleCheck.state = LFG_ROLECHECK_ABORTED;
    else if (roles < PLAYER_ROLE_TANK)                            // Player selected no role.
        roleCheck.state = LFG_ROLECHECK_NO_ROLE;
    else
    {
        roleCheck.roles[guid] = roles;

        // Check if all players have selected a role
        LfgRolesMap::const_iterator itRoles = roleCheck.roles.begin();
        while (itRoles != roleCheck.roles.end() && itRoles->second != PLAYER_ROLE_NONE)
            ++itRoles;

        if (itRoles == roleCheck.roles.end())
        {
            // use temporal var to check roles, CheckGroupRoles modifies the roles
            check_roles = roleCheck.roles;
            bool rolesFit = false;
            if (uint32 raidDungeonId = GetRaidFinderDungeon(roleCheck.dungeons))
            {
                // A raid finder party is a part of the wing: it fits while the wing can still be completed.
                LFGDungeonData const* raidDungeon = GetLFGDungeon(raidDungeonId);
                rolesFit = CheckRaidRoles(check_roles, raidDungeon->tanksNeeded, raidDungeon->healersNeeded, raidDungeon->dpsNeeded);
            }
            else
                rolesFit = CheckGroupRoles(check_roles);
            roleCheck.state = rolesFit ? LFG_ROLECHECK_FINISHED : LFG_ROLECHECK_WRONG_ROLES;
        }
    }

    LfgDungeonSet dungeons;
    if (roleCheck.rDungeonId)
        dungeons.insert(roleCheck.rDungeonId);
    else
        dungeons = roleCheck.dungeons;

    LfgJoinResultData joinData = LfgJoinResultData(LFG_JOIN_ROLE_CHECK_FAILED, roleCheck.state);
    for (LfgRolesMap::const_iterator it = roleCheck.roles.begin(); it != roleCheck.roles.end(); ++it)
    {
        ObjectGuid pguid = it->first;

        if (sendRoleChosen)
            SendLfgRoleChosen(pguid, guid, roles);

        SendLfgRoleCheckUpdate(pguid, roleCheck);
        switch (roleCheck.state)
        {
            case LFG_ROLECHECK_INITIALITING:
                continue;
            case LFG_ROLECHECK_FINISHED:
                SetState(pguid, LFG_STATE_QUEUED);
                SetRoles(pguid, it->second);
                SendLfgUpdateStatus(pguid, LfgUpdateData(LFG_UPDATETYPE_ADDED_TO_QUEUE, dungeons), true);
                break;
            default:
                if (roleCheck.leader == pguid)
                    SendLfgJoinResult(pguid, joinData);
                SendLfgUpdateStatus(pguid, LfgUpdateData(LFG_UPDATETYPE_ROLECHECK_FAILED), true);
                RestoreState(pguid, "Rolecheck Failed");
                break;
        }
    }

    if (roleCheck.state == LFG_ROLECHECK_FINISHED)
    {
        SetState(gguid, LFG_STATE_QUEUED);
        LFGQueue& queue = GetQueue(gguid);
        queue.AddQueueData(gguid, time_t(GameTime::GetGameTime()), roleCheck.dungeons, roleCheck.roles);
        RoleChecksStore.erase(itRoleCheck);
    }
    else if (roleCheck.state != LFG_ROLECHECK_INITIALITING)
    {
        RestoreState(gguid, "Rolecheck Failed");
        RoleChecksStore.erase(itRoleCheck);
    }
}

/**
   Given a list of dungeons remove the dungeons players have restrictions.

   @param[in, out] dungeons Dungeons to check restrictions
   @param[in]     players Set of players to check their dungeon restrictions
   @param[out]    lockMap Map of players Lock status info of given dungeons (Empty if dungeons is not empty)
*/
void LFGMgr::GetCompatibleDungeons(LfgDungeonSet* dungeons, GuidSet const& players, LfgLockPartyMap* lockMap, std::vector<std::string_view>* playersMissingRequirement, bool isContinue)
{
    lockMap->clear();

    std::map<uint32, uint32> lockedDungeons;
    std::unordered_set<uint32> dungeonsToRemove;

    for (GuidSet::const_iterator it = players.begin(); it != players.end() && !dungeons->empty(); ++it)
    {
        ObjectGuid guid = (*it);
        LfgLockMap cachedLockMap = GetLockedDungeons(guid);
        Player* player = ObjectAccessor::FindConnectedPlayer(guid);
        for (LfgLockMap::const_iterator it2 = cachedLockMap.begin(); it2 != cachedLockMap.end() && !dungeons->empty(); ++it2)
        {
            uint32 dungeonId = (it2->first & 0x00FFFFFF); // Compare dungeon ids
            LfgDungeonSet::iterator itDungeon = dungeons->find(dungeonId);
            if (itDungeon != dungeons->end())
            {
                bool eraseDungeon = true;

                // Don't remove the dungeon if team members are trying to continue a locked instance
                if (it2->second.lockStatus == LFG_LOCKSTATUS_RAID_LOCKED && isContinue)
                {
                    LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
                    ASSERT(dungeon);
                    ASSERT(player);
                    MapDb2Entries entries{ dungeon->map, Difficulty(dungeon->difficulty) };
                    if (InstanceLock* playerBind = sInstanceLockMgr.FindActiveInstanceLock(guid, entries))
                    {
                        uint32 dungeonInstanceId = playerBind->GetInstanceId();
                        auto itLockedDungeon = lockedDungeons.find(dungeonId);
                        if (itLockedDungeon == lockedDungeons.end() || itLockedDungeon->second == dungeonInstanceId)
                            eraseDungeon = false;

                        lockedDungeons[dungeonId] = dungeonInstanceId;
                    }
                }

                if (eraseDungeon)
                    dungeonsToRemove.insert(dungeonId);

                (*lockMap)[guid][dungeonId] = it2->second;
                playersMissingRequirement->push_back(player->GetName());
            }
        }
    }

    for (uint32 dungeonIdToRemove : dungeonsToRemove)
        dungeons->erase(dungeonIdToRemove);

    if (!dungeons->empty())
        lockMap->clear();
}

/**
   Check if a group can be formed with the given group roles

   @param[in]     groles Map of roles to check
   @return True if roles are compatible
*/
bool LFGMgr::CheckGroupRoles(LfgRolesMap& groles)
{
    if (groles.empty())
        return false;

    // Each member holds one of the 1/1/3 slots, so a larger map never fits; the recursion below
    // branches on every hybrid and on a raid-sized map does not end within the freeze detector's limit.
    if (groles.size() > std::size_t(LFG_TANKS_NEEDED + LFG_HEALERS_NEEDED + LFG_DPS_NEEDED))
        return false;

    uint8 damage = 0;
    uint8 tank = 0;
    uint8 healer = 0;

    for (LfgRolesMap::iterator it = groles.begin(); it != groles.end(); ++it)
    {
        uint8 role = it->second & ~PLAYER_ROLE_LEADER;
        if (role == PLAYER_ROLE_NONE)
            return false;

        if (role & PLAYER_ROLE_DAMAGE)
        {
            if (role != PLAYER_ROLE_DAMAGE)
            {
                it->second -= PLAYER_ROLE_DAMAGE;
                if (CheckGroupRoles(groles))
                    return true;
                it->second += PLAYER_ROLE_DAMAGE;
            }
            else if (damage == LFG_DPS_NEEDED)
                return false;
            else
                damage++;
        }

        if (role & PLAYER_ROLE_HEALER)
        {
            if (role != PLAYER_ROLE_HEALER)
            {
                it->second -= PLAYER_ROLE_HEALER;
                if (CheckGroupRoles(groles))
                    return true;
                it->second += PLAYER_ROLE_HEALER;
            }
            else if (healer == LFG_HEALERS_NEEDED)
                return false;
            else
                healer++;
        }

        if (role & PLAYER_ROLE_TANK)
        {
            if (role != PLAYER_ROLE_TANK)
            {
                it->second -= PLAYER_ROLE_TANK;
                if (CheckGroupRoles(groles))
                    return true;
                it->second += PLAYER_ROLE_TANK;
            }
            else if (tank == LFG_TANKS_NEEDED)
                return false;
            else
                tank++;
        }
    }
    return (tank + healer + damage) == uint8(groles.size());
}

namespace
{
    /// Hall's condition for seating members on role slots: for every set S of roles, the members whose
    /// declared roles all lie in S must fit in S's slots. With three roles that is 7 sums, and it holds
    /// exactly when an assignment of one declared role per member within the counts exists.
    bool RaidRolesFit(std::array<uint32, 8> const& byMask, std::array<uint32, 3> const& slots)
    {
        if (byMask[0])
            return false; // a member with no role can never be seated

        for (uint8 set = 1; set < 8; ++set)
        {
            uint32 members = 0;
            for (uint8 mask = 1; mask < 8; ++mask)
                if ((mask & ~set) == 0)
                    members += byMask[mask];

            uint32 capacity = 0;
            for (uint8 role = 0; role < 3; ++role)
                if (set & (1 << role))
                    capacity += slots[role];

            if (members > capacity)
                return false;
        }
        return true;
    }

    /// PLAYER_ROLE_TANK/HEALER/DAMAGE (0x02/0x04/0x08) as a 3-bit mask, tank = bit 0.
    uint8 RaidRoleMask(uint8 roles)
    {
        return uint8((roles & (PLAYER_ROLE_TANK | PLAYER_ROLE_HEALER | PLAYER_ROLE_DAMAGE)) >> 1);
    }
}

/**
   The role check of a raid finder wing. The recursive `CheckGroupRoles` enumerates every narrowing of
   every hybrid and is fixed at 1/1/3; this one decides the seating with Hall's condition (exact, 7 sums)
   and narrows each hybrid to the first of tank / healer / damage that keeps the rest seatable.

   @param[in,out] groles       members and their declared roles; narrowed to one role each when \a assign
   @param[in]     neededTanks  the wing's tank slots (and healers, damage below)
   @return True if every member fits a slot (a partial raid passes while it can still be completed)
*/
bool LFGMgr::CheckRaidRoles(LfgRolesMap& groles, uint8 neededTanks, uint8 neededHealers, uint8 neededDamage, bool assign)
{
    if (groles.empty())
        return false;

    std::array<uint32, 3> const slots = { neededTanks, neededHealers, neededDamage };
    std::array<uint32, 8> byMask = { };
    for (LfgRolesMap::const_iterator it = groles.begin(); it != groles.end(); ++it)
        ++byMask[RaidRoleMask(it->second)];

    if (!RaidRolesFit(byMask, slots))
        return false;

    if (!assign)
        return true;

    // Narrow each hybrid in turn; a role that keeps the condition is always found, because the
    // condition held before the member was narrowed.
    for (LfgRolesMap::iterator it = groles.begin(); it != groles.end(); ++it)
    {
        uint8 const mask = RaidRoleMask(it->second);
        if (mask == 1 || mask == 2 || mask == 4)
            continue;

        --byMask[mask];
        bool seated = false;
        for (uint8 role = 0; role < 3 && !seated; ++role)
        {
            if (!(mask & (1 << role)))
                continue;

            ++byMask[1 << role];
            if (RaidRolesFit(byMask, slots))
            {
                it->second = uint8((it->second & PLAYER_ROLE_LEADER) | (1 << (role + 1)));
                seated = true;
            }
            else
                --byMask[1 << role];
        }

        if (!seated)
            return false; // unreachable while the condition held
    }
    return true;
}

uint32 LFGMgr::GetRaidFinderDungeon(LfgDungeonSet const& dungeons)
{
    for (uint32 dungeonId : dungeons)
        if (LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId))
            if (dungeon->IsRaidFinder())
                return dungeonId;
    return 0;
}

void LFGMgr::GetDungeonRoleCounts(uint32 dungeonId, uint8& tanks, uint8& healers, uint8& damage)
{
    tanks = LFG_TANKS_NEEDED;
    healers = LFG_HEALERS_NEEDED;
    damage = LFG_DPS_NEEDED;
    if (LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId))
    {
        tanks = dungeon->tanksNeeded;
        healers = dungeon->healersNeeded;
        damage = dungeon->dpsNeeded;
    }
}

uint8 LFGMgr::GetKickVotesNeeded(ObjectGuid gguid)
{
    // find(), never operator[]: a guid without group data must not gain an entry here.
    LfgGroupDataContainer::const_iterator itGroup = GroupsStore.find(gguid);
    LFGDungeonData const* dungeon = itGroup != GroupsStore.end() ? GetLFGDungeon(itGroup->second.GetDungeon()) : nullptr;
    return dungeon && dungeon->IsRaidFinder() ? uint8(LFG_RAID_KICK_VOTES_NEEDED) : uint8(LFG_GROUP_KICK_VOTES_NEEDED);
}

LfgQueueType LFGMgr::GetQueueType(ObjectGuid guid)
{
    LfgPlayerDataContainer::const_iterator itPlayer = PlayersStore.find(guid);
    if (itPlayer == PlayersStore.end())
        return LFG_QUEUE_DUNGEON;

    if (GetRaidFinderDungeon(itPlayer->second.GetSelectedDungeons()))
        return LFG_QUEUE_LFR;

    LfgGroupDataContainer::const_iterator itGroup = GroupsStore.find(itPlayer->second.GetGroup());
    if (itGroup != GroupsStore.end())
        if (LFGDungeonData const* dungeon = GetLFGDungeon(itGroup->second.GetDungeon()))
            if (dungeon->IsRaidFinder())
                return LFG_QUEUE_LFR;

    return LFG_QUEUE_DUNGEON;
}

/**
   Makes a new group given a proposal
   @param[in]     proposal Proposal to get info from
*/
void LFGMgr::MakeNewGroup(LfgProposal const& proposal)
{
    GuidList players, tankPlayers, healPlayers, dpsPlayers;
    GuidList playersToTeleport;

    // The run's own record, needed before the member loop: whether a member still
    // has to be moved is a question about the map it stands on (below).
    LFGDungeonData const* dungeon = GetLFGDungeon(proposal.dungeonId);
    ASSERT(dungeon);

    for (LfgProposalPlayerContainer::const_iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
    {
        ObjectGuid guid = it->first;
        if (guid == proposal.leader)
            players.push_back(guid);
        else
            switch (it->second.role & ~PLAYER_ROLE_LEADER)
            {
                case PLAYER_ROLE_TANK:
                    tankPlayers.push_back(guid);
                    break;
                case PLAYER_ROLE_HEALER:
                    healPlayers.push_back(guid);
                    break;
                case PLAYER_ROLE_DAMAGE:
                    dpsPlayers.push_back(guid);
                    break;
                default:
                    ABORT_MSG("Invalid LFG role %u", it->second.role);
                    break;
            }

        // Who has to move: a member the finder is newly adding to this group
        // (`proposal.isNew`, or a member of another group), and - for a proposal
        // that continues one existing LFG group - a member of that group that is
        // *not* standing on the run's own map. "Already in the proposal's group" is
        // not the same question as "already inside the run": `proposal.isNew ==
        // false` is `LFGQueue::CheckCompatibility`'s answer to "one existing LFG
        // group whose old state is DUNGEON re-queued" (the group branch of
        // `JoinLfg`, `isContinue`), and that claim is written *before* the teleport
        // lands and outlives a member that never arrived in the run - one a refused
        // teleport rolled back out, one that logged in where it was saved on the
        // mainland, a run resurrected from `lfg_data`. Handing such a party
        // `LFG_STATE_DUNGEON` with an empty teleport list left it on the world map
        // for good: the state is what keeps the finder from
        // offering the run again, and nothing else moves a member into it. Ask the
        // map, the same test `TeleportPlayer` makes before it skips a member that
        // is already there (and before its own refusal roll-out, which keeps a
        // member that is already inside the run).
        // the map id is not the run either. A member of the continuing group can
        // stand on the run's map in an instance that group does not own (a leftover of an earlier
        // run), which the core refuses it (`Player::CheckInstanceValidity`): it still has to move,
        // and `TeleportPlayer` moves it into the group's own instance.
        bool needsTeleport = proposal.isNew || GetGroup(guid) != proposal.group;
        if (!needsTeleport)
        {
            Player const* member = ObjectAccessor::FindConnectedPlayer(guid);
            Group const* continuing = sGroupMgr->GetGroupByGUID(proposal.group);
            InstanceMap const* memberInstance = member && member->IsInWorld() ? member->GetMap()->ToInstanceMap() : nullptr;
            needsTeleport = !member || member->GetMapId() != uint32(dungeon->map)
                || !memberInstance || !continuing || memberInstance->GetOwningGroup() != continuing;
        }

        if (needsTeleport)
            playersToTeleport.push_back(guid);
    }

    players.splice(players.end(), tankPlayers);
    players.splice(players.end(), healPlayers);
    players.splice(players.end(), dpsPlayers);

    Group* grp = !proposal.group.IsEmpty() ? sGroupMgr->GetGroupByGUID(proposal.group) : nullptr;
    for (GuidList::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        ObjectGuid pguid = (*it);
        Player* player = ObjectAccessor::FindConnectedPlayer(pguid);
        if (!player)
            continue;

        Group* group = player->GetGroup();
        if (group && group != grp)
            group->RemoveMember(player->GetGUID());

        // `Group::Create` seats the new group's first member itself; every later member is added here.
        bool const created = !grp;
        if (created)
        {
            grp = new Group();
            grp->ConvertToLFG();
            grp->Create(player);
            ObjectGuid gguid = grp->GetGUID();
            SetState(gguid, LFG_STATE_PROPOSAL);
            sGroupMgr->AddGroup(grp);
        }

        // A raid finder wing seats more than MAX_GROUP_SIZE: the group is a raid before the sixth
        // member is added (`Group::AddMember` refuses a full party).
        if (dungeon->IsRaidFinder() && !grp->isRaidGroup())
            grp->ConvertToRaid();

        if (!created && group != grp)
            grp->AddMember(player);

        grp->SetLfgRoles(pguid, proposal.players.find(pguid)->second.role);

        // Add the cooldown spell if queued for a random dungeon
        LfgDungeonSet const& dungeons = GetSelectedDungeons(player->GetGUID());
        if (!dungeons.empty())
        {
            uint32 rDungeonId = (*dungeons.begin());
            LFGDungeonData const* dungeonEntry = GetLFGDungeon(rDungeonId);
            if (dungeonEntry && dungeonEntry->type == LFG_TYPE_RANDOM)
                player->CastSpell(player, LFG_SPELL_DUNGEON_COOLDOWN, false);
        }
    }

    ASSERT(grp);
    // `Group::GetDifficultyID` answers a raid map with the group's raid difficulty, so a wing's
    // difficulty (17, raid finder) is set there; a dungeon keeps it on the dungeon difficulty.
    if (dungeon->raid)
    {
        grp->SetDungeonDifficultyID(DIFFICULTY_NORMAL);
        grp->SetRaidDifficultyID(Difficulty(dungeon->difficulty));
    }
    else
        grp->SetDungeonDifficultyID(Difficulty(dungeon->difficulty));
    ObjectGuid gguid = grp->GetGUID();
    SetDungeon(gguid, dungeon->Entry());
    SetState(gguid, LFG_STATE_DUNGEON);
    if (proposal.isNew)
        GroupsStore[gguid].SetKicksLeft(dungeon->IsRaidFinder() ? uint8(LFG_RAID_MAX_KICKS) : uint8(LFG_GROUP_MAX_KICKS));
    _SaveToDB(gguid, grp->GetDbStoreId());

    TC_LOG_INFO("lfg.group.made", "LFG group {} made for dungeon {} ({}): {} members, raid {}, raid difficulty {}, dungeon difficulty {}, "
        "{} to teleport.", gguid.ToString(), dungeon->id, dungeon->name, grp->GetMembersCount(), grp->isRaidGroup() ? "yes" : "no",
        uint32(grp->GetRaidDifficultyID()), uint32(grp->GetDungeonDifficultyID()), uint32(playersToTeleport.size()));

    // Teleport Player
    for (GuidList::const_iterator it = playersToTeleport.begin(); it != playersToTeleport.end(); ++it)
    {
        if (Player* player = ObjectAccessor::FindPlayer(*it))
            TeleportPlayer(player, false);
        // A member whose cross-map teleport is in flight is out of the world (`Player::TeleportTo`
        // removed it from its old map), so `FindPlayer` does not see it and it gets no teleport into
        // the run at all - the same strand as a refused one. A bot's manager sends it in once its
        // own teleport lands, as for a refusal (`BotLfgMgr::RetryRefusedLfgTeleport`).
        else if (Player* connected = ObjectAccessor::FindConnectedPlayer(*it))
        {
            if (connected->IsBeingTeleportedFar() && connected->GetSession()->IsBotSession())
            {
                TC_LOG_DEBUG("lfg.teleport", "Player {} is out of the world on a teleport (state {}) as the group of dungeon {} "
                    "is made; it is sent in once that teleport lands.", connected->GetName(),
                    uint32(connected->GetTeleportState()), dungeon->id);
                sBotLfgMgr->OnLfgTeleportRefused(connected->GetGUID(), gguid, "out_of_world");
            }
        }
    }

    // Update group info. The teleport above drops a member whose teleport was refused
    // (TeleportPlayer rolls it out of the group), and removing the member that leaves
    // only one in an LFG group disbands and deletes the group - so look it up again
    // instead of using the pointer taken before the loop.
    if (Group* updatedGroup = sGroupMgr->GetGroupByGUID(gguid))
        updatedGroup->SendUpdate();
}

uint32 LFGMgr::AddProposal(LfgProposal& proposal)
{
    proposal.id = ++m_lfgProposalId;
    ProposalsStore[m_lfgProposalId] = proposal;
    return m_lfgProposalId;
}

ObjectGuid LFGMgr::MakeGroupFromPremade(Group* group, uint32 dungeonId, LfgRolesMap roles, std::string& error)
{
    if (!isOptionEnabled(LFG_OPTION_ENABLE_DUNGEON_FINDER | LFG_OPTION_ENABLE_RAID_BROWSER))
    {
        error = "the dungeon finder is disabled";
        return ObjectGuid::Empty;
    }

    LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
    if (!dungeon || (!dungeon->IsRaidFinder() && (dungeon->raid || (dungeon->type != LFG_TYPE_DUNGEON && dungeon->type != LFG_TYPE_HEROIC))))
    {
        error = Trinity::StringFormat("{} is not a raid finder wing or an LFG dungeon", dungeonId);
        return ObjectGuid::Empty;
    }

    ObjectGuid const gguid = group->GetGUID();
    ObjectGuid const leader = group->GetLeaderGUID();
    if (group->isLFGGroup() || GetState(gguid) != LFG_STATE_NONE)
    {
        error = Trinity::StringFormat("the group is in the finder already (lfg group {}, state {})", group->isLFGGroup() ? "yes" : "no",
            GetStateString(GetState(gguid)));
        return ObjectGuid::Empty;
    }

    uint32 const maxMembers = dungeon->IsRaidFinder() ? dungeon->GroupSize() : uint32(MAX_GROUP_SIZE);
    if (group->GetMembersCount() > maxMembers)
    {
        error = Trinity::StringFormat("dungeon {} takes {} members, the group has {}", dungeonId, maxMembers, group->GetMembersCount());
        return ObjectGuid::Empty;
    }

    GuidSet players;
    for (GroupReference const& ref : group->GetMembers())
    {
        Player* member = ref.GetSource();
        if (!member || !member->IsInWorld())
            continue;
        if (GetState(member->GetGUID()) != LFG_STATE_NONE)
        {
            error = Trinity::StringFormat("member {} is in the finder already (state {})", member->GetName(), GetStateString(GetState(member->GetGUID())));
            return ObjectGuid::Empty;
        }
        if (!roles.contains(member->GetGUID()))
        {
            error = Trinity::StringFormat("member {} has no role", member->GetName());
            return ObjectGuid::Empty;
        }
        players.insert(member->GetGUID());
    }
    if (players.size() != group->GetMembersCount() || roles.size() != players.size())
    {
        error = Trinity::StringFormat("{} of {} members are in world with a role", uint32(players.size()), group->GetMembersCount());
        return ObjectGuid::Empty;
    }

    uint8 tanks = 0, healers = 0, damage = 0;
    GetDungeonRoleCounts(dungeonId, tanks, healers, damage);
    if (!CheckRaidRoles(roles, tanks, healers, damage, true))
    {
        error = Trinity::StringFormat("the roles do not fit dungeon {}'s {}/{}/{}", dungeonId, tanks, healers, damage);
        return ObjectGuid::Empty;
    }

    LfgDungeonSet dungeons = { dungeonId };
    LfgLockPartyMap lockMap;
    std::vector<std::string_view> missing;
    GetCompatibleDungeons(&dungeons, players, &lockMap, &missing, false);
    if (dungeons.empty())
    {
        error = Trinity::StringFormat("dungeon {} is locked for {}", dungeonId, missing.empty() ? std::string("a member") : std::string(missing.front()));
        return ObjectGuid::Empty;
    }

    time_t const now = GameTime::GetGameTime();
    WorldPackets::LFG::RideTicket ticket;
    ticket.RequesterGuid = leader;
    ticket.Id = GetQueueId(gguid);
    ticket.Type = WorldPackets::LFG::RideType::Lfg;
    ticket.Time = int32(now);

    LfgProposal proposal;
    proposal.dungeonId = dungeonId;
    proposal.leader = leader;
    proposal.isNew = true;
    proposal.cancelTime = now + LFG_TIME_PROPOSAL;
    proposal.state = LFG_PROPOSAL_INITIATING;
    proposal.queues.push_back(gguid);

    SetState(gguid, LFG_STATE_PROPOSAL);
    for (LfgRolesMap::const_iterator it = roles.begin(); it != roles.end(); ++it)
    {
        uint8 const role = it->first == leader ? uint8(it->second | PLAYER_ROLE_LEADER) : uint8(it->second & ~PLAYER_ROLE_LEADER);
        LfgProposalPlayer& data = proposal.players[it->first];
        data.role = role;
        data.group = gguid;
        data.accept = LFG_ANSWER_AGREE;
        SetTicket(it->first, ticket);
        SetSelectedDungeons(it->first, dungeons);
        SetRoles(it->first, role);
        SetState(it->first, LFG_STATE_PROPOSAL);
    }

    // The group joins and is matched at once: its queue entry carries the join time the wait books read.
    GetQueue(gguid).AddQueueData(gguid, now, dungeons, roles);
    uint32 const proposalId = AddProposal(proposal);
    UpdateProposal(proposalId, leader, true);

    Player* leaderPlayer = ObjectAccessor::FindConnectedPlayer(leader);
    Group* made = leaderPlayer ? leaderPlayer->GetGroup() : nullptr;
    if (!made || !made->isLFGGroup())
    {
        error = "the proposal completed without an LFG group for its leader";
        return ObjectGuid::Empty;
    }
    return made->GetGUID();
}

uint32 LFGMgr::GetActiveProposalIdForPlayer(ObjectGuid guid) const
{
    // A proposal is answered with CMSG_LFG_PROPOSAL_RESPONSE, which a caller with
    // no socket never sends. This is how such a caller (a server-side bot) finds
    // the proposal it has to answer: the first one that holds this player and has
    // not seen an answer yet. One queue produces one proposal at a time, so the
    // first match is the only match.
    for (LfgProposalContainer::const_iterator it = ProposalsStore.begin(); it != ProposalsStore.end(); ++it)
    {
        LfgProposalPlayerContainer::const_iterator itPlayer = it->second.players.find(guid);
        if (itPlayer == it->second.players.end() || itPlayer->second.accept != LFG_ANSWER_PENDING)
            continue;

        return it->first;
    }

    return 0;
}

bool LFGMgr::IsRoleCheckPending(ObjectGuid gguid, ObjectGuid player_guid) const
{
    LfgRoleCheckContainer::const_iterator it = RoleChecksStore.find(gguid);
    if (it == RoleChecksStore.end())
        return false;

    LfgRoleCheck const& roleCheck = it->second;
    if (roleCheck.state != LFG_ROLECHECK_INITIALITING && roleCheck.state != LFG_ROLECHECK_DEFAULT)
        return false;

    // Pending = this player's role has not been committed yet. JoinLfg seeds
    // every member with PLAYER_ROLE_NONE and UpdateRoleCheck stores the answer,
    // so a non-zero role here means the round is waiting on someone else.
    LfgRolesMap::const_iterator itRole = roleCheck.roles.find(player_guid);
    return itRole == roleCheck.roles.end() || itRole->second == PLAYER_ROLE_NONE;
}

LfgRolesMap LFGMgr::GetRoleCheckRoles(ObjectGuid gguid) const
{
    LfgRoleCheckContainer::const_iterator it = RoleChecksStore.find(gguid);
    if (it == RoleChecksStore.end())
        return {};

    return it->second.roles;
}

/**
   Update Proposal info with player answer

   @param[in]     proposalId Proposal id to be updated
   @param[in]     guid Player guid to update answer
   @param[in]     accept Player answer
*/
void LFGMgr::UpdateProposal(uint32 proposalId, ObjectGuid guid, bool accept)
{
    // Check if the proposal exists
    LfgProposalContainer::iterator itProposal = ProposalsStore.find(proposalId);
    if (itProposal == ProposalsStore.end())
        return;

    LfgProposal& proposal = itProposal->second;

    // Check if proposal have the current player
    LfgProposalPlayerContainer::iterator itProposalPlayer = proposal.players.find(guid);
    if (itProposalPlayer == proposal.players.end())
        return;

    LfgProposalPlayer& player = itProposalPlayer->second;
    player.accept = LfgAnswer(accept);

    TC_LOG_DEBUG("lfg.proposal.update", "{}, Proposal {}, Selection: {}", guid.ToString(), proposalId, accept);
    if (!accept)
    {
        RemoveProposal(itProposal, LFG_UPDATETYPE_PROPOSAL_DECLINED);
        return;
    }

    // check if all have answered and reorder players (leader first)
    bool allAnswered = true;
    for (LfgProposalPlayerContainer::const_iterator itPlayers = proposal.players.begin(); itPlayers != proposal.players.end(); ++itPlayers)
        if (itPlayers->second.accept != LFG_ANSWER_AGREE)   // No answer (-1) or not accepted (0)
            allAnswered = false;

    if (!allAnswered)
    {
        for (LfgProposalPlayerContainer::const_iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
            SendLfgUpdateProposal(it->first, proposal);

        return;
    }

    bool sendUpdate = proposal.state != LFG_PROPOSAL_SUCCESS;
    proposal.state = LFG_PROPOSAL_SUCCESS;
    // The counterpart of `RemoveProposal`'s `state FAILED` line: the two are how a re-queue's
    // outcome is read out of the log, so the completion names the dungeon and the count.
    TC_LOG_DEBUG("lfg.proposal.update", "Proposal {} is complete (dungeon {}): {} member(s) accepted, the group is made.",
        proposalId, proposal.dungeonId, uint32(proposal.players.size()));
    time_t joinTime = GameTime::GetGameTime();

    LFGQueue& queue = GetQueue(guid);
    LfgUpdateData updateData = LfgUpdateData(LFG_UPDATETYPE_GROUP_FOUND);
    for (LfgProposalPlayerContainer::const_iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
    {
        ObjectGuid pguid = it->first;
        ObjectGuid gguid = it->second.group;
        uint32 dungeonId = (*GetSelectedDungeons(pguid).begin());
        int32 waitTime = -1;
        if (sendUpdate)
           SendLfgUpdateProposal(pguid, proposal);

        if (!gguid.IsEmpty())
        {
            waitTime = int32((joinTime - queue.GetJoinTime(gguid)) / IN_MILLISECONDS);
            SendLfgUpdateStatus(pguid, updateData, false);
        }
        else
        {
            waitTime = int32((joinTime - queue.GetJoinTime(pguid)) / IN_MILLISECONDS);
            SendLfgUpdateStatus(pguid, updateData, false);
        }
        updateData.updateType = LFG_UPDATETYPE_REMOVED_FROM_QUEUE;
        SendLfgUpdateStatus(pguid, updateData, true);
        SendLfgUpdateStatus(pguid, updateData, false);

        // Update timers
        uint8 role = GetRoles(pguid);
        role &= ~PLAYER_ROLE_LEADER;
        switch (role)
        {
            case PLAYER_ROLE_DAMAGE:
                queue.UpdateWaitTimeDps(waitTime, dungeonId);
                break;
            case PLAYER_ROLE_HEALER:
                queue.UpdateWaitTimeHealer(waitTime, dungeonId);
                break;
            case PLAYER_ROLE_TANK:
                queue.UpdateWaitTimeTank(waitTime, dungeonId);
                break;
            default:
                queue.UpdateWaitTimeAvg(waitTime, dungeonId);
                break;
        }

        // Store the number of players that were present in group when joining RFD, used for achievement purposes
        if (Player* player = ObjectAccessor::FindConnectedPlayer(pguid))
            if (Group* group = player->GetGroup())
                PlayersStore[pguid].SetNumberOfPartyMembersAtJoin(group->GetMembersCount());

        SetState(pguid, LFG_STATE_DUNGEON);
    }

    // Remove players/groups from Queue
    for (GuidList::const_iterator it = proposal.queues.begin(); it != proposal.queues.end(); ++it)
        queue.RemoveFromQueue(*it);

    MakeNewGroup(proposal);
    ProposalsStore.erase(itProposal);
}

/**
   Remove a proposal from the pool, remove the group that didn't accept (if needed) and readd the other members to the queue

   @param[in]     itProposal Iterator to the proposal to remove
   @param[in]     type Type of removal (LFG_UPDATETYPE_PROPOSAL_FAILED, LFG_UPDATETYPE_PROPOSAL_DECLINED)
*/
void LFGMgr::RemoveProposal(LfgProposalContainer::iterator itProposal, LfgUpdateType type)
{
    LfgProposal& proposal = itProposal->second;
    proposal.state = LFG_PROPOSAL_FAILED;

    TC_LOG_DEBUG("lfg.proposal.remove", "Proposal {}, state FAILED, UpdateType {}", itProposal->first, type);
    // Mark all people that didn't answered as no accept
    if (type == LFG_UPDATETYPE_PROPOSAL_FAILED)
        for (LfgProposalPlayerContainer::iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
            if (it->second.accept == LFG_ANSWER_PENDING)
                it->second.accept = LFG_ANSWER_DENY;

    // Mark players/groups to be removed
    GuidSet toRemove;
    for (LfgProposalPlayerContainer::iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
    {
        if (it->second.accept == LFG_ANSWER_AGREE)
            continue;

        ObjectGuid guid = !it->second.group.IsEmpty() ? it->second.group : it->first;
        // Player didn't accept or still pending when no secs left
        if (it->second.accept == LFG_ANSWER_DENY || type == LFG_UPDATETYPE_PROPOSAL_FAILED)
        {
            it->second.accept = LFG_ANSWER_DENY;
            toRemove.insert(guid);
        }
    }

    // Notify players
    for (LfgProposalPlayerContainer::const_iterator it = proposal.players.begin(); it != proposal.players.end(); ++it)
    {
        ObjectGuid guid = it->first;
        ObjectGuid gguid = !it->second.group.IsEmpty() ? it->second.group : guid;

        SendLfgUpdateProposal(guid, proposal);

        if (toRemove.find(gguid) != toRemove.end())         // Didn't accept or in same group that someone that didn't accept
        {
            LfgUpdateData updateData;
            if (it->second.accept == LFG_ANSWER_DENY)
            {
                updateData.updateType = type;
                TC_LOG_DEBUG("lfg.proposal.remove", "{} didn't accept. Removing from queue and compatible cache", guid.ToString());
            }
            else
            {
                updateData.updateType = LFG_UPDATETYPE_REMOVED_FROM_QUEUE;
                TC_LOG_DEBUG("lfg.proposal.remove", "{} in same group that someone that didn't accept. Removing from queue and compatible cache", guid.ToString());
            }

            RestoreState(guid, "Proposal Fail (didn't accepted or in group with someone that didn't accept");
            if (gguid != guid)
            {
                RestoreState(it->second.group, "Proposal Fail (someone in group didn't accepted)");
                SendLfgUpdateStatus(guid, updateData, true);
            }
            else
                SendLfgUpdateStatus(guid, updateData, false);
        }
        else
        {
            TC_LOG_DEBUG("lfg.proposal.remove", "Readding {} to queue.", guid.ToString());
            SetState(guid, LFG_STATE_QUEUED);
            if (gguid != guid)
            {
                SetState(gguid, LFG_STATE_QUEUED);
                SendLfgUpdateStatus(guid, LfgUpdateData(LFG_UPDATETYPE_ADDED_TO_QUEUE, GetSelectedDungeons(guid)), true);
            }
            else
                SendLfgUpdateStatus(guid, LfgUpdateData(LFG_UPDATETYPE_ADDED_TO_QUEUE, GetSelectedDungeons(guid)), false);
        }
    }

    LFGQueue& queue = GetQueue(proposal.players.begin()->first);
    // Remove players/groups from queue
    for (GuidSet::const_iterator it = toRemove.begin(); it != toRemove.end(); ++it)
    {
        ObjectGuid guid = *it;
        queue.RemoveFromQueue(guid);
        proposal.queues.remove(guid);
    }

    // Readd to queue
    for (GuidList::const_iterator it = proposal.queues.begin(); it != proposal.queues.end(); ++it)
    {
        ObjectGuid guid = *it;
        queue.AddToQueue(guid, true);
    }

    ProposalsStore.erase(itProposal);
}

/**
   Initialize a boot kick vote

   @param[in]     gguid Group the vote kicks belongs to
   @param[in]     kicker Kicker guid
   @param[in]     victim Victim guid
   @param[in]     reason Kick reason
*/
void LFGMgr::InitBoot(ObjectGuid gguid, ObjectGuid kicker, ObjectGuid victim, std::string const& reason)
{
    SetVoteKick(gguid, true);

    LfgPlayerBoot& boot = BootsStore[gguid];
    boot.inProgress = true;
    boot.cancelTime = time_t(GameTime::GetGameTime()) + LFG_TIME_BOOT;
    boot.reason = reason;
    boot.victim = victim;

    GuidSet const& players = GetPlayers(gguid);

    // Set votes
    for (GuidSet::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        ObjectGuid guid = (*itr);
        boot.votes[guid] = LFG_ANSWER_PENDING;
    }

    boot.votes[victim] = LFG_ANSWER_DENY;                  // Victim auto vote NO
    boot.votes[kicker] = LFG_ANSWER_AGREE;                 // Kicker auto vote YES

    // Notify players
    for (GuidSet::const_iterator it = players.begin(); it != players.end(); ++it)
        SendLfgBootProposalUpdate(*it, boot);
}

/**
   Update Boot info with player answer

   @param[in]     guid Player who has answered
   @param[in]     player answer
*/
void LFGMgr::UpdateBoot(ObjectGuid guid, bool accept)
{
    ObjectGuid gguid = GetGroup(guid);
    if (!gguid)
        return;

    LfgPlayerBootContainer::iterator itBoot = BootsStore.find(gguid);
    if (itBoot == BootsStore.end())
        return;

    LfgPlayerBoot& boot = itBoot->second;

    if (boot.votes[guid] != LFG_ANSWER_PENDING)    // Cheat check: Player can't vote twice
        return;

    boot.votes[guid] = LfgAnswer(accept);

    uint8 agreeNum = 0;
    uint8 denyNum = 0;
    for (LfgAnswerContainer::const_iterator itVotes = boot.votes.begin(); itVotes != boot.votes.end(); ++itVotes)
    {
        switch (itVotes->second)
        {
            case LFG_ANSWER_PENDING:
                break;
            case LFG_ANSWER_AGREE:
                ++agreeNum;
                break;
            case LFG_ANSWER_DENY:
                ++denyNum;
                break;
        }
    }

    // if we don't have enough votes (agree or deny) do nothing
    uint8 const votesNeeded = GetKickVotesNeeded(gguid);
    if (agreeNum < votesNeeded && (boot.votes.size() - denyNum) >= votesNeeded)
        return;

    // Send update info to all players
    boot.inProgress = false;
    for (LfgAnswerContainer::const_iterator itVotes = boot.votes.begin(); itVotes != boot.votes.end(); ++itVotes)
    {
        ObjectGuid pguid = itVotes->first;
        if (pguid != boot.victim)
            SendLfgBootProposalUpdate(pguid, boot);
    }

    SetVoteKick(gguid, false);
    if (agreeNum >= votesNeeded)                           // Vote passed - Kick player
    {
        if (Group* group = sGroupMgr->GetGroupByGUID(gguid))
            Player::RemoveFromGroup(group, boot.victim, GROUP_REMOVEMETHOD_KICK_LFG);
        DecreaseKicksLeft(gguid);
    }
    BootsStore.erase(itBoot);
}

/**
   Teleports the player in or out the dungeon

   @param[in]     player Player to teleport
   @param[in]     out Teleport out (true) or in (false)
   @param[in]     fromOpcode Function called from opcode handlers? (Default false)
*/
void LFGMgr::TeleportPlayer(Player* player, bool out, bool fromOpcode /*= false*/)
{
    LFGDungeonData const* dungeon = nullptr;
    Group* group = player->GetGroup();

    if (group && group->isLFGGroup())
        dungeon = GetLFGDungeon(GetDungeon(group->GetGUID()));

    if (!dungeon)
    {
        TC_LOG_DEBUG("lfg.teleport", "Player {} not in group/lfggroup or dungeon not found!",
            player->GetName());
        player->GetSession()->SendLfgTeleportError(LFG_TELEPORT_RESULT_NO_RETURN_LOCATION);
        return;
    }

    if (out)
    {
        // The way out of an instance resolves through the map's *own* exit trigger - the parent
        // map's `areatrigger_teleport` row, `ObjectMgr::GetGoBackTrigger(map)`, the same trigger the
        // loader and the login path relocate a player with. The stored entry point (where the member
        // entered the run from) is the fallback for a map that carries no such row, and both
        // are off-instance: the entry half below never leaves one that is not.
        //
        // Asking the map avoids a dead exit: a party whose entry
        // point was captured *on the dungeon map* (`Player::SetBGData` at login for a member saved
        // inside one, or the instance's own graveyard) is sent by `TeleportToBGEntryPoint` to the
        // spot it already stands on (`Current Map 34 - Expected Map 34` in the log below, with no move at
        // all). The pair names where the member is actually sent.
        AreaTriggerTeleport const* exit = player->GetMap()->IsDungeon()
            ? sObjectMgr->GetGoBackTrigger(player->GetMapId()) : nullptr;
        WorldLocation const target = exit ? exit->Loc : player->GetBattlegroundEntryPoint();

        TC_LOG_DEBUG("lfg.teleport", "Player {} is being teleported out. Current Map {} - Expected Map {} "
            "({} at {}, {}, {})",
            player->GetName(), player->GetMapId(), target.GetMapId(),
            exit ? "the map's own exit trigger" : "the entry point it entered the run through",
            target.GetPositionX(), target.GetPositionY(), target.GetPositionZ());

        if (player->GetMapId() == uint32(dungeon->map))
        {
            if (exit)
                player->TeleportTo(exit->Loc);
            else
                player->TeleportToBGEntryPoint();
        }

        return;
    }

    LfgTeleportResult error = LFG_TELEPORT_RESULT_NONE;
    /// True when the refusal came from the run's own target (see the `Map::PlayerCannotEnter` probe
    /// below): the member cannot enter this dungeon at all, so retrying the eye cannot help.
    bool entryRefused = false;

    if (!player->IsAlive())
        error = LFG_TELEPORT_RESULT_DEAD;
    else if (player->IsFalling() || player->HasUnitState(UNIT_STATE_JUMPING))
        error = LFG_TELEPORT_RESULT_FALLING;
    else if (player->IsMirrorTimerActive(MIRROR_TIMER_FATIGUE))
        error = LFG_TELEPORT_RESULT_EXHAUSTION;
    else if (player->GetVehicle())
        error = LFG_TELEPORT_RESULT_ON_TRANSPORT;
    else if (!player->GetCharmedGUID().IsEmpty())
        error = LFG_TELEPORT_RESULT_IMMUNE_TO_SUMMONS;
    else if (player->HasAura(9454)) // check Freeze debuff
        error = LFG_TELEPORT_RESULT_NO_RETURN_LOCATION;
    // Do not teleport players already inside the run to the entrance. "Inside the run" is the group's own
    // instance, not the run's map id: a member standing on the map in an instance the
    // group does not own - a leftover of an earlier run, a solo entry - is refused that instance by the core
    // (`Player::CheckInstanceValidity`: owning group != its group), so the homebind timer ejects it 60 s
    // later. It is moved into the group's own instance below instead of being left where it stands.
    else if (player->GetMapId() != uint32(dungeon->map) || !IsInGroupRunInstance(player, group))
    {
        // The member stands on the run's map, in an instance its group does not own.
        bool const inLeftover = player->GetMapId() == uint32(dungeon->map);
        uint32 const leftoverInstanceId = inLeftover ? player->GetInstanceId() : 0;
        uint32 mapid = dungeon->map;
        float x = dungeon->x;
        float y = dungeon->y;
        float z = dungeon->z;
        float orientation = dungeon->o;
        // The instance the destination lies in, when a member already inside one
        // named the position (see the loop below): empty means "the pair alone",
        // which is the fresh-instance path this teleport always took.
        Optional<uint32> instanceId;

        // A member in a leftover instance needs the group's instance *by id* whichever way it was asked
        // (`Player::TeleportTo` takes the near path for the same map without one), so the owning
        // member is looked up for it from the opcode too; the position is still the entrance there.
        if (!fromOpcode || inLeftover)
        {
            // Select a player inside to be teleported to
            for (GroupReference const& itr : group->GetMembers())
            {
                Player* plrg = itr.GetSource();
                if (plrg == player || plrg->GetMapId() != uint32(dungeon->map))
                    continue;

                // a member on the run's map is inside *the run* only when the
                // instance it stands in is owned by this group. Its leftover instance (an earlier
                // run's, a solo entry) is not valid for the others (`Player::CheckInstanceValidity`),
                // and copying its id sent the whole party into it and out again by homebind.
                if (!IsInGroupRunInstance(plrg, group))
                {
                    InstanceMap const* other = plrg->IsInWorld() ? plrg->GetMap()->ToInstanceMap() : nullptr;
                    Group const* otherOwner = other ? other->GetOwningGroup() : nullptr;
                    TC_LOG_DEBUG("lfg.teleport", "Player {} is not joined to {}: it stands on map {} in leftover instance {} "
                        "owned by {}, not in an instance of group {}.",
                        player->GetName(), plrg->GetName(), plrg->GetMapId(), plrg->GetInstanceId(),
                        otherOwner ? otherOwner->GetGUID().ToString() : std::string("no group"), group->GetGUID().ToString());
                    continue;
                }

                if (!fromOpcode)
                {
                    mapid = plrg->GetMapId();
                    x = plrg->GetPositionX();
                    y = plrg->GetPositionY();
                    z = plrg->GetPositionZ();
                    orientation = plrg->GetOrientation();
                }
                // The member found is on the run's own (map, difficulty), but
                // that pair does not name an *instance*: a party that is still
                // standing in the instance it never left (a run whose group
                // dissolved, bots logged out inside it) is on the same pair as
                // the fresh one the group is about to mint, and the position
                // copied above is where that member stands in *its* instance.
                // Without the instance the worldport resolves the pair through
                // `MapManager::CreateMap`, which finds no recent instance for
                // this group and generates a new one - so the joining member
                // lands alone in a second copy of the dungeon while the rest of
                // the party stays where it was: the party splits, the follow
                // anchor (`BotAI::ResolvePartyAnchor` compares the map objects)
                // is nobody, and the member holds position for the whole run
                // (the LFG-crowned healer never heals).
                instanceId = plrg->GetInstanceId();
                break;
            }
        }

        // A member in a leftover instance with no member of its group inside the group's own instance yet:
        // the same map id without an instance id is a near teleport inside the leftover, so the group's
        // instance is resolved here the way the worldport acknowledgement resolves it for the others
        // (`MapManager::CreateMap`: the group's recent instance, else a fresh one owned by the group), and
        // the member is sent to it by id (the far path). Every caller of this function runs on the world
        // thread (`LFGMgr::Update` -> `MakeNewGroup`, the thread-unsafe `CMSG_DF_TELEPORT` handler, the bot
        // manager's world tick), where the worldport acknowledgement creates maps too.
        if (inLeftover && !instanceId)
        {
            Map* groupMap = sMapMgr->CreateMap(mapid, player, dungeon->id);
            InstanceMap const* groupInstance = groupMap ? groupMap->ToInstanceMap() : nullptr;
            if (groupInstance && groupInstance->GetInstanceId() != leftoverInstanceId && groupInstance->GetOwningGroup() == group)
                instanceId = groupInstance->GetInstanceId();
            else
                TC_LOG_DEBUG("lfg.teleport", "Player {} stands in leftover instance {} of map {} and the group {} has no "
                    "instance of its own to move it to (resolved instance {}, owned by {}).",
                    player->GetName(), leftoverInstanceId, mapid, group->GetGUID().ToString(),
                    groupInstance ? groupInstance->GetInstanceId() : 0,
                    groupInstance && groupInstance->GetOwningGroup() ? groupInstance->GetOwningGroup()->GetGUID().ToString() : std::string("no group"));
        }

        if (inLeftover)
        {
            InstanceMap const* leftover = player->GetMap()->ToInstanceMap();
            Group const* leftoverOwner = leftover ? leftover->GetOwningGroup() : nullptr;
            TC_LOG_DEBUG("lfg.teleport", "Player {} stands on map {} in leftover instance {} owned by {}: moving it into "
                "instance {} of group {}.",
                player->GetName(), player->GetMapId(), leftoverInstanceId,
                leftoverOwner ? leftoverOwner->GetGUID().ToString() : std::string("no group"),
                instanceId ? *instanceId : 0, group->GetGUID().ToString());
        }

        if (!player->GetMap()->IsDungeon())
            player->SetBattlegroundEntryPoint();

        // ... and never leave one that is *on an instance map*: the `out` half above hands it to
        // `Player::TeleportToBGEntryPoint`, so an entry point captured on an instance map is the
        // no-op exit this item exists for. Two ways it comes out that way - `SetBattlegroundEntryPoint`
        // answers the question for the map the member *stands on* and its dungeon branch returns the
        // closest graveyard of that very instance, and a member that logged in where it was saved
        // inside one carries that spot already (`Player::SetBGData` at login). The off-instance
        // target for a member standing on an instance map is that map's own exit trigger (the parent
        // map's row - the same one the exit half resolves), and its homebind when there is none.
        WorldLocation const& entry = player->GetBattlegroundEntryPoint();
        MapEntry const* entryMap = sMapStore.LookupEntry(entry.GetMapId());
        if (!entryMap || entryMap->Instanceable())
        {
            AreaTriggerTeleport const* back = sObjectMgr->GetGoBackTrigger(player->GetMapId());
            if (back)
                player->SetBattlegroundEntryPoint(back->Loc);
            else
                player->SetBattlegroundEntryPoint(player->m_homebind);

            WorldLocation const& fixed = player->GetBattlegroundEntryPoint();
            TC_LOG_DEBUG("lfg.teleport", "Player {} entered the run from an instance map, so the entry point it "
                "would leave through (map {}, {}, {}, {}) is not a way out: it is map {} ({}) at {}, {}, {} instead.",
                player->GetName(), entry.GetMapId(), entry.GetPositionX(), entry.GetPositionY(), entry.GetPositionZ(),
                fixed.GetMapId(), back ? "the map's own exit trigger" : "its homebind",
                fixed.GetPositionX(), fixed.GetPositionY(), fixed.GetPositionZ());
        }

        player->FinishTaxiFlight();

        // "This run cannot reach this dungeon" is a property of the *target*, not of the member, so ask
        // the gate `TeleportTo` is about to ask (`Map::PlayerCannotEnter` -> `Player::Satisfy`) and name
        // its verdict. A refusal here means the member cannot enter *this run's* map/difficulty at all -
        // a map the client cannot use, a difficulty whose conditions the member does not meet, an
        // instance lock - as opposed to the transient per-member states checked above.
        TransferAbortParams entryDenial = Map::PlayerCannotEnter(mapid, player);
        if (entryDenial.Reason != TRANSFER_ABORT_NONE)
            TC_LOG_DEBUG("lfg.teleport", "{} cannot enter map {} of dungeon {}: transfer abort reason {}, arg {}, map difficulty condition {}.",
                player->GetName(), mapid, dungeon->id, uint32(entryDenial.Reason), uint32(entryDenial.Arg), entryDenial.MapDifficultyXConditionId);

        if (inLeftover && !instanceId)
            error = LFG_TELEPORT_RESULT_NO_RETURN_LOCATION;
        else if (!player->TeleportTo({ .Location = WorldLocation(mapid, x, y, z, orientation), .InstanceId = instanceId, .LfgDungeonsId = dungeon->id }))
        {
            error = LFG_TELEPORT_RESULT_NO_RETURN_LOCATION;
            entryRefused = entryDenial.Reason != TRANSFER_ABORT_NONE;
        }
    }
    else
        error = LFG_TELEPORT_RESULT_NO_RETURN_LOCATION;

    if (error != LFG_TELEPORT_RESULT_NONE)
    {
        player->GetSession()->SendLfgTeleportError(error);

        // The state is set *before* this teleport: MakeNewGroup put the group in
        // LFG_STATE_DUNGEON and UpdateProposal did the same for every member, so a
        // member whose TeleportTo returned false is counted as being in a dungeon it
        // never entered - nothing teleports it again, and the queue managers only
        // pick up members in LFG_STATE_NONE. TeleportTo's refusals are silent (a
        // coordinate it rejects, a map the player cannot enter, a teleport already
        // in flight, a battleground map), so name what was observed first, then roll
        // the member back the way the core rolls a member out of a dungeon run
        // (LFGGroupScript::OnRemoveMember: LeaveLfg -> LFG_STATE_NONE and the group's
        // own player list) and out of the group - the state the normal join path
        // starts from, so it can be queued and teleported again.
        TC_LOG_DEBUG("lfg.teleport", "Player {} was refused the teleport into dungeon {} (map {}): it is on map {} "
            "at ({}, {}, {}), teleport state {}, in world {}. Result: {}.",
            player->GetName(), dungeon->id, dungeon->map, player->GetMapId(), player->GetPositionX(),
            player->GetPositionY(), player->GetPositionZ(), uint32(player->GetTeleportState()),
            player->IsInWorld(), error);

        // A bot can never try again - no client, no dungeon-finder eye - so for it the state *is* the strand:
        // rolling it out of the group is what returns it to LFG_STATE_NONE and lets the
        // queue manager pick it up again. A *human* normally keeps the group: the client's CMSG_LFG_TELEPORT
        // has no state precondition, so a transient refusal (jumping, falling, dead) is recoverable by
        // pressing the eye again, and dropping the member would be a worse outcome than the one this fixes.
        // The exception is a refusal by the run's own *target* (`entryRefused`): every member of this run is
        // refused the same way and pressing the eye again can never succeed, so leaving the member in a
        // group it cannot enter is exactly a stuck party - the client draws an instance
        // group it never reached, and the finder will not touch a member its state still calls "in dungeon".
        // ... but only when the refusal really leaves the member outside a run it
        // is part of. Two refusals do not:
        //  * the member already stands on the run's own map and difficulty - the
        //    state this teleport exists to reach. A member that logged in where it
        //    was saved (inside the instance) is refused the teleport to the
        //    entrance it is standing on, and rolling *that* out of the group
        //    removes a member that is already where the run wants it;
        //  * a far teleport is still in flight (`TeleportTo` refuses a second one
        //    while `WaitingForSuspendTokenResponse` / `WaitingForWorldPortAck`
        //    hold) - the acknowledgement the member's own path is waiting for
        //    lands on its next tick (`BotMgr::AcknowledgeTeleport`).
        // A bot that had just accepted a proposal is refused ("teleport state 3 ... Result: 6") and
        // would be rolled out of the group, leaving the run one short.
        // The pending teleport is only *observed* here, never cancelled. Resetting it to
        // NotTeleporting strands a far-teleporting member out of the world (removed from its old map's
        // grid by `TeleportTo`, the map pointer still the old one) with no state left for
        // `HandleMoveWorldportAck` to finish; the next `TeleportTo` to that old map then takes the
        // *near* path, `WaitingForTeleportAck` is acked, and `Map::PlayerRelocation` calls
        // `RemoveFromGrid` on a player in no grid: ASSERTION FAILED IsInGrid() (GridObject.h:32).
        bool const teleportWasPending = player->GetTeleportState() != TeleportState::NotTeleporting;

        // In the run is the group's own instance: a member refused while standing in a
        // leftover instance on the run's map is not where the run wants it.
        bool const alreadyInRun = sLFGMgr->inLfgDungeonMap(player->GetGUID(), player->GetMapId(),
            player->GetMap()->GetDifficultyID()) && IsInGroupRunInstance(player, group);

        // A falling or jumping member is refused for a state that ends by itself within
        // seconds (a hunter's Disengage, a warrior's Heroic Leap, a fall after a flying mount came off).
        // A human keeps the group and presses the eye once it has landed; a bot is kept the same way and
        // its manager presses the eye for it (below), instead of being rolled out of a run it can join
        // a moment later (which would send the run in one member short).
        bool const isBot = player->GetSession()->IsBotSession();
        char const* const transientState = error != LFG_TELEPORT_RESULT_FALLING ? nullptr
            : player->HasUnitState(UNIT_STATE_JUMPING) ? "jumping" : "falling";
        bool const botRetries = isBot && !alreadyInRun && (teleportWasPending || transientState);

        // A member whose own teleport is in flight is never rolled out (bot or human, `entryRefused` or not).
        if ((isBot || entryRefused) && !alreadyInRun && !teleportWasPending && !botRetries)
        {
            TC_LOG_DEBUG("lfg.teleport", "Rolling {} out of the group so it can be queued again.", player->GetName());
            Player::RemoveFromGroup(group, player->GetGUID(), GROUP_REMOVEMETHOD_DEFAULT);
        }
        else if (alreadyInRun || teleportWasPending || transientState)
            TC_LOG_DEBUG("lfg.teleport", "Keeping {} in the group of dungeon {}: it already stands on the run's map {} "
                "({}), its teleport was still in flight ({}) and/or it is {}, so the refused teleport stranded nothing.",
                player->GetName(), dungeon->id, player->GetMapId(), alreadyInRun, teleportWasPending,
                transientState ? transientState : "neither falling nor jumping");

        // Kept in the group is not *in the run*: nothing sends this teleport again once the member's own
        // teleport or fall is over (a bot has no eye to press), and 60 s later
        // `BotLfgMgr::CheckStuckDungeonState` calls the claim stale and disbands the group. The bot's
        // manager re-sends it from the bot's own tick once the member has settled
        // (`BotLfgMgr::RetryRefusedLfgTeleport`).
        if (botRetries)
            sBotLfgMgr->OnLfgTeleportRefused(player->GetGUID(), group->GetGUID(),
                teleportWasPending ? "teleport_pending" : transientState);
    }

    TC_LOG_DEBUG("lfg.teleport", "Player {} is being teleported in to map {} "
        "(x: {}, y: {}, z: {}) Result: {}", player->GetName(), dungeon->map,
        dungeon->x, dungeon->y, dungeon->z, error);
}

/**
   Check if dungeon can be rewarded, if any.

   @param[in]     gguid Group guid
   @param[in]     dungeonEncounters DungeonEncounter that was just completed
   @param[in]     currMap Map of the instance where encounter was completed
*/
void LFGMgr::OnDungeonEncounterDone(ObjectGuid gguid, std::span<uint32 const> dungeonEncounters, Map const* currMap)
{
    if (GetState(gguid) == LFG_STATE_FINISHED_DUNGEON) // Shouldn't happen. Do not reward multiple times
    {
        TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {} already rewarded", gguid.ToString());
        return;
    }

    uint32 gDungeonId = GetDungeon(gguid);
    LFGDungeonData const* dungeonDone = GetLFGDungeon(gDungeonId);
    if (!dungeonDone)
    {
        TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {} completed DungeonEncounter {} in no queued dungeon (dungeon {})", gguid.ToString(),
            dungeonEncounters.empty() ? 0u : dungeonEncounters.front(), gDungeonId);
        return;
    }
    // LFGDungeons can point to a DungeonEncounter from any difficulty so we need this kind of lenient check
    if (!std::ranges::contains(dungeonEncounters, dungeonDone->finalDungeonEncounterId))
    {
        TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {} completed DungeonEncounter {}, dungeon {} finishes on {}", gguid.ToString(),
            dungeonEncounters.empty() ? 0u : dungeonEncounters.front(), gDungeonId, dungeonDone->finalDungeonEncounterId);
        return;
    }

    FinishDungeon(gguid, gDungeonId, currMap);
}

/**
   Finish a dungeon and give reward, if any.

   @param[in]     gguid Group guid
   @param[in]     dungeonId Dungeonid
*/
void LFGMgr::FinishDungeon(ObjectGuid gguid, const uint32 dungeonId, Map const* currMap)
{
    uint32 gDungeonId = GetDungeon(gguid);
    if (gDungeonId != dungeonId)
    {
        TC_LOG_DEBUG("lfg.dungeon.finish", "Group {} finished dungeon {} but queued for {}", gguid.ToString(), dungeonId, gDungeonId);
        return;
    }

    if (GetState(gguid) == LFG_STATE_FINISHED_DUNGEON) // Shouldn't happen. Do not reward multiple times
    {
        TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {} already rewarded", gguid.ToString());
        return;
    }

    SetState(gguid, LFG_STATE_FINISHED_DUNGEON);

    GuidSet const& players = GetPlayers(gguid);
    for (GuidSet::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        ObjectGuid guid = (*it);
        if (GetState(guid) == LFG_STATE_FINISHED_DUNGEON)
        {
            TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {}, Player: {} already rewarded", gguid.ToString(), guid.ToString());
            continue;
        }

        uint32 rDungeonId = 0;
        LfgDungeonSet const& dungeons = GetSelectedDungeons(guid);
        if (!dungeons.empty())
            rDungeonId = (*dungeons.begin());

        SetState(guid, LFG_STATE_FINISHED_DUNGEON);

        // Give rewards only if its a random dungeon
        LFGDungeonData const* dungeon = GetLFGDungeon(rDungeonId);

        // A raid finder wing is queued by its own id (there is no random entry for it), and it is
        // rewarded from that id's `lfg_dungeon_rewards` row when it has one.
        if (!dungeon || (dungeon->type != LFG_TYPE_RANDOM && !dungeon->seasonal && !dungeon->IsRaidFinder()))
        {
            TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {}, Player: {} dungeon {} is not random or seasonal", gguid.ToString(), guid.ToString(), rDungeonId);
            continue;
        }

        Player* player = ObjectAccessor::FindPlayer(guid);
        if (!player)
        {
            TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {}, Player: {} not found in world", gguid.ToString(), guid.ToString());
            continue;
        }

        if (player->FindMap() != currMap)
        {
            TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {}, Player: {} is in a different map", gguid.ToString(), guid.ToString());
            continue;
        }

        player->RemoveAurasDueToSpell(LFG_SPELL_DUNGEON_COOLDOWN);

        LFGDungeonData const* dungeonDone = GetLFGDungeon(dungeonId);
        uint32 mapId = dungeonDone ? uint32(dungeonDone->map) : 0;

        if (player->GetMapId() != mapId)
        {
            TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {}, Player: {} is in map {} and should be in {} to get reward", gguid.ToString(), guid.ToString(), player->GetMapId(), mapId);
            continue;
        }

        player->UpdateCriteria(CriteriaType::CompletedLFGDungeon, 1);

        // Update achievements
        if (dungeon->difficulty == DIFFICULTY_HEROIC)
        {
            uint8 lfdRandomPlayers = 0;
            if (uint8 numParty = PlayersStore[guid].GetNumberOfPartyMembersAtJoin())
                lfdRandomPlayers = 5 - numParty;
            else
                lfdRandomPlayers = 4;
            player->UpdateCriteria(CriteriaType::CompletedLFGDungeonWithStrangers, lfdRandomPlayers);
        }

        LfgReward const* reward = GetRandomDungeonReward(rDungeonId, player->GetLevel());
        if (!reward)
        {
            TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {}, Player: {} done dungeon {}, no lfg_dungeon_rewards row for dungeon {} at level {}.",
                gguid.ToString(), guid.ToString(), GetDungeon(gguid), rDungeonId, player->GetLevel());
            continue;
        }

        bool done = false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(reward->firstQuest);
        if (!quest)
            continue;

        // if we can take the quest, means that we haven't done this kind of "run", IE: First Heroic Random of Day.
        if (player->CanRewardQuest(quest, false))
            player->RewardQuest(quest, LootItemType::Item, 0, nullptr, false);
        else
        {
            done = true;
            quest = sObjectMgr->GetQuestTemplate(reward->otherQuest);
            if (!quest)
                continue;
            // we give reward without informing client (retail does this)
            player->RewardQuest(quest, LootItemType::Item, 0, nullptr, false);
        }

        // Give rewards
        TC_LOG_DEBUG("lfg.dungeon.finish", "Group: {}, Player: {} done dungeon {}, {} previously done.", gguid.ToString(), guid.ToString(), GetDungeon(gguid), done ? " " : " not");
        LfgPlayerRewardData data = LfgPlayerRewardData(dungeon->Entry(), GetDungeon(gguid, false), done, quest);
        player->GetSession()->SendLfgPlayerReward(data);
    }
}

// --------------------------------------------------------------------------//
// Auxiliar Functions
// --------------------------------------------------------------------------//

/**
   Get the dungeon list that can be done given a random dungeon entry.

   @param[in]     randomdungeon Random dungeon id (if value = 0 will return all dungeons)
   @returns Set of dungeons that can be done.
*/
LfgDungeonSet const& LFGMgr::GetDungeonsByRandom(uint32 randomdungeon)
{
    LFGDungeonData const* dungeon = GetLFGDungeon(randomdungeon);
    uint32 group = dungeon ? dungeon->group : 0;
    return CachedDungeonMapStore[group];
}

/**
   Get the reward of a given random dungeon at a certain level

   @param[in]     dungeon dungeon id
   @param[in]     level Player level
   @returns Reward
*/
LfgReward const* LFGMgr::GetRandomDungeonReward(uint32 dungeon, uint8 level)
{
    LfgReward const* rew = nullptr;
    LfgRewardContainerBounds bounds = RewardMapStore.equal_range(dungeon & 0x00FFFFFF);
    for (LfgRewardContainer::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
    {
        rew = itr->second;
        // ordered properly at loading
        if (itr->second->maxLevel >= level)
            break;
    }

    return rew;
}

/**
   Given a Dungeon id returns the dungeon Type

   @param[in]     dungeon dungeon id
   @returns Dungeon type
*/
LfgType LFGMgr::GetDungeonType(uint32 dungeonId)
{
    LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
    if (!dungeon)
        return LFG_TYPE_NONE;

    return LfgType(dungeon->type);
}

LfgState LFGMgr::GetState(ObjectGuid guid)
{
    // Read-only: find(), never operator[]. operator[] default-constructs AND
    // inserts an entry for any guid it does not know, so calling this getter on
    // an entity that is not in LFG silently leaks a junk LfgPlayerData /
    // LfgGroupData into the store - it bloats the map, makes every later
    // LFGMgr::Update pass walk the junk, and logs a bogus TRACE line. Entries are
    // created explicitly by SetState on the real join path, so absent == NONE is
    // the correct answer here - and the one a fleet-wide poll (every bot, most of
    // them not in LFG) depends on.
    LfgState state = LFG_STATE_NONE;
    if (guid.IsParty())
    {
        if (LfgGroupDataContainer::iterator it = GroupsStore.find(guid); it != GroupsStore.end())
            state = it->second.GetState();
        TC_LOG_TRACE("lfg.data.group.state.get", "Group: {}, State: {}", guid.ToString(), GetStateString(state));
    }
    else
    {
        if (LfgPlayerDataContainer::iterator it = PlayersStore.find(guid); it != PlayersStore.end())
            state = it->second.GetState();
        TC_LOG_TRACE("lfg.data.player.state.get", "Player: {}, State: {}", guid.ToString(), GetStateString(state));
    }

    return state;
}

LfgState LFGMgr::GetOldState(ObjectGuid guid)
{
    LfgState state = LFG_STATE_NONE;                       // read-only, see GetState
    if (guid.IsParty())
    {
        if (LfgGroupDataContainer::iterator it = GroupsStore.find(guid); it != GroupsStore.end())
            state = it->second.GetOldState();
        TC_LOG_TRACE("lfg.data.group.oldstate.get", "Group: {}, Old state: {}", guid.ToString(), state);
    }
    else
    {
        if (LfgPlayerDataContainer::iterator it = PlayersStore.find(guid); it != PlayersStore.end())
            state = it->second.GetOldState();
        TC_LOG_TRACE("lfg.data.player.oldstate.get", "Player: {}, Old state: {}", guid.ToString(), state);
    }

    return state;
}

bool LFGMgr::IsVoteKickActive(ObjectGuid gguid)
{
    ASSERT(gguid.IsParty());

    bool active = false;                                   // read-only, see GetState
    if (LfgGroupDataContainer::iterator it = GroupsStore.find(gguid); it != GroupsStore.end())
        active = it->second.IsVoteKickActive();
    TC_LOG_TRACE("lfg.data.group.votekick.get", "Group: {}, Active: {}", gguid.ToString(), active);

    return active;
}

uint32 LFGMgr::GetDungeon(ObjectGuid guid, bool asId /*= true */)
{
    // Read-only: a miss is the default-constructed LfgGroupData (no dungeon), no entry is inserted.
    uint32 dungeon = 0;
    if (LfgGroupDataContainer::const_iterator it = GroupsStore.find(guid); it != GroupsStore.end())
        dungeon = it->second.GetDungeon(asId);
    TC_LOG_TRACE("lfg.data.group.dungeon.get", "Group: {}, asId: {}, Dungeon: {}", guid.ToString(), asId, dungeon);
    return dungeon;
}

uint32 LFGMgr::GetDungeonMapId(ObjectGuid guid)
{
    uint32 dungeonId = 0;
    if (LfgGroupDataContainer::const_iterator it = GroupsStore.find(guid); it != GroupsStore.end())
        dungeonId = it->second.GetDungeon(true);
    uint32 mapId = 0;
    if (dungeonId)
        if (LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId))
            mapId = dungeon->map;

    TC_LOG_TRACE("lfg.data.group.dungeon.map", "Group: {}, MapId: {} (DungeonId: {})", guid.ToString(), mapId, dungeonId);

    return mapId;
}

uint8 LFGMgr::GetRoles(ObjectGuid guid)
{
    // Read-only, see GetState: operator[] would insert a junk LfgPlayerData for a
    // guid that is not using the finder, and a fleet-wide poll (every bot, most
    // of them not queued) is exactly the caller that must not do that. The
    // default-constructed LfgPlayerData answers PLAYER_ROLE_NONE, which is what
    // an absent entry means.
    // Every rule that tells a tank from the others asks, so the last answers of a thread are held until a role is set or dropped.
    struct Asked { ObjectGuid Guid; uint32 Changes = 0; uint8 Roles = PLAYER_ROLE_NONE; };
    thread_local std::array<Asked, 256> asked;
    uint32 const changes = PlayerRoleChanges.load(std::memory_order_acquire);
    Asked& last = asked[guid.GetRawValue(0) % asked.size()];
    if (last.Changes == changes && last.Guid == guid)
        return last.Roles;

    uint8 roles = PLAYER_ROLE_NONE;
    if (LfgPlayerDataContainer::iterator it = PlayersStore.find(guid); it != PlayersStore.end())
        roles = it->second.GetRoles();
    TC_LOG_TRACE("lfg.data.player.role.get", "Player: {}, Role: {}", guid.ToString(), roles);
    last = { guid, changes, roles };
    return roles;
}

LfgDungeonSet const& LFGMgr::GetSelectedDungeons(ObjectGuid guid)
{
    // Read-only, see GetRoles. The empty set is a function-local static so the
    // reference stays valid for a guid with no entry (the callers copy it or read
    // it inline).
    static LfgDungeonSet const empty;
    LfgPlayerDataContainer::iterator it = PlayersStore.find(guid);
    if (it == PlayersStore.end())
    {
        TC_LOG_TRACE("lfg.data.player.dungeons.selected.get", "Player: {}, Selected Dungeons: none", guid.ToString());
        return empty;
    }

    TC_LOG_TRACE("lfg.data.player.dungeons.selected.get", "Player: {}, Selected Dungeons: {}", guid.ToString(),
        ConcatenateDungeons(it->second.GetSelectedDungeons()));
    return it->second.GetSelectedDungeons();
}

LfgQueueData const* LFGMgr::FindQueueDataForPlayer(ObjectGuid guid) const
{
    // A queue entry is keyed by the guid a join stored it under: the player for a
    // solo join, the group for a group join (LFGQueue::FindQueueData resolves the
    // latter from the entry's role map). The queues themselves are per team.
    for (LfgQueueContainer::const_iterator it = QueuesStore.begin(); it != QueuesStore.end(); ++it)
        if (LfgQueueData const* queue = it->second.FindQueueData(guid))
            return queue;

    return nullptr;
}

LfgDungeonSet const& LFGMgr::GetQueuedDungeons(ObjectGuid guid) const
{
    static LfgDungeonSet const empty;
    if (LfgQueueData const* queue = FindQueueDataForPlayer(guid))
        return queue->dungeons;

    return empty;
}

LfgRolesMap const& LFGMgr::GetQueuedRoles(ObjectGuid guid) const
{
    static LfgRolesMap const empty;
    if (LfgQueueData const* queue = FindQueueDataForPlayer(guid))
        return queue->roles;

    return empty;
}

uint32 LFGMgr::GetSelectedRandomDungeon(ObjectGuid guid)
{
    if (GetState(guid) != LFG_STATE_NONE)
    {
        LfgDungeonSet const& dungeons = GetSelectedDungeons(guid);
        if (!dungeons.empty())
        {
            LFGDungeonData const* dungeon = GetLFGDungeon(*dungeons.begin());
            if (dungeon && dungeon->type == LFG_TYPE_RANDOM)
                return *dungeons.begin();
        }
    }

    return 0;
}

LFGMgr::LockContext LFGMgr::MakeLockContext(Player* player) const
{
    LockContext context;
    context.Subject = player;
    context.Level = player->GetLevel();
    context.Expansion = player->GetSession()->GetExpansion();
    context.DenyJoin = !player->GetSession()->HasPermission(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER);
    // A staged bot wears a loadout a stage file chose (a logged player's gear); with the option on, the finder's
    // item level requirement does not lock it out. A player's session is always held to the requirement.
    context.SkipItemLevel = player->GetSession()->IsBotSession() && sBotPoolMgr->IsBotStaged(player->GetGUID())
        && sConfigMgr->GetBoolDefault("Bot.Stage.SkipFinderItemLevel", false);
    return context;
}

uint32 LFGMgr::GetDungeonLockStatus(LockContext const& context, LFGDungeonData const* dungeon, uint16 requiredItemLevel)
{
    Player* player = context.Subject;
    ObjectGuid const guid = player->GetGUID();
    uint8 const level = context.Level;
    uint8 const expansion = context.Expansion;
    bool const denyJoin = context.DenyJoin;
    bool const skipItemLevel = context.SkipItemLevel;

    if (denyJoin)
        return LFG_LOCKSTATUS_RAID_LOCKED;
    if (dungeon->expansion > expansion)
        return LFG_LOCKSTATUS_INSUFFICIENT_EXPANSION;
    if (dungeon->map != uint32(-1))
    {
        // A dungeon the loader could not resolve an entrance for keeps the table's (0,0,0)
        // sentinel (see `LoadLFGDungeons`): the finder cannot teleport a run in, so it must
        // read as locked rather than be offered and then refused after the group formed.
        if (dungeon->x == 0.0f && dungeon->y == 0.0f && dungeon->z == 0.0f)
            return LFG_LOCKSTATUS_HAS_RESTRICTION;

        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_MAP, dungeon->map, player))
            return LFG_LOCKSTATUS_NOT_IN_SEASON;
        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_LFG_MAP, dungeon->map, player))
            return LFG_LOCKSTATUS_RAID_LOCKED;
        // A raid finder lock is a loot lockout per encounter, not an entry lock: the wing stays joinable.
        if (!dungeon->IsRaidFinder() && sInstanceLockMgr.FindActiveInstanceLock(guid, { dungeon->map, Difficulty(dungeon->difficulty) }))
            return LFG_LOCKSTATUS_RAID_LOCKED;

        // Every gate the *teleport* applies belongs here too. `MakeNewGroup` sets the group's
        // difficulty from this dungeon and `Player::TeleportTo` then asks `Map::PlayerCannotEnter`
        // -> `Player::Satisfy`, which refuses a MapDifficulty whose MapDifficultyXCondition the
        // player does not meet (the client's "You must be at least level 45 to enter Eye of
        // Azshara on Heroic difficulty."). Without this check the finder accepts such a queue, forms the group and tells the client
        // the dungeon is ready, and the refusal lands at the teleport, after the point
        // where the client can still leave cleanly. Mirror `Player::Satisfy`
        // exactly: the downscaled MapDifficulty of the dungeon's own difficulty, and each of its
        // conditions. The client has no lock status for "a map-difficulty condition", so the
        // blacklist slot carries the generic "you do not meet the requirements" one.
        if (MapDifficultyEntry const* mapDiff = sDB2Manager.GetDownscaledMapDifficultyData(dungeon->map, Difficulty(dungeon->difficulty)))
            if (DB2Manager::MapDifficultyConditionsContainer const* conditions = sDB2Manager.GetMapDifficultyConditions(mapDiff->ID))
                for (auto&& condition : *conditions)
                    if (!ConditionMgr::IsPlayerMeetingCondition(player, condition.second->ID))
                        return LFG_LOCKSTATUS_HAS_RESTRICTION;
    }

    // The row's own PlayerCondition: the seasonal split of a Heroic queue (a Season 1 row and its
    // Season 2 copy over the same map, each gated by a time-event WorldStateExpression) and the
    // Mythic rows' condition. A row the player does not meet is not offered.
    if (dungeon->requiredPlayerConditionId && !ConditionMgr::IsPlayerMeetingCondition(player, dungeon->requiredPlayerConditionId))
    {
        TC_LOG_DEBUG("lfg.data.player.dungeons.locked.get", "Player: {} (level {}), dungeon {} ({}, difficulty {}) locked by its RequiredPlayerConditionId {}",
            guid.ToString(), uint32(level), dungeon->id, dungeon->name, uint32(dungeon->difficulty), dungeon->requiredPlayerConditionId);
        return LFG_LOCKSTATUS_NOT_IN_SEASON;
    }

    // A Chromie Time timeline restricts the finder to the eras it covers.
    if (uint32 chromieTimeExpansionMask = uint32(player->m_playerData->CtrOptions->ChromieTimeExpansionMask))
        if (!(chromieTimeExpansionMask & (1u << dungeon->expansion)))
            return LFG_LOCKSTATUS_HAS_RESTRICTION;

    if (Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(dungeon->contentTuningId, player->m_playerData->CtrOptions->ConditionalFlags))
    {
        if (std::max<int32>(levels->MinLevel, LFG_MIN_PLAYER_LEVEL) > int32(level))
            return LFG_LOCKSTATUS_TOO_LOW_LEVEL;
        if (levels->MaxLevel < level)
            return LFG_LOCKSTATUS_TOO_HIGH_LEVEL;
    }
    if (dungeon->seasonal && !IsSeasonActive(dungeon->id))
        return LFG_LOCKSTATUS_NOT_IN_SEASON;
    if (requiredItemLevel && !skipItemLevel && float(requiredItemLevel) > player->GetAverageItemLevel())
        return LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE;
    if (AccessRequirement const* ar = sObjectMgr->GetAccessRequirement(dungeon->map, Difficulty(dungeon->difficulty)))
    {
        if (ar->achievement && !player->HasAchieved(ar->achievement))
            return LFG_LOCKSTATUS_MISSING_ACHIEVEMENT;
        if (player->GetTeam() == ALLIANCE && ar->quest_A && !player->GetQuestRewardStatus(ar->quest_A))
            return LFG_LOCKSTATUS_QUEST_NOT_COMPLETED;
        if (player->GetTeam() == HORDE && ar->quest_H && !player->GetQuestRewardStatus(ar->quest_H))
            return LFG_LOCKSTATUS_QUEST_NOT_COMPLETED;

        if (ar->item)
        {
            if (!player->HasItemCount(ar->item) && (!ar->item2 || !player->HasItemCount(ar->item2)))
                return LFG_LOCKSTATUS_MISSING_ITEM;
        }
        else if (ar->item2 && !player->HasItemCount(ar->item2))
            return LFG_LOCKSTATUS_MISSING_ITEM;
    }

    /* @todo VoA closed if WG is not under team control (LFG_LOCKSTATUS_RAID_LOCKED)
    lockData = LFG_LOCKSTATUS_TOO_HIGH_GEAR_SCORE;
    lockData = LFG_LOCKSTATUS_ATTUNEMENT_TOO_LOW_LEVEL;
    lockData = LFG_LOCKSTATUS_ATTUNEMENT_TOO_HIGH_LEVEL;
    */
    return 0;
}

LfgLockMap LFGMgr::GetLockedDungeons(ObjectGuid guid)
{
    TC_LOG_TRACE("lfg.data.player.dungeons.locked.get", "Player: {}, LockedDungeons.", guid.ToString());
    LfgLockMap lock;
    Player* player = ObjectAccessor::FindConnectedPlayer(guid);
    if (!player)
    {
        TC_LOG_WARN("lfg.data.player.dungeons.locked.get", "Player: {} not ingame while retrieving his LockedDungeons.", guid.ToString());
        return lock;
    }

    LockContext const context = MakeLockContext(player);
    LfgDungeonSet const& dungeons = GetDungeonsByRandom(0);

    for (LfgDungeonSet::const_iterator it = dungeons.begin(); it != dungeons.end(); ++it)
    {
        LFGDungeonData const* dungeon = GetLFGDungeon(*it);
        if (!dungeon) // should never happen - We provide a list from sLfgDungeonsStore
            continue;

        uint16 const requiredItemLevel = GetRequiredItemLevel(dungeon->id);
        if (uint32 lockStatus = GetDungeonLockStatus(context, dungeon, requiredItemLevel))
            lock[dungeon->Entry()] = LfgLockInfoData(lockStatus, requiredItemLevel, player->GetAverageItemLevel());
    }

    return lock;
}

Optional<LfgLockInfoData> LFGMgr::GetDungeonLock(ObjectGuid guid, uint32 dungeonId)
{
    Player* player = ObjectAccessor::FindConnectedPlayer(guid);
    if (!player)
        return {};

    // `GetLockedDungeons` walks the group-0 set, which holds every loaded dungeon: one dungeon is the same test.
    LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
    if (!dungeon)
        return {};

    LockContext const context = MakeLockContext(player);
    uint16 const requiredItemLevel = GetRequiredItemLevel(dungeon->id);
    if (uint32 lockStatus = GetDungeonLockStatus(context, dungeon, requiredItemLevel))
        return LfgLockInfoData(lockStatus, requiredItemLevel, player->GetAverageItemLevel());

    return {};
}

uint16 LFGMgr::GetRequiredItemLevel(uint32 dungeonId)
{
    LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
    if (!dungeon)
        return 0;

    uint16 required = std::max(dungeon->minGear, dungeon->requiredItemLevel);
    if (dungeon->difficulty == DIFFICULTY_HEROIC)
        if (MythicPlusSeasonEntry const* season = sDB2Manager.GetActiveMythicPlusSeason())
            if (season->ExpansionLevel == int32(dungeon->expansion) && season->HeroicLFGDungeonMinGear > 0)
                required = std::max<uint16>(required, uint16(season->HeroicLFGDungeonMinGear));

    return required;
}

uint32 LFGMgr::GetRequiredPlayerCondition(uint32 dungeonId)
{
    LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId);
    return dungeon ? dungeon->requiredPlayerConditionId : 0;
}

uint8 LFGMgr::GetKicksLeft(ObjectGuid guid)
{
    // A miss is the default-constructed LfgGroupData value.
    uint8 kicks = LFG_GROUP_MAX_KICKS;
    if (LfgGroupDataContainer::const_iterator it = GroupsStore.find(guid); it != GroupsStore.end())
        kicks = it->second.GetKicksLeft();
    TC_LOG_TRACE("lfg.data.group.kickleft.get", "Group: {}, Kicks left: {}", guid.ToString(), kicks);
    return kicks;
}

void LFGMgr::RestoreState(ObjectGuid guid, char const* debugMsg)
{
    if (guid.IsParty())
    {
        LfgGroupData& data = GroupsStore[guid];
        TC_LOG_TRACE("lfg.data.group.state.restore", "Group: {} ({}), State: {}, Old state: {}",
            guid.ToString(), debugMsg, GetStateString(data.GetState()),
            GetStateString(data.GetOldState()));

        data.RestoreState();
    }
    else
    {
        LfgPlayerData& data = PlayersStore[guid];
        TC_LOG_TRACE("lfg.data.player.state.restore", "Player: {} ({}), State: {}, Old state: {}",
            guid.ToString(), debugMsg, GetStateString(data.GetState()),
            GetStateString(data.GetOldState()));

        data.RestoreState();
    }
}

void LFGMgr::SetState(ObjectGuid guid, LfgState state)
{
    if (guid.IsParty())
    {
        LfgGroupData& data = GroupsStore[guid];
        TC_LOG_TRACE("lfg.data.group.state.set", "Group: {}, New state: {}, Previous: {}, Old state: {}",
            guid.ToString(), GetStateString(state), GetStateString(data.GetState()),
            GetStateString(data.GetOldState()));

        data.SetState(state);
    }
    else
    {
        LfgPlayerData& data = PlayersStore[guid];
        TC_LOG_TRACE("lfg.data.player.state.set", "Player: {}, New state: {}, Previous: {}, OldState: {}",
            guid.ToString(), GetStateString(state), GetStateString(data.GetState()),
            GetStateString(data.GetOldState()));

        data.SetState(state);
    }
}

void LFGMgr::SetVoteKick(ObjectGuid gguid, bool active)
{
    ASSERT(gguid.IsParty());

    LfgGroupData& data = GroupsStore[gguid];
    TC_LOG_TRACE("lfg.data.group.votekick.set", "Group: {}, New state: {}, Previous: {}",
        gguid.ToString(), active, data.IsVoteKickActive());

    data.SetVoteKick(active);
}

void LFGMgr::SetDungeon(ObjectGuid guid, uint32 dungeon)
{
    TC_LOG_TRACE("lfg.data.group.dungeon.set", "Group: {}, Dungeon: {}", guid.ToString(), dungeon);
    GroupsStore[guid].SetDungeon(dungeon);
}

void LFGMgr::SetRoles(ObjectGuid guid, uint8 roles)
{
    TC_LOG_TRACE("lfg.data.player.role.set", "Player: {}, Roles: {}", guid.ToString(), roles);
    PlayersStore[guid].SetRoles(roles);
    PlayerRoleChanges.fetch_add(1, std::memory_order_acq_rel);
}

void LFGMgr::SetSelectedDungeons(ObjectGuid guid, LfgDungeonSet const& dungeons)
{
    TC_LOG_TRACE("lfg.data.player.dungeon.selected.set", "Player: {}, Dungeons: {}", guid.ToString(), ConcatenateDungeons(dungeons));
    PlayersStore[guid].SetSelectedDungeons(dungeons);
}

void LFGMgr::DecreaseKicksLeft(ObjectGuid guid)
{
    GroupsStore[guid].DecreaseKicksLeft();
    TC_LOG_TRACE("lfg.data.group.kicksleft.decrease", "Group: {}, Kicks: {}", guid.ToString(), GroupsStore[guid].GetKicksLeft());
}

void LFGMgr::SetTicket(ObjectGuid guid, WorldPackets::LFG::RideTicket const& ticket)
{
    PlayersStore[guid].SetTicket(ticket);
}

void LFGMgr::RemovePlayerData(ObjectGuid guid)
{
    TC_LOG_TRACE("lfg.data.player.remove", "Player: {}", guid.ToString());
    LfgPlayerDataContainer::iterator it = PlayersStore.find(guid);
    if (it != PlayersStore.end())
    {
        PlayersStore.erase(it);
        PlayerRoleChanges.fetch_add(1, std::memory_order_acq_rel);
    }
}

void LFGMgr::RemoveGroupData(ObjectGuid guid)
{
    TC_LOG_TRACE("lfg.data.group.remove", "Group: {}", guid.ToString());
    LfgGroupDataContainer::iterator it = GroupsStore.find(guid);
    if (it == GroupsStore.end())
        return;

    LfgState state = GetState(guid);
    // If group is being formed after proposal success do nothing more
    GuidSet const& players = it->second.GetPlayers();
    for (ObjectGuid playerGUID : players)
    {
        SetGroup(playerGUID, ObjectGuid::Empty);
        if (state != LFG_STATE_PROPOSAL)
        {
            SetState(playerGUID, LFG_STATE_NONE);
            SendLfgUpdateStatus(playerGUID, LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE), true);
        }
    }
    GroupsStore.erase(it);
}

uint8 LFGMgr::GetTeam(ObjectGuid guid)
{
    uint8 team = 0;
    if (LfgPlayerDataContainer::const_iterator it = PlayersStore.find(guid); it != PlayersStore.end())
        team = it->second.GetTeam();
    TC_LOG_TRACE("lfg.data.player.team.get", "Player: {}, Team: {}", guid.ToString(), team);
    return team;
}

uint8 LFGMgr::FilterClassRoles(Player* player, uint8 roles)
{
    uint8 allowedRoles = PLAYER_ROLE_LEADER;
    for (uint32 i = 0; i < MAX_SPECIALIZATIONS; ++i)
        if (ChrSpecializationEntry const* specialization = sDB2Manager.GetChrSpecializationByIndex(player->GetClass(), i))
            allowedRoles |= 1 << (specialization->Role + 1);

    return roles & allowedRoles;
}

uint8 LFGMgr::RemovePlayerFromGroup(ObjectGuid gguid, ObjectGuid guid)
{
    return GroupsStore[gguid].RemovePlayer(guid);
}

void LFGMgr::AddPlayerToGroup(ObjectGuid gguid, ObjectGuid guid)
{
    GroupsStore[gguid].AddPlayer(guid);
}

void LFGMgr::SetLeader(ObjectGuid gguid, ObjectGuid leader)
{
    GroupsStore[gguid].SetLeader(leader);
}

void LFGMgr::SetTeam(ObjectGuid guid, uint8 team)
{
    if (sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP))
        team = 0;

    PlayersStore[guid].SetTeam(team);
}

ObjectGuid LFGMgr::GetGroup(ObjectGuid guid)
{
    LfgPlayerDataContainer::const_iterator it = PlayersStore.find(guid);
    return it != PlayersStore.end() ? it->second.GetGroup() : ObjectGuid::Empty;
}

void LFGMgr::SetGroup(ObjectGuid guid, ObjectGuid group)
{
    PlayersStore[guid].SetGroup(group);
}

GuidSet const& LFGMgr::GetPlayers(ObjectGuid guid)
{
    static GuidSet const emptyPlayers;
    LfgGroupDataContainer::const_iterator it = GroupsStore.find(guid);
    return it != GroupsStore.end() ? it->second.GetPlayers() : emptyPlayers;
}

uint8 LFGMgr::GetPlayerCount(ObjectGuid guid)
{
    LfgGroupDataContainer::const_iterator it = GroupsStore.find(guid);
    return it != GroupsStore.end() ? it->second.GetPlayerCount() : uint8(0);
}

ObjectGuid LFGMgr::GetLeader(ObjectGuid guid)
{
    LfgGroupDataContainer::const_iterator it = GroupsStore.find(guid);
    return it != GroupsStore.end() ? it->second.GetLeader() : ObjectGuid::Empty;
}

bool LFGMgr::HasIgnore(ObjectGuid guid1, ObjectGuid guid2)
{
    Player* plr1 = ObjectAccessor::FindConnectedPlayer(guid1);
    Player* plr2 = ObjectAccessor::FindConnectedPlayer(guid2);
    return plr1 && plr2
        && (plr1->GetSocial()->HasIgnore(guid2, plr2->GetSession()->GetAccountGUID())
            || plr2->GetSocial()->HasIgnore(guid1, plr1->GetSession()->GetAccountGUID()));
}

void LFGMgr::SendLfgRoleChosen(ObjectGuid guid, ObjectGuid pguid, uint8 roles)
{
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
        player->GetSession()->SendLfgRoleChosen(pguid, roles);
}

void LFGMgr::SendLfgRoleCheckUpdate(ObjectGuid guid, LfgRoleCheck const& roleCheck)
{
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
        player->GetSession()->SendLfgRoleCheckUpdate(roleCheck);
}

void LFGMgr::SendLfgUpdateStatus(ObjectGuid guid, LfgUpdateData const& data, bool party)
{
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
        player->GetSession()->SendLfgUpdateStatus(data, party);
}

void LFGMgr::SendLfgJoinResult(ObjectGuid guid, LfgJoinResultData const& data)
{
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
        player->GetSession()->SendLfgJoinResult(data);
}

void LFGMgr::SendLfgBootProposalUpdate(ObjectGuid guid, LfgPlayerBoot const& boot)
{
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
        player->GetSession()->SendLfgBootProposalUpdate(boot);
}

void LFGMgr::SendLfgUpdateProposal(ObjectGuid guid, LfgProposal const& proposal)
{
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
        player->GetSession()->SendLfgUpdateProposal(proposal);
}

void LFGMgr::SendLfgQueueStatus(ObjectGuid guid, LfgQueueStatusData const& data)
{
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
        player->GetSession()->SendLfgQueueStatus(data);
}

bool LFGMgr::IsLfgGroup(ObjectGuid guid)
{
    if (guid.IsEmpty() || !guid.IsParty())
        return false;
    LfgGroupDataContainer::iterator it = GroupsStore.find(guid);
    return it != GroupsStore.end() && it->second.IsLfgGroup();
}

uint8 LFGMgr::GetQueueId(ObjectGuid guid)
{
    if (guid.IsParty())
    {
        GuidSet const& players = GetPlayers(guid);
        ObjectGuid pguid = players.empty() ? ObjectGuid::Empty : (*players.begin());
        if (!pguid.IsEmpty())
            return GetTeam(pguid);
    }

    return GetTeam(guid);
}

LFGQueue& LFGMgr::GetQueue(ObjectGuid guid)
{
    uint8 queueId = GetQueueId(guid);
    return QueuesStore[queueId];
}

bool LFGMgr::AllQueued(GuidList const& check)
{
    if (check.empty())
        return false;

    for (GuidList::const_iterator it = check.begin(); it != check.end(); ++it)
    {
        LfgState state = GetState(*it);
        if (state != LFG_STATE_QUEUED)
        {
            if (state != LFG_STATE_PROPOSAL)
                TC_LOG_DEBUG("lfg.allqueued", "Unexpected state found while trying to form new group. Guid: {}, State: {}", (*it).ToString(), GetStateString(state));

            return false;
        }
    }
    return true;
}

time_t LFGMgr::GetQueueJoinTime(ObjectGuid guid)
{
    uint8 queueId = GetQueueId(guid);
    LfgQueueContainer::const_iterator itr = QueuesStore.find(queueId);
    if (itr != QueuesStore.end())
        return itr->second.GetJoinTime(guid);

    return 0;
}

// Only for debugging purposes
void LFGMgr::Clean()
{
    // `.lfg clean` is the core's own "reset the finder" escape hatch, and its only caller is the
    // debug command that reports success. Clearing just the queue objects left every *state* the
    // stuck state lives in untouched: `PlayersStore`/`GroupsStore` kept the player in LFG_STATE_DUNGEON
    // and no status packet was sent, so the client stayed in the queue view with `Leave Queue`
    // disabled and only a relog cleared it. Reset the state *and* tell the client,
    // the way every other removal path does.
    SessionMap const& sessions = sWorld->GetAllSessions();
    for (SessionMap::const_iterator it = sessions.begin(); it != sessions.end(); ++it)
    {
        if (!it->second)
            continue;

        Player* player = it->second->GetPlayer();
        if (!player || !player->IsInWorld())
            continue;

        ObjectGuid guid = player->GetGUID();
        if (GetState(guid) == LFG_STATE_NONE && GetGroup(guid).IsEmpty())
            continue;

        bool const party = player->GetGroup() != nullptr;
        SetState(guid, LFG_STATE_NONE);
        SetGroup(guid, ObjectGuid::Empty);
        it->second->SendLfgUpdateStatus(LfgUpdateData(LFG_UPDATETYPE_REMOVED_FROM_QUEUE), party);
    }

    QueuesStore.clear();
    ProposalsStore.clear();
    RoleChecksStore.clear();
    BootsStore.clear();
    GroupsStore.clear();
    PlayersStore.clear();
    PlayerRoleChanges.fetch_add(1, std::memory_order_acq_rel);
}

bool LFGMgr::isOptionEnabled(uint32 option)
{
    return (m_options & option) != 0;
}

uint32 LFGMgr::GetOptions()
{
    return m_options;
}

void LFGMgr::SetOptions(uint32 options)
{
    m_options = options;
}

LfgUpdateData LFGMgr::GetLfgStatus(ObjectGuid guid)
{
    LfgPlayerData& playerData = PlayersStore[guid];
    return LfgUpdateData(LFG_UPDATETYPE_UPDATE_STATUS, playerData.GetState(), playerData.GetSelectedDungeons());
}

bool LFGMgr::IsSeasonActive(uint32 dungeonId)
{
    switch (dungeonId)
    {
        case 285: // The Headless Horseman
            return IsHolidayActive(HOLIDAY_HALLOWS_END);
        case 286: // The Frost Lord Ahune
            return IsHolidayActive(HOLIDAY_MIDSUMMER_FIRE_FESTIVAL);
        case 287: // Coren Direbrew
            return IsHolidayActive(HOLIDAY_BREWFEST);
        case 288: // The Crown Chemical Co.
            return IsHolidayActive(HOLIDAY_LOVE_IS_IN_THE_AIR);
    }
    return false;
}

std::string LFGMgr::DumpQueueInfo(bool full)
{
    uint32 size = uint32(QueuesStore.size());
    std::ostringstream o;

    o << "Number of Queues: " << size << "\n";
    for (LfgQueueContainer::const_iterator itr = QueuesStore.begin(); itr != QueuesStore.end(); ++itr)
    {
        std::string const& queued = itr->second.DumpQueueInfo();
        std::string const& compatibles = itr->second.DumpCompatibleInfo(full);
        o << queued << compatibles;
    }

    return o.str();
}

void LFGMgr::SetupGroupMember(ObjectGuid guid, ObjectGuid gguid)
{
    LfgDungeonSet dungeons;
    dungeons.insert(GetDungeon(gguid));
    SetSelectedDungeons(guid, dungeons);
    SetState(guid, GetState(gguid));
    SetGroup(guid, gguid);
    AddPlayerToGroup(gguid, guid);
}

bool LFGMgr::selectedRandomLfgDungeon(ObjectGuid guid)
{
    if (GetState(guid) != LFG_STATE_NONE)
    {
        LfgDungeonSet const& dungeons = GetSelectedDungeons(guid);
        if (!dungeons.empty())
        {
             LFGDungeonData const* dungeon = GetLFGDungeon(*dungeons.begin());
             if (dungeon && (dungeon->type == LFG_TYPE_RANDOM || dungeon->seasonal))
                 return true;
        }
    }

    return false;
}

bool LFGMgr::inLfgDungeonMap(ObjectGuid guid, uint32 map, Difficulty difficulty)
{
    if (!guid.IsParty())
        guid = GetGroup(guid);

    if (uint32 dungeonId = GetDungeon(guid, true))
        if (LFGDungeonData const* dungeon = GetLFGDungeon(dungeonId))
            if (uint32(dungeon->map) == map && dungeon->difficulty == difficulty)
                return true;

    return false;
}

bool LFGMgr::IsInGroupRunInstance(Player const* player, Group const* group)
{
    if (!player || !group || !player->IsInWorld())
        return false;

    LFGDungeonData const* dungeon = GetLFGDungeon(GetDungeon(group->GetGUID()));
    if (!dungeon || player->GetMapId() != uint32(dungeon->map))
        return false;

    InstanceMap const* instance = player->GetMap()->ToInstanceMap();
    return instance && instance->GetOwningGroup() == group;
}

uint32 LFGMgr::GetLFGDungeonEntry(uint32 id)
{
    if (id)
        if (LFGDungeonData const* dungeon = GetLFGDungeon(id))
            return dungeon->Entry();

    return 0;
}

Optional<uint8> LFGMgr::GetLFGDungeonExpansion(uint32 id)
{
    if (id)
        if (LFGDungeonData const* dungeon = GetLFGDungeon(id))
            return dungeon->expansion;

    return {};
}

LfgDungeonSet LFGMgr::GetRandomAndSeasonalDungeons(uint8 level, uint8 expansion, std::span<uint32 const> contentTuningReplacementConditionMask, uint32 chromieTimeExpansionMask /*= 0*/, Player const* player /*= nullptr*/)
{
    LfgDungeonSet randomDungeons;
    for (lfg::LFGDungeonContainer::const_iterator itr = LfgDungeonStore.begin(); itr != LfgDungeonStore.end(); ++itr)
    {
        lfg::LFGDungeonData const& dungeon = itr->second;
        if (!(dungeon.type == lfg::LFG_TYPE_RANDOM || (dungeon.seasonal && sLFGMgr->IsSeasonActive(dungeon.id))))
            continue;

        if (dungeon.expansion > expansion)
            continue;

        // With a Chromie Time timeline active only the eras it covers are offered. The mask
        // bits are Expansions enum values (e.g. the Cataclysm timeline covers Classic + Cata).
        if (chromieTimeExpansionMask && !(chromieTimeExpansionMask & (1u << dungeon.expansion)))
            continue;

        if (Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(dungeon.contentTuningId, contentTuningReplacementConditionMask))
            if (std::max<int32>(levels->MinLevel, LFG_MIN_PLAYER_LEVEL) > int32(level) || level > levels->MaxLevel)
                continue;

        // A random entry of another season (its RequiredPlayerConditionId) is not offered.
        if (player && dungeon.requiredPlayerConditionId && !ConditionMgr::IsPlayerMeetingCondition(player, dungeon.requiredPlayerConditionId))
            continue;

        randomDungeons.insert(dungeon.Entry());
    }
    return randomDungeons;
}

char const* GetJoinResultName(LfgJoinResult result)
{
    switch (result)
    {
        case LFG_JOIN_OK:                                  return "LFG_JOIN_OK";
        case LFG_JOIN_GROUP_FULL:                          return "LFG_JOIN_GROUP_FULL";
        case LFG_JOIN_NO_LFG_OBJECT:                       return "LFG_JOIN_NO_LFG_OBJECT";
        case LFG_JOIN_NO_SLOTS:                            return "LFG_JOIN_NO_SLOTS";
        case LFG_JOIN_MISMATCHED_SLOTS:                    return "LFG_JOIN_MISMATCHED_SLOTS";
        case LFG_JOIN_PARTY_PLAYERS_FROM_DIFFERENT_REALMS: return "LFG_JOIN_PARTY_PLAYERS_FROM_DIFFERENT_REALMS";
        case LFG_JOIN_MEMBERS_NOT_PRESENT:                 return "LFG_JOIN_MEMBERS_NOT_PRESENT";
        case LFG_JOIN_GET_INFO_TIMEOUT:                    return "LFG_JOIN_GET_INFO_TIMEOUT";
        case LFG_JOIN_INVALID_SLOT:                        return "LFG_JOIN_INVALID_SLOT";
        case LFG_JOIN_DESERTER_PLAYER:                     return "LFG_JOIN_DESERTER_PLAYER";
        case LFG_JOIN_DESERTER_PARTY:                      return "LFG_JOIN_DESERTER_PARTY";
        case LFG_JOIN_RANDOM_COOLDOWN_PLAYER:              return "LFG_JOIN_RANDOM_COOLDOWN_PLAYER";
        case LFG_JOIN_RANDOM_COOLDOWN_PARTY:               return "LFG_JOIN_RANDOM_COOLDOWN_PARTY";
        case LFG_JOIN_TOO_MANY_MEMBERS:                    return "LFG_JOIN_TOO_MANY_MEMBERS";
        case LFG_JOIN_CANT_USE_DUNGEONS:                   return "LFG_JOIN_CANT_USE_DUNGEONS";
        case LFG_JOIN_ROLE_CHECK_FAILED:                   return "LFG_JOIN_ROLE_CHECK_FAILED";
        case LFG_JOIN_TOO_FEW_MEMBERS:                     return "LFG_JOIN_TOO_FEW_MEMBERS";
        case LFG_JOIN_REASON_TOO_MANY_LFG:                 return "LFG_JOIN_REASON_TOO_MANY_LFG";
        case LFG_JOIN_MISMATCHED_SLOTS_LOCAL_XREALM:       return "LFG_JOIN_MISMATCHED_SLOTS_LOCAL_XREALM";
        case LFG_JOIN_ALREADY_USING_LFG_LIST:              return "LFG_JOIN_ALREADY_USING_LFG_LIST";
        case LFG_JOIN_NOT_LEADER:                          return "LFG_JOIN_NOT_LEADER";
        case LFG_JOIN_DEAD:                                return "LFG_JOIN_DEAD";
        case LFG_FARM_LIMIT:                               return "LFG_FARM_LIMIT";
        case LFG_NO_CROSS_FACTION_PARTIES:                 return "LFG_NO_CROSS_FACTION_PARTIES";
        case LFG_JOIN_PARTY_NOT_MEET_REQS:                 return "LFG_JOIN_PARTY_NOT_MEET_REQS";
    }
    return "LFG_JOIN_UNKNOWN";
}

char const* GetLockStatusName(uint32 lockStatus)
{
    switch (lockStatus)
    {
        case LFG_LOCKSTATUS_INSUFFICIENT_EXPANSION:   return "LFG_LOCKSTATUS_INSUFFICIENT_EXPANSION";
        case LFG_LOCKSTATUS_TOO_LOW_LEVEL:            return "LFG_LOCKSTATUS_TOO_LOW_LEVEL";
        case LFG_LOCKSTATUS_TOO_HIGH_LEVEL:           return "LFG_LOCKSTATUS_TOO_HIGH_LEVEL";
        case LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE:       return "LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE";
        case LFG_LOCKSTATUS_TOO_HIGH_GEAR_SCORE:      return "LFG_LOCKSTATUS_TOO_HIGH_GEAR_SCORE";
        case LFG_LOCKSTATUS_RAID_LOCKED:              return "LFG_LOCKSTATUS_RAID_LOCKED";
        case LFG_LOCKSTATUS_NO_SPEC:                  return "LFG_LOCKSTATUS_NO_SPEC";
        case LFG_LOCKSTATUS_HAS_RESTRICTION:          return "LFG_LOCKSTATUS_HAS_RESTRICTION";
        case LFG_LOCKSTATUS_ATTUNEMENT_TOO_LOW_LEVEL: return "LFG_LOCKSTATUS_ATTUNEMENT_TOO_LOW_LEVEL";
        case LFG_LOCKSTATUS_ATTUNEMENT_TOO_HIGH_LEVEL: return "LFG_LOCKSTATUS_ATTUNEMENT_TOO_HIGH_LEVEL";
        case LFG_LOCKSTATUS_QUEST_NOT_COMPLETED:      return "LFG_LOCKSTATUS_QUEST_NOT_COMPLETED";
        case LFG_LOCKSTATUS_MISSING_ITEM:             return "LFG_LOCKSTATUS_MISSING_ITEM";
        case LFG_LOCKSTATUS_NOT_IN_SEASON:            return "LFG_LOCKSTATUS_NOT_IN_SEASON";
        case LFG_LOCKSTATUS_MISSING_ACHIEVEMENT:      return "LFG_LOCKSTATUS_MISSING_ACHIEVEMENT";
        default:                                      return "LFG_LOCKSTATUS_UNKNOWN";
    }
}

} // namespace lfg
