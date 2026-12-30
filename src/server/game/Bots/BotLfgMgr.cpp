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

// BotLfgMgr: the finder helpers, a bot's seat and its restore, the tick, roles and status. The runs' upkeep is in BotLfgMgrRuns.cpp, the handshakes and the bots' own queues in
// BotLfgMgrQueue.cpp, the fill of a waiting human in BotLfgMgrFill.cpp; the helpers they share are in BotLfgMgrInternal.h.

#include "BotLfgMgr.h"
#include "BotConfig.h"
#include "BotDb.h"
#include "BotInstanceController.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotLfgMgrInternal.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotPoolMgr.h"
#include "BotRotationMgr.h"
#include "BotTurnMemo.h"
#include "CharacterCache.h"
#include "ConditionMgr.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

using namespace BotLfgDetail;

namespace BotLfgDetail
{
PartyComposition CompositionOf(uint32 dungeonId)
{
    uint8 tanks = 0, healers = 0, damage = 0;
    sLFGMgr->GetDungeonRoleCounts(dungeonId, tanks, healers, damage);
    return { tanks, healers, damage };
}

std::vector<uint32> RaidQueueDungeonIds()
{
    if (!sBotConfig->Raid.Enabled)
        return {};
    return sBotConfig->Raid.DungeonIds;
}

uint8 ClassLfgRoles(uint8 charClass)
{
    // The specializations are loaded once, before the first bot logs in.
    static std::array<uint8, MAX_CLASSES> const byClass = []
    {
        std::array<uint8, MAX_CLASSES> roles{};
        for (uint8 of = 0; of < MAX_CLASSES; ++of)
        {
            roles[of] = lfg::PLAYER_ROLE_LEADER;
            for (uint32 i = 0; i < MAX_SPECIALIZATIONS; ++i)
                if (ChrSpecializationEntry const* specialization = sDB2Manager.GetChrSpecializationByIndex(of, i))
                    roles[of] |= 1 << (uint8(specialization->Role) + 1);
        }
        return roles;
    }();
    return charClass < MAX_CLASSES ? byClass[charClass] : uint8(lfg::PLAYER_ROLE_LEADER);
}

uint8 AllowedLfgRoles(Player const* bot)
{
    return ClassLfgRoles(bot->GetClass());
}

uint8 SpecLfgRole(uint8 charClass, uint8 level, uint32 specId)
{
    if (level < MIN_SPECIALIZATION_LEVEL || !specId)
        return lfg::PLAYER_ROLE_NONE;

    ChrSpecializationEntry const* specialization = sChrSpecializationStore.LookupEntry(specId);
    if (!specialization || specialization->ClassID != charClass || specialization->OrderIndex < 0
        || specialization->OrderIndex >= INITIAL_SPECIALIZATION_INDEX)
        return lfg::PLAYER_ROLE_NONE;

    return uint8(1 << (uint8(specialization->Role) + 1));
}

uint8 SpecLfgRole(Player const* bot)
{
    return SpecLfgRole(bot->GetClass(), bot->GetLevel(), uint32(bot->GetPrimarySpecialization()));
}

uint32 PreferSpecSeats(std::vector<SpecSeat>& seats)
{
    auto match = [](SpecSeat const& seat, uint8 role) -> int32 { return role && seat.SpecRole == role ? 1 : 0; };

    uint32 moves = 0;
    for (bool improved = true; improved;)
    {
        improved = false;
        for (std::size_t i = 0; i < seats.size() && !improved; ++i)
        {
            SpecSeat& held = seats[i];
            if (!held.Seat || match(held, held.Seat))
                continue;

            std::size_t best = seats.size();
            int32 bestGain = 0;
            bool bestSwap = false;
            for (std::size_t j = 0; j < seats.size(); ++j)
            {
                if (j == i)
                    continue;

                SpecSeat const& other = seats[j];
                int32 gain = 0;
                bool swap = false;
                if (other.Seat)
                {
                    if (other.Seat == held.Seat || !(held.Allowed & other.Seat) || !(other.Allowed & held.Seat))
                        continue;

                    gain = match(held, other.Seat) + match(other, held.Seat) - match(other, other.Seat);
                    swap = true;
                }
                else
                {
                    if (!(other.Allowed & held.Seat))
                        continue;

                    gain = match(other, held.Seat);
                }

                if (gain > bestGain || (gain == bestGain && gain > 0 && swap && !bestSwap))
                {
                    best = j;
                    bestGain = gain;
                    bestSwap = swap;
                }
            }

            if (best == seats.size())
                continue;

            std::swap(held.Seat, seats[best].Seat);
            improved = true;
            ++moves;
        }
    }

    return moves;
}

char const* LfgStateNameText(uint8 state)
{
    switch (lfg::LfgState(state))
    {
        case lfg::LFG_STATE_NONE:              return "none";
        case lfg::LFG_STATE_ROLECHECK:         return "rolecheck";
        case lfg::LFG_STATE_QUEUED:            return "queued";
        case lfg::LFG_STATE_PROPOSAL:          return "proposal";
        case lfg::LFG_STATE_DUNGEON:           return "dungeon";
        case lfg::LFG_STATE_FINISHED_DUNGEON:  return "finished-dungeon";
        case lfg::LFG_STATE_RAIDBROWSER:       return "raidbrowser";
        default:                               return "unknown";
    }
}

char const* LfgLockStatusName(uint32 status)
{
    switch (status)
    {
        case lfg::LFG_LOCKSTATUS_INSUFFICIENT_EXPANSION:   return "the account's expansion is too low for it";
        case lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL:            return "the level is below its band";
        case lfg::LFG_LOCKSTATUS_TOO_HIGH_LEVEL:           return "the level is above its band";
        case lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE:       return "the item level is below its requirement";
        case lfg::LFG_LOCKSTATUS_TOO_HIGH_GEAR_SCORE:      return "the item level is above its requirement";
        case lfg::LFG_LOCKSTATUS_RAID_LOCKED:              return "it is locked (instance lock, disabled map or no permission)";
        case lfg::LFG_LOCKSTATUS_NO_SPEC:                  return "no specialization";
        case lfg::LFG_LOCKSTATUS_HAS_RESTRICTION:          return "the finder's generic restriction: a Chromie Time timeline outside its era, "
                                                                  "a dungeon with no usable teleport target, or a map-difficulty condition";
        case lfg::LFG_LOCKSTATUS_ATTUNEMENT_TOO_LOW_LEVEL: return "attunement level is too low";
        case lfg::LFG_LOCKSTATUS_ATTUNEMENT_TOO_HIGH_LEVEL:return "attunement level is too high";
        case lfg::LFG_LOCKSTATUS_QUEST_NOT_COMPLETED:      return "a required quest is not completed";
        case lfg::LFG_LOCKSTATUS_MISSING_ITEM:             return "a required item is missing";
        case lfg::LFG_LOCKSTATUS_NOT_IN_SEASON:            return "it is out of season, disabled, or its RequiredPlayerConditionId does not hold";
        case lfg::LFG_LOCKSTATUS_MISSING_ACHIEVEMENT:      return "a required achievement is missing";
        default:                                           return "locked";
    }
}

char const* LfgLockDetailReason(Player const* bot, uint32 expansion, uint32 status)
{
    if (status != lfg::LFG_LOCKSTATUS_HAS_RESTRICTION)
        return LfgLockStatusName(status);

    uint32 const mask = uint32(bot->m_playerData->CtrOptions->ChromieTimeExpansionMask);
    if (mask && !(mask & (1u << expansion)))
        return "a Chromie Time timeline outside its era";

    if (mask)
        return "the finder's generic restriction, and not the era: the bot's timeline already covers that "
            "expansion, so it is the dungeon's missing teleport target or a MapDifficulty condition";

    return "the finder's generic restriction, and not the era: the bot carries no timeline at all, so it is the "
        "dungeon's missing teleport target or a MapDifficulty condition";
}

char const* EraNameOfRecord(uint32 recordId)
{
    if (!recordId)
        return "none";

    if (UIChromieTimeExpansionInfoEntry const* entry = sUIChromieTimeExpansionInfoStore.LookupEntry(recordId))
        return Player::GetChromieTimeEraName(uint32(entry->ExpansionMask));

    return "unknown";
}

BotEvent GroupRow(char const* feature, char const* type, Player const* bot, uint32 dungeonId, char const* by)
{
    BotEvent ev("Group", feature, type);
    ev.Bot(bot).By(by);
    // A bot on an instance map with no finder record left (parked, sent out after its run): the dungeon of the map.
    if (!dungeonId && bot && bot->IsInWorld() && bot->GetMap()->IsDungeon())
        dungeonId = GroupLfgDungeonOfMap(bot->GetMapId(), uint32(bot->GetMap()->GetDifficultyID()));
    Group const* group = bot ? bot->GetGroup() : nullptr;
    GroupInstanceBlock(ev, dungeonId, group ? group->GetGUID() : ObjectGuid::Empty,
        GroupInstanceIdOf(bot, GroupDungeonMapOf(dungeonId)));
    return ev;
}

BotEvent GroupRowOf(char const* feature, char const* type, ObjectGuid const& guid, uint32 dungeonId, ObjectGuid const& group,
    uint32 instanceId, char const* by)
{
    BotEvent ev("Group", feature, type);
    if (!guid.IsEmpty())
        ev.Guid(guid);
    ev.By(by);
    GroupInstanceBlock(ev, dungeonId, group, instanceId);
    return ev;
}

uint32 RunInstanceOf(ObjectGuid const& group, uint32 dungeonId, std::vector<ObjectGuid> const& members)
{
    if (uint32 const id = BotInstanceController::GetRunInstanceId(group))
        return id;
    uint32 const mapId = GroupDungeonMapOf(dungeonId);
    for (ObjectGuid const& member : members)
        if (uint32 const id = GroupInstanceIdOf(ObjectAccessor::FindConnectedPlayer(member), mapId))
            return id;
    return 0;
}

void CountDeclaredRole(uint8 role, uint32& tanks, uint32& healers, uint32& damage)
{
    if (role & lfg::PLAYER_ROLE_TANK)
        ++tanks;
    else if (role & lfg::PLAYER_ROLE_HEALER)
        ++healers;
    else if (role & lfg::PLAYER_ROLE_DAMAGE)
        ++damage;
}

void CountDeclaredRoles(lfg::LfgRolesMap const& roles, uint32& tanks, uint32& healers, uint32& damage)
{
    for (std::pair<ObjectGuid const, uint8> const& member : roles)
        CountDeclaredRole(member.second, tanks, healers, damage);
}

bool LevelFailsCondition(uint8 level, std::span<uint32 const> conditionalFlags, PlayerConditionEntry const* condition)
{
    if (condition->GetFlags().HasFlag(PlayerConditionFlags::IsAtMaxExpansionLevel)
        && level < GetMaxLevelForExpansion(sWorld->getIntConfig(CONFIG_EXPANSION)))
        return true;

    if (Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(condition->ContentTuningID, conditionalFlags))
    {
        bool const delta = condition->GetFlags().HasFlag(PlayerConditionFlags::IncludeLevelDelta);
        uint8 const minLevel = delta ? levels->MinLevelWithDelta : levels->MinLevel;
        uint8 maxLevel = 0;
        if (!condition->GetFlags().HasFlag(PlayerConditionFlags::WithinOrAboveRecord))
            maxLevel = delta ? levels->MaxLevelWithDelta : levels->MaxLevel;

        if (condition->GetFlags().HasFlag(PlayerConditionFlags::InvertContentTuning))
            return (minLevel && level >= minLevel && (!maxLevel || level <= maxLevel))
                || (maxLevel && level <= maxLevel && (!minLevel || level >= minLevel));
        return (minLevel && level < minLevel) || (maxLevel && level > maxLevel);
    }
    return false;
}

bool LevelFitsMapDifficulty(uint8 level, std::span<uint32 const> conditionalFlags, LFGDungeonsEntry const* entry, std::string& why)
{
    MapDifficultyEntry const* mapDiff = sDB2Manager.GetDownscaledMapDifficultyData(entry->MapID, Difficulty(entry->DifficultyID));
    if (!mapDiff)
        return true;
    DB2Manager::MapDifficultyConditionsContainer const* conditions = sDB2Manager.GetMapDifficultyConditions(mapDiff->ID);
    if (!conditions)
        return true;

    for (auto const& pair : *conditions)
    {
        PlayerConditionEntry const* condition = pair.second;
        if (!condition || condition->GetFlags().HasFlag(PlayerConditionFlags::Disabled))
            continue;

        if (LevelFailsCondition(level, conditionalFlags, condition))
        {
            why = Trinity::StringFormat("it is level {} and dungeon {}'s map difficulty {} requires a level it does not meet (PlayerCondition {})",
                uint32(level), uint32(entry->ID), uint32(mapDiff->ID), uint32(condition->ID));
            return false;
        }
    }
    return true;
}

bool LevelFitsDungeonAndHuman(uint8 level, std::span<uint32 const> conditionalFlags, uint8 humanLevel, uint32 dungeonId, std::string& why)
{
    LFGDungeonsEntry const* entry = sLFGDungeonsStore.LookupEntry(dungeonId);
    if (!entry)
    {
        why = "the client's LFGDungeons table holds no such dungeon";
        return false;
    }

    uint32 const contentTuningId = uint32(entry->ContentTuningID);
    Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(contentTuningId, conditionalFlags);
    if (!levels)
    {
        why = Trinity::StringFormat("the dungeon's content tuning {} could not be resolved for it", contentTuningId);
        return false;
    }

    if (level < lfg::LFG_MIN_PLAYER_LEVEL)
    {
        why = Trinity::StringFormat("it is level {} and the Group Finder unlocks at level {}", uint32(level), uint32(lfg::LFG_MIN_PLAYER_LEVEL));
        return false;
    }

    if (int32(level) < int32(levels->MinLevel) || int32(level) > int32(levels->MaxLevel))
    {
        why = Trinity::StringFormat("it is level {} and dungeon {}'s own band (content tuning {}) is {}-{}",
            uint32(level), dungeonId, contentTuningId,
            uint32(std::max<int32>(levels->MinLevel, 0)), uint32(std::max<int32>(levels->MaxLevel, 0)));
        return false;
    }

    if (!LevelFitsMapDifficulty(level, conditionalFlags, entry, why))
        return false;

    int32 const delta = sBotConfig->Dungeon.MaxLevelDelta;
    if (delta >= 0 && int32(level) > int32(humanLevel) + delta)
    {
        why = Trinity::StringFormat("it is level {} and the waiting player is level {}, more than the {} levels above "
            "them the fill allows (Bot.Dungeon.MaxLevelDelta)", uint32(level), uint32(humanLevel), delta);
        return false;
    }

    return true;
}
} // namespace BotLfgDetail

char const* BotLfgMgr::LfgStateName(uint8 state)
{
    return LfgStateNameText(state);
}

BotLfgMgr* BotLfgMgr::instance()
{
    static BotLfgMgr instance;
    return &instance;
}

uint8 BotLfgMgr::GetSettledRole(ObjectGuid guid) const
{
    // What this manager queued the bot with: one exact bit, whatever state the
    // finder is in (a bot it seated keeps its seat until the fill is released).
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned != _assignment.end() && assigned->second.Role)
        return assigned->second.Role;

    // Not ours: a bot of a human's premade party that answered a role check. The
    // finder's own record is the only answer then, and only once the bot is in
    // the finder at all.
    if (sLFGMgr->GetState(guid) == lfg::LFG_STATE_NONE)
        return 0;

    // One bit or nothing: a mask with several roles cannot be resolved to one
    // spec, and guessing (tank first) would gear a damage bot as a tank.
    uint8 const roles = uint8(sLFGMgr->GetRoles(guid) & uint8(~lfg::PLAYER_ROLE_LEADER));
    for (uint8 role : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
        if (roles == role)
            return role;

    return 0;
}

uint32 BotLfgMgr::GetSeatDungeon(ObjectGuid guid) const
{
    // The finder group's dungeon is the concrete one the run is in; the queued entry can be a random category.
    if (ObjectGuid const group = sLFGMgr->GetGroup(guid); !group.IsEmpty())
        if (uint32 const dungeon = sLFGMgr->GetDungeon(group))
            return dungeon;

    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned != _assignment.end() && assigned->second.DungeonId)
        return assigned->second.DungeonId;

    lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
    return selected.size() == 1 ? *selected.begin() : 0;
}

uint32 BotLfgMgr::RecordCoveringExpansion(uint32 expansion)
{
    if (expansion >= MAX_EXPANSIONS)
        return 0;

    // The expansion's own campaign is the record whose mask's *highest* bit is that
    // expansion - `Portal to Outland` (0x2) for the Burning Crusade, `The Cataclysm`
    // (0x9) for Cataclysm - and it is what an operator naming an era gets. A record
    // that merely carries the bit (Classic has no campaign of its own: `The
    // Cataclysm`'s 0x9 carries it because that is the only mask covering Classic)
    // only wins when no campaign has it, lowest id first so the choice cannot drift
    // with the store's order.
    uint32 best = 0;
    bool bestIsOwnCampaign = false;
    for (UIChromieTimeExpansionInfoEntry const* entry : sUIChromieTimeExpansionInfoStore)
    {
        uint32 const mask = uint32(entry->ExpansionMask);
        if (!(mask & (1u << expansion)))
            continue;

        bool const isOwnCampaign = !(mask >> (expansion + 1));
        if (!best
            || (isOwnCampaign && !bestIsOwnCampaign)
            || (isOwnCampaign == bestIsOwnCampaign && uint32(entry->ID) < best))
        {
            best = uint32(entry->ID);
            bestIsOwnCampaign = isOwnCampaign;
        }
    }

    return best;
}

uint32 BotLfgMgr::EraRecordToQueue(Player* bot, uint32 dungeonId, std::string& why) const
{
    Optional<uint8> const expansion = sLFGMgr->GetLFGDungeonExpansion(dungeonId);
    if (!expansion)
    {
        why = Trinity::StringFormat("dungeon {} is not in the finder's own dungeon store", dungeonId);
        return 0;
    }

    uint32 const mask = uint32(bot->m_playerData->CtrOptions->ChromieTimeExpansionMask);
    if (!mask)
    {
        // The gate only fires on a non-zero mask (`LFGMgr.cpp`: `if (uint32
        // chromieTimeExpansionMask = ...)`), so a bot without a timeline is never
        // era-locked. Handing it one could only take options away.
        why = "it carries no timeline, so no era gate can refuse it";
        return 0;
    }

    if (mask & (1u << *expansion))
    {
        why = Trinity::StringFormat("its timeline already covers {} (expansion {})",
            Player::GetChromieTimeEraName(1u << *expansion), uint32(*expansion));
        return 0;
    }

    // Is this bot's timeline the policy's, i.e. the pool's own doing, or an
    // explicit choice? `.bots chromietime` (and the character row it saves) writes
    // a record `Bot.ChromieTime.Expansion` does not resolve to, and that decision is
    // left alone; a bot this manager already moved for another wait is recognised by
    // its own assignment, so a move it made is not mistaken for an operator's.
    uint32 const current = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);
    uint32 const policy = uint32(sBotMgr->GetChromieTimePolicyExpansion());
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(bot->GetGUID());
    if (assigned == _assignment.end() || !assigned->second.RestoreEraRecordId)
    {
        if (current != policy)
        {
            why = Trinity::StringFormat("its timeline (record {}, {}) is not the policy's (record {}: Bot.ChromieTime.Expansion): "
                "an explicit selection is never moved", current,
                EraNameOfRecord(current), policy);
            return 0;
        }
    }

    uint32 const record = RecordCoveringExpansion(*expansion);
    if (!record)
    {
        why = Trinity::StringFormat("this client ships no timeline covering {} (expansion {})",
            Player::GetChromieTimeEraName(1u << *expansion), uint32(*expansion));
        return 0;
    }

    why = Trinity::StringFormat("record {} ({}) covers {} (expansion {})", record, EraNameOfRecord(record),
        Player::GetChromieTimeEraName(1u << *expansion), uint32(*expansion));
    return record;
}

uint32 BotLfgMgr::GetPendingRestoreSpec(ObjectGuid guid) const
{
    if (std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        assigned != _assignment.end() && assigned->second.RestoreSpecId)
        return assigned->second.RestoreSpecId;

    std::map<ObjectGuid, uint32>::const_iterator deferred = _deferredSpecRestore.find(guid);
    return deferred == _deferredSpecRestore.end() ? 0 : deferred->second;
}

bool BotLfgMgr::IsFinderOwned(ObjectGuid guid) const
{
    if (_assignment.count(guid) || _deferredSpecRestore.count(guid) || _savedSeats.count(guid))
        return true;

    return sLFGMgr->GetState(guid) != lfg::LFG_STATE_NONE;
}

bool BotLfgMgr::TryRestoreSpec(Player* bot, uint32 specId, std::string const& why)
{
    uint32 const current = uint32(bot->GetPrimarySpecialization());
    switch (sBotRotationMgr->TakeSpecialization(bot, specId))
    {
        case BotRotationMgr::BotSpecTake::Took:
            BotEvent("Combat", "spec", "spec_set").Bot(bot).By("framework").UInt("from", current).UInt("to", specId)
                .Str("from_name", BotRotationMgr::GetSpecName(current)).Str("to_name", BotRotationMgr::GetSpecName(specId))
                .Str("why", "lfg_restore").Str("detail", why).Emit();
            return true;
        case BotRotationMgr::BotSpecTake::InCombat:
            return false;
        case BotRotationMgr::BotSpecTake::Already:
        case BotRotationMgr::BotSpecTake::Pinned:
        case BotRotationMgr::BotSpecTake::Unavailable:
        default:
            return true;
    }
}

void BotLfgMgr::RestoreAfterLfg(Player* bot, ObjectGuid guid, std::string const& why)
{
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned == _assignment.end() || !bot)
        return;

    // A seat a shutdown kept is consumed here - the restore below is the
    // one its row was waiting for (a combat-parked spec half lives on in memory).
    if (_seatRows.count(guid))
        DropSavedSeat(guid);

    // The spec half. Parked when the bot is in combat (the callers erase
    // the assignment right after this returns).
    if (uint32 const specId = assigned->second.RestoreSpecId)
    {
        if (!TryRestoreSpec(bot, specId, why))
            _deferredSpecRestore[guid] = specId;
    }

    if (!assigned->second.RestoreEraRecordId)
        return;

    uint32 const movedFrom = assigned->second.RestoreEraRecordId;
    uint32 const current = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);
    if (current == movedFrom)
        return;     // already back (an operator's own `.bots chromietime`, a relog)

    bot->SetChromieTime(int32(movedFrom));
    // The timeline restore is a `finder.queue` row (result left, with the era it went back to).
    GroupRow("finder", "queue", bot, assigned->second.DungeonId).Str("result", "left").Str("why", why)
        .UInt("era_from", current).UInt("era_to", movedFrom).Str("era_to_name", EraNameOfRecord(movedFrom)).Emit();
}

void BotLfgMgr::LoadSavedSeats()
{
    QueryResult result = CharacterDatabase.Query("SELECT guid, role, dungeon_id, self_queue, restore_spec_id, restore_era_record_id FROM bot_lfg_seat_restore");
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64());
        Assignment seat;
        seat.Role = fields[1].GetUInt8();
        seat.DungeonId = fields[2].GetUInt32();
        seat.SelfQueue = fields[3].GetUInt8() != 0;
        seat.RestoreSpecId = fields[4].GetUInt32();
        seat.RestoreEraRecordId = fields[5].GetUInt32();
        _savedSeats[guid] = seat;
        _seatRows.insert(guid);
    } while (result->NextRow());
}

void BotLfgMgr::AdoptSavedSeat(Player* bot)
{
    std::map<ObjectGuid, Assignment>::iterator saved = _savedSeats.find(bot->GetGUID());
    if (saved == _savedSeats.end())
        return;

    ObjectGuid const guid = bot->GetGUID();
    Assignment const seat = saved->second;
    _savedSeats.erase(saved);

    // The seat the shutdown kept becomes the bot's assignment again: the role answers
    // `GetRole` / `IsPartyTank` for the run the core restored (`lfg_data` holds no
    // roles), and the pending restore is put back by `RestoreAfterLfg` when the bot
    // leaves the finder - at once, on the `UpdateBot` step below, when the run did
    // not come back.
    if (!_assignment.count(guid))
        _assignment[guid] = seat;

    Group const* group = bot->GetGroup();
    GroupRow("finder", "queue", bot, seat.DungeonId).Str("result", "seat_adopted").Str("why", "login after a shutdown that kept the seat")
        .Str("lfg_state", LfgStateNameText(uint8(sLFGMgr->GetState(guid)))).Bool("in_group", group != nullptr)
        .Str("role", lfg::GetRolesString(seat.Role)).UInt("spec", uint32(bot->GetPrimarySpecialization()))
        .UInt("restore_spec", seat.RestoreSpecId).UInt("restore_era", seat.RestoreEraRecordId).Emit();
}

void BotLfgMgr::DropSavedSeat(ObjectGuid guid)
{
    _seatRows.erase(guid);
    _savedSeats.erase(guid);
    BotDb::Execute(Trinity::StringFormat("DELETE FROM bot_lfg_seat_restore WHERE guid = {}", guid.GetCounter()).c_str());
}

void BotLfgMgr::OnBotStaged(ObjectGuid guid)
{
    _stagedRunDone.erase(guid);
    // The stage's own `finder_role` line, which runs after this, sets the role again; a stage without it leaves none.
    _stagedFinderRole.erase(guid);
    // The stage sets the spec: a restore parked by combat does not undo it later.
    _deferredSpecRestore.erase(guid);

    std::map<ObjectGuid, Assignment>::const_iterator saved = _savedSeats.find(guid);
    if (saved == _savedSeats.end() && !_seatRows.count(guid))
        return;

    if (saved != _savedSeats.end())
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "seat_dropped").Str("why", "staged")
            .UInt("bot_guid", uint32(guid.GetCounter())).UInt("lfg_dungeon", saved->second.DungeonId)
            .Bool("self_queue", saved->second.SelfQueue).Emit();
    DropSavedSeat(guid);
}

void BotLfgMgr::UpdateBot(Player* bot)
{
    if (!bot || !bot->IsInWorld())
        return;

    // A seat the last shutdown kept, first, so the restore below reads it.
    AdoptSavedSeat(bot);

    // Put back a timeline a wait fill moved - as soon as, and only when, the bot is
    // out of the finder's hands. The era gate is read at the join and the finder
    // never re-validates a queued entry, so a bot that is still waiting, in a
    // handshake, in the group a wait resolved into or in the run itself keeps the
    // era it was seated in; a restore while it waits would be invisible to the
    // finder and would change the update field under a live queue entry, which is
    // forbidden. This is the net for the one path the release cannot cover: the
    // group formed and the run then ended on its own, which forgets the fill's bot
    // list (`ReleaseResolvedFills` drops a bot as soon as it is in the group) and
    // would otherwise leave the bot in the dungeon's era for good.
    //
    // It runs before the `Bot.Dungeon.Enabled` gate on purpose: the restore is not
    // a queueing decision, and turning the finder half off must not leave a timeline
    // pending.
    if (std::map<ObjectGuid, uint32>::iterator deferred = _deferredSpecRestore.find(bot->GetGUID());
        deferred != _deferredSpecRestore.end() && !_assignment.count(bot->GetGUID()))
    {
        // A spec restore that met a fight: retry until the bot is out of combat.
        if (TryRestoreSpec(bot, deferred->second, "its deferred restore, out of combat now"))
            _deferredSpecRestore.erase(deferred);
    }

    if (std::map<ObjectGuid, Assignment>::iterator assigned = _assignment.find(bot->GetGUID());
        assigned != _assignment.end() && (assigned->second.RestoreEraRecordId || assigned->second.RestoreSpecId))
    {
        ObjectGuid const guid = bot->GetGUID();
        // `LFG_STATE_NONE` alone is not enough: the finder takes a player out of
        // `LFG_STATE_QUEUED` for every step it takes on a wait (a role check, a
        // proposal) and holds the queue entry throughout, so the *entry* is part of
        // the test - the same two questions `ReleaseResolvedFills` asks about a
        // waiting human.
        if (sLFGMgr->GetState(guid) == lfg::LFG_STATE_NONE && !bot->GetGroup() && sLFGMgr->GetQueuedRoles(guid).empty())
        {
            RestoreAfterLfg(bot, guid, "it is in no LFG state, no group and no queue entry any more");
            _assignment.erase(assigned);
        }
    }
}

void BotLfgMgr::UpdateBotHandshakes(Player* bot)
{
    if (!bot || !bot->IsInWorld())
        return;

    // Before any handshake: a bot whose LFG state claims a dungeon run it is not in
    // must not answer that run's proposals or role checks, and the stale claim is
    // what keeps it out of every fill's candidate pool. See CheckStuckDungeonState.
    // A bot the finder's teleport missed for a state that ends by itself (its own teleport
    // pending, falling, jumping) is sent again first, so the claim is backed by the map before
    // the stuck check reads it.
    RetryRefusedLfgTeleport(bot);
    CheckStuckDungeonState(bot);

    // The handshakes come first and are not gated on the queueing flags: a bot
    // whose proposal is waiting must answer it whichever half queued it.
    AnswerRoleCheck(bot);
    AnswerProposal(bot);

    // The specialization a queued role needs, applied server-side.
    // A bot has no talent UI, so without this a warrior queued as tank keeps
    // the pre-spec `Initial` specialization it logged in with, learns the class
    // default's kit (Fury) and fights a tank's fight with a dps rotation - the
    // specialization is what *creates* the role's kit. It sits after the
    // handshakes (the role is settled by then) and before anything reads the
    // rotation, and it is a no-op for a bot the finder holds no role for, so the
    // open-world questing path is untouched. Not gated on
    // `Bot.Dungeon.QueueWithoutPlayer` either: a human's premade party member
    // answers a role check the same way.
    ApplyQueuedRoleSpec(bot);
}

void BotLfgMgr::WorldTick(std::vector<Player*> const& bots)
{
    BotPerf::Scope const perfScope(BotPerf::Id::LfgWorldTick);
    // This runs on the world thread, from BotMgr::Update, which World::Update
    // calls before sMapMgr->Update joins the map workers - never overlapping a map update.
    // Running on a map worker would race the core finder and
    // the bot managers' tables. The global sweeps each throttle themselves, so running
    // them once per tick instead of once per bot changes nothing but the thread.
    // The dungeon-run leaves the map threads queued (QueueLeaveDungeonRun).
    std::vector<PendingLeave> leaves;
    {
        std::lock_guard<std::mutex> lock(_pendingLeaveMutex);
        leaves.swap(_pendingLeaves);
    }

    for (PendingLeave const& leave : leaves)
    {
        {
            uint32 const dungeonId = sLFGMgr->GetDungeon(leave.Group, true);
            GroupRowOf("run", "leave", ObjectGuid::Empty, dungeonId, leave.Group, RunInstanceOf(leave.Group, dungeonId, leave.Bots))
                .Str("result", "drained").Str("why", leave.Why).UInt("bots", leave.Bots.size()).Emit();
        }
        LeaveDungeonRun(leave.Group, leave.Bots, leave.Why);
    }

    // No bot online is not "nothing to do": a real player waiting in the finder is still
    // filled from the offline pool and by generation, so the human sweep runs with an
    // empty online list too (the per-bot passes below are empty loops then).
    {
        BotPerf::Scope const perfPasses(BotPerf::Id::LfgBotPasses);
        for (Player* bot : bots)
            UpdateBot(bot);
    }

    // The finder's own stale records are cleaned whichever way the queueing half
    // is configured (see `UpdateFinderJanitor`).
    {
        BotPerf::Scope const perfJanitor(BotPerf::Id::LfgJanitor);
        UpdateFinderJanitor();
    }

    bool const dungeonEnabled = sBotConfig->Dungeon.Enabled;
    bool const raidEnabled = sBotConfig->Raid.Enabled;
    if (!dungeonEnabled && !raidEnabled)
        return;

    // A raiding bot's role check and proposal are answered here too, so the raid queue works with the dungeon half off.
    {
        BotPerf::Scope const perfHandshakes(BotPerf::Id::LfgHandshakes);
        for (Player* bot : bots)
            UpdateBotHandshakes(bot);
    }

    // The human half runs whichever way QueueWithoutPlayer is set.
    if (dungeonEnabled)
    {
        BotPerf::Scope const perfHuman(BotPerf::Id::LfgHumanQueues);
        UpdateHumanQueues();
    }

    if (bots.empty())
        return;

    if (dungeonEnabled && sBotConfig->Dungeon.QueueWithoutPlayer)
        QueueParty();

    if (raidEnabled)
    {
        QueuePremadeRaids(bots);
        QueueRaids();
    }
}

void BotLfgMgr::StopBot(ObjectGuid guid, bool shutdown)
{
    // A logging-out bot leaves the finder (the finder drops a logged-out player
    // itself), so a timeline a wait fill moved goes back now: the logout is what
    // saves the character row, and a bot whose row still held the era of a wait it
    // no longer fills would come back looking like an operator's explicit choice
    // (and never be moved again). `BotMgr::LogoutBot` calls this before
    // `WorldSession::LogoutPlayer`, so the player is still there to read.
    if (Player* bot = ObjectAccessor::FindConnectedPlayer(guid))
    {
        // The spec restore is not parked at a logout - the tables below
        // drop a parked one with the bot. `WorldSession::LogoutPlayer` ends the
        // bot's fights anyway; ending them first lets `TakeSpecialization` run.
        // A shutdown of the worldserver is not the bot leaving its run - the
        // core saves the run (`lfg_data`) and puts the party back into it at the next
        // boot, but not the seats. A bot inside the run keeps its seat spec and era, and
        // the seat with its pending restore is saved for its next login
        // (`AdoptSavedSeat`); restored here, the run would come back with no tank.
        uint8 const lfgState = uint8(sLFGMgr->GetState(guid));
        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        if (shutdown && assigned != _assignment.end()
            && (lfgState == lfg::LFG_STATE_DUNGEON || lfgState == lfg::LFG_STATE_FINISHED_DUNGEON))
        {
            Assignment const& seat = assigned->second;
            // Behind an earlier delete of the row; `BotMgr::Shutdown` finishes the queue before the database closes.
            BotDb::Execute(Trinity::StringFormat(
                "REPLACE INTO bot_lfg_seat_restore (guid, role, dungeon_id, self_queue, restore_spec_id, restore_era_record_id) "
                "VALUES ({}, {}, {}, {}, {}, {})", guid.GetCounter(), uint32(seat.Role), seat.DungeonId, seat.SelfQueue ? 1 : 0,
                seat.RestoreSpecId, seat.RestoreEraRecordId).c_str());
            _seatRows.insert(guid);
            GroupRow("finder", "queue", bot, seat.DungeonId).Str("result", "seat_kept").Str("why", "shutdown")
                .Str("lfg_state", LfgStateNameText(lfgState)).Str("role", lfg::GetRolesString(seat.Role))
                .UInt("spec", uint32(bot->GetPrimarySpecialization())).UInt("restore_spec", seat.RestoreSpecId)
                .UInt("restore_era", seat.RestoreEraRecordId).Emit();
        }
        else
        {
            if (GetPendingRestoreSpec(guid) && bot->IsInCombat())
                bot->CombatStop();

            RestoreAfterLfg(bot, guid, "it is logging out");
        }

        // A restore parked by an earlier exit (the bot left the finder mid-fight).
        if (std::map<ObjectGuid, uint32>::const_iterator deferred = _deferredSpecRestore.find(guid);
            deferred != _deferredSpecRestore.end())
            TryRestoreSpec(bot, deferred->second, "it is logging out with a deferred restore");
    }

    _assignment.erase(guid);
    _deferredSpecRestore.erase(guid);
    _refusedUntilMs.erase(guid);
    _seenProposals.erase(guid);
    _staleDungeonSinceMs.erase(guid);
    _staleReturnTried.erase(guid);
    _refusedLfgTeleports.erase(guid);
    _noFillReasonLogged.erase(guid);
    _generationGaveUp.erase(guid);
    _reuseTried.erase(guid);
    // The on-change log state and the instance watches of the bot end with the session too.
    _waitKeptLogged.erase(guid);
    _queueKeptLogged.erase(guid);
    std::erase_if(_candidateLogged, [guid](auto const& entry) { return entry.first.first == guid; });
    _botsToSendOut.erase(guid);
    _parkedBots.erase(guid);
    // A bot that left the world is not a seat any more; `SyncPoolHolds` would release
    // it on its next pass, and doing it here keeps the pool's own view current for the
    // rest of this tick.
    _heldBots.erase(guid);
    sBotPoolMgr->SetBotHeld(guid, false);

    // A fill must not keep a name that has left, or the release would look for it.
    for (std::map<ObjectGuid, HumanFill>::iterator it = _fills.begin(); it != _fills.end(); ++it)
        it->second.Bots.erase(guid);
}

std::size_t BotLfgMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = _savedSeats.count(guid) + _seatRows.count(guid) + _stagedRunDone.count(guid) + _stagedFinderRole.count(guid);
    return _deferredSpecRestore.count(guid) + _assignment.count(guid) + _waitKeptLogged.count(guid)
        + _refusedUntilMs.count(guid) + _seenProposals.count(guid) + _staleDungeonSinceMs.count(guid)
        + _staleReturnTried.count(guid) + _refusedLfgTeleports.count(guid) + _botsToSendOut.count(guid)
        + _parkedBots.count(guid) + _queueKeptLogged.count(guid) + _heldBots.count(guid)
        + (std::ranges::any_of(_candidateLogged, [guid](auto const& entry) { return entry.first.first == guid; }) ? 1 : 0);
}

uint8 BotLfgMgr::GetRole(ObjectGuid guid) const
{
    uint8 const finderRole = sLFGMgr->GetRoles(guid);
    if (finderRole)
        return finderRole;

    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    return assigned == _assignment.end() ? 0 : assigned->second.Role;
}

uint8 BotLfgMgr::GetRole(Player const* member) const
{
    if (!member)
        return 0;

    Group const* const group = member->GetGroup();
    auto const ask = [&]() -> uint8
    {
        // The finder's group holds the role each member was seated in when it made the group (`LFGMgr::MakeNewGroup`);
        // it is the run's own record and is read first.
        if (group && group->isLFGGroup())
            if (uint8 const seated = uint8(group->GetLfgRoles(member->GetGUID()) & uint8(~lfg::PLAYER_ROLE_LEADER)))
                return seated;

        return uint8(GetRole(member->GetGUID()) & uint8(~lfg::PLAYER_ROLE_LEADER));
    };
    if (!BotTurnMemo::t_turn)
        return ask();

    // The world thread alone writes the group's roles, the finder's and the seats, and it runs between the map updates: a role that changes
    // there is seen in the next turn, and none does within one. The specialization is no part of what is kept.
    struct Slot
    {
        uint64 Turn = 0;
        Player const* Who = nullptr;
        Group const* In = nullptr;
        uint8 Role = 0;
    };
    constinit thread_local std::array<Slot, 64> slots{};
    std::uintptr_t const place = reinterpret_cast<std::uintptr_t>(member) >> 6;
    Slot& slot = slots[(place ^ (place >> 8)) % slots.size()];
    if (slot.Turn != BotTurnMemo::t_turn || slot.Who != member || slot.In != group)
        slot = { BotTurnMemo::t_turn, member, group, ask() };
    return slot.Role;
}

uint8 BotLfgMgr::GetStagedFinderRole(ObjectGuid guid) const
{
    std::map<ObjectGuid, uint8>::const_iterator staged = _stagedFinderRole.find(guid);
    return staged == _stagedFinderRole.end() ? 0 : staged->second;
}

void BotLfgMgr::SetStagedFinderRole(ObjectGuid guid, uint8 role)
{
    if (role)
        _stagedFinderRole[guid] = role;
    else
        _stagedFinderRole.erase(guid);
}

uint8 BotLfgMgr::QueuedRole(Player const* bot) const
{
    if (uint8 const staged = GetStagedFinderRole(bot->GetGUID()))
        return staged;
    return SpecLfgRole(bot);
}

uint8 BotLfgMgr::ClassFinderRoles(uint8 charClass)
{
    return ClassLfgRoles(charClass);
}

bool BotLfgMgr::ClassCanFillHealer(Player const* bot)
{
    if (!bot)
        return false;

    return (AllowedLfgRoles(bot) & lfg::PLAYER_ROLE_HEALER) != 0;
}

bool BotLfgMgr::IsPartyTank(Player const* member) const
{
    if (!member)
        return false;

    // An explicit role - the finder's for this run, or the seat a fill put the
    // member in - decides on its own, and it decides *both* ways: a member a role
    // is held for is a tank when that role carries the tank bit and is not one
    // when it does not. The specialization is the fallback for a member no role
    // is held for (an all-bot party, a solo run), never a second opinion that can
    // override the seat: a hybrid class may declare tank while specced damage,
    // and a damage-seated member specced into tank is not this run's tank.
    // `PLAYER_ROLE_LEADER` is queue bookkeeping, not a role, so it is masked out
    // before the role is asked whether it says anything at all.
    uint8 const role = GetRole(member);
    if (role)
        return (role & lfg::PLAYER_ROLE_TANK) != 0;

    // The specialization's own role - the same `ChrSpecialization` column
    // `AllowedLfgRoles` and the finder's seating read. A member with no
    // specialization (a very low level character) is not a tank by spec.
    uint32 const spec = uint32(member->GetPrimarySpecialization());
    if (ChrSpecializationEntry const* entry = sChrSpecializationStore.LookupEntry(spec))
        return entry->Role == uint8(ChrSpecializationRole::Tank);

    return false;
}

std::vector<BotLfgStatus> BotLfgMgr::GetStatus() const
{
    std::vector<BotLfgStatus> statuses;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        BotLfgStatus status;
        status.Guid = info.Guid;
        status.Name = info.Name;
        status.State = uint8(sLFGMgr->GetState(info.Guid));
        status.OldState = uint8(sLFGMgr->GetOldState(info.Guid));
        status.ProposalId = sLFGMgr->GetActiveProposalIdForPlayer(info.Guid);

        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(info.Guid);
        if (assigned != _assignment.end())
        {
            status.AssignedRole = assigned->second.Role;
            status.AssignedDungeonId = assigned->second.DungeonId;
            status.AssignedSelfQueue = assigned->second.SelfQueue;
            status.EraRestoreRecordId = assigned->second.RestoreEraRecordId;
        }

        // The live timeline: the update field `LFGMgr`'s era gate reads, so the two
        // lines together show a bot that is queued in an era that is not its own.
        if (Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid))
            status.EraRecordId = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);

        // Both getters are read-only now (they answer the defaults for a guid not
        // in LFG), so the whole fleet can be polled without growing the stores.
        status.Roles = sLFGMgr->GetRoles(info.Guid);
        lfg::LfgDungeonSet const& dungeons = sLFGMgr->GetSelectedDungeons(info.Guid);
        if (!dungeons.empty())
            status.DungeonId = *dungeons.begin();

        statuses.push_back(status);
    }

    return statuses;
}
