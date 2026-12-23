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


#include "PreyHuntMgr.h"
#include "AdventureMapPackets.h"
#include "Containers.h"
#include "Conversation.h"
#include "ConversationDataStore.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "ConditionMgr.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "GameTime.h"
#include "GossipDef.h"
#include "Log.h"
#include "Map.h"
#include "MapUtils.h"
#include "MiscPackets.h"
#include "NPCPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "PreyRewards.h"
#include "QuestDef.h"
#include "Random.h"
#include "SpellAuras.h"
#include "TemporarySummon.h"
#include "TerrainMgr.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include "WorldStateMgr.h"
#include <algorithm>
#include <mutex>

using namespace Prey;

namespace
{
enum PreyDataElements : uint32
{
    ELEMENT_TARGET          = 137,
    ELEMENT_DIFFICULTY      = 140,
    ELEMENT_ZONE            = 141,
    ELEMENT_PROGRESS        = 143,
    ELEMENT_STAGE           = 144,
    ELEMENT_ACCOUNT_UNLOCKED_DIFFICULTY = 188,
    ELEMENT_TOTAL_SECONDS   = 308,  // read by the banner's WorldStateExpressions 49752, 49754 and 49756
    ELEMENT_MAX_PROGRESS    = 462
};

enum PreyPlayerConditions : uint32
{
    PLAYER_CONDITION_CAMPAIGN_COMPLETE  = 144922    // of every hunt's AdventureMapPOI
};

enum PreySpells : uint32
{
    SPELL_RESET_DATA                = 1240631,
    SPELL_ON_THE_HUNT               = 1241102,
    SPELL_HUNT_YOUR_PREY_CREDIT     = 1241319,
    SPELL_AMBUSH_BLOCKER            = 1241566,
    SPELL_ACTIVE_AMBUSH             = 1241561,
    SPELL_AMBUSH_HEALTH_HARD        = 1241573,
    SPELL_AMBUSH_HEALTH_NIGHTMARE   = 1241574,
    SPELL_FALLBACK                  = 1241601,
    SPELL_MAP_VALIDATION            = 1241863,
    SPELL_DISARM_TRAP               = 1242005,
    SPELL_ASTALORS_CHALLENGE        = 1248063,
    SPELL_TORMENT_STACKS            = 1245570,
    SPELL_TORMENT                   = 1245574,
    SPELL_PERSONAL_PHASE            = 1248794,
    SPELL_FINAL_STRIKE              = 1259096,
    SPELL_AMBUSH                    = 1259781,
    SPELL_RECOVERING_STRENGTH       = 1260245,
    SPELL_RIPOSTE                   = 1260432,
    SPELL_PERSONAL_PHASE_CLEANUP    = 1269688,
    SPELL_EMPOWER_ANGUISH           = 1270993,
    SPELL_KILL_CLEANUP              = 1272851,
    SPELL_OPEN_SANCTUM_PORTAL       = 1283728,
    SPELL_ACTIVE_HUNT               = 1277861,
    SPELL_AMBUSH_ALERT              = 1282933,
    SPELL_TORMENTS                  = 1297318,
    SPELL_AFFLICTED_SOUL            = 1306913,
    SPELL_TORMENTED_SOUL            = 1306916,
    SPELL_AFFLICTED_SOUL_CHEST      = 1306917,
    SPELL_TORMENTED_SOUL_CHEST      = 1306918
};

enum PreyCreatures : uint32
{
    CREDIT_TRAP_DISARMED            = 248877,
    CREDIT_TARGET_SELECTED          = 250486,
    CREDIT_TARGET_SLAIN             = 253450,
    NPC_COALESCING_ANGUISH          = 257203,
    NPC_COALESCED_ANGUISH           = 257205,
    NPC_AMBUSH_TRAIL                = 271689
};

constexpr uint32 GO_REMNANT_OF_ANGUISH = 555631;
constexpr uint32 GO_SANCTUM_PORTAL = 630870;
constexpr int32 SANCTUM_PORTAL_JOURNEY_RANK = 1;    // RenownRewards.db2 1882, "I Summon Thee"
constexpr uint32 ITEM_DISARMED_TRAP = 255825;
constexpr uint32 CURRENCY_REMNANT_OF_ANGUISH = 3392;
constexpr uint32 PHASE_PREY_PERSONAL = 27237;
constexpr int32 UI_EVENT_TOAST_FIRST_TARGET = 297;          // "Prey: Magister Sunbreaker", one per target in the order of the target index
constexpr int32 UI_EVENT_TOAST_FIRST_COILED_ISLE = 496;     // "Prey: Janoa the Fang"
constexpr int32 UI_EVENT_TOAST_REVEALED = 327;
constexpr int32 UI_EVENT_TOAST_PREY_DEFEATED = 341;
constexpr int32 GOSSIP_NPC_OPTION_HUNT_TABLE = 59105;

// The Hunt Table's offers: one world state per target, whose value names the zone and the difficulty.
// Targets 1-30: 0 no offer, 1-12 the four zones of Quel'Thalas by difficulty, 13 and 14 two Hard hunts on the Coiled Isle.
// Targets 31-34 are Nightmare hunts: 3, 6, 9, 12 the four zones, 0 the Coiled Isle.
constexpr int32 WORLD_STATE_OFFER_BASE = 28969;
constexpr int32 WORLD_STATE_ISLE_TARGET_OFFER_BASE = 30598;
constexpr uint8 LAST_ROTATING_TARGET = 30;
constexpr uint8 LAST_TARGET = 34;
constexpr uint8 FIRST_COILED_ISLE_TARGET = 31;
constexpr uint8 ZONE_COILED_ISLE = 5;
constexpr int32 OFFER_COILED_ISLE_HARD = 13;

constexpr Milliseconds UPDATE_INTERVAL = 500ms;
constexpr Milliseconds AMBUSH_DURATION = 60s;
constexpr Milliseconds FALLBACK_DURATION = 2s;
constexpr Milliseconds TRAIL_DURATION = 65s;
constexpr Milliseconds WOUNDED_DURATION = 30s;
constexpr Milliseconds REMNANT_DURATION = 300s;
constexpr Milliseconds OBJECT_DURATION = 10min;
constexpr Milliseconds TARGET_DELAY = 3s;
constexpr Milliseconds SANCTUM_PORTAL_DELAY = 3s;   // read off retail videos: 2.3 s and 3.5 s after the kill
constexpr Milliseconds SANCTUM_PORTAL_RETRY = 1s;
constexpr Milliseconds DEFEATED_BANNER_DELAY = 500ms;  // the total time reaches the client first; videos show the banner within 1 s
constexpr float HUNT_TABLE_RANGE = 10.0f;
constexpr float OBJECT_LOSE_DISTANCE = 200.0f;
constexpr float CRYSTAL_SPAWN_DISTANCE = 120.0f;
constexpr float SANCTUM_PORTAL_SEARCH_DISTANCE = 60.0f;
constexpr float TARGET_LEASH_DISTANCE = 100.0f;
constexpr float TRAP_SPRING_DISTANCE = 1.5f;
constexpr float LEVEL_GROUND_RADIUS = 3.0f;
constexpr float LEVEL_GROUND_MAX_STEP = 1.0f;
constexpr float TRAIL_REACH_DISTANCE = 4.0f;
constexpr float AMBUSH_FLEE_HEALTH_PCT = 50.0f;
// shares counted in retail hunts on video
constexpr float DISARMED_TRAP_REMNANT_CHANCE = 25.0f;
constexpr float COALESCING_ANGUISH_CHANCE = 5.0f;
constexpr uint32 TORMENT_MAX_STACKS = 10;

// creature_text groups of the ambushers
constexpr uint8 TEXT_AMBUSH = 0;
constexpr uint8 TEXT_AMBUSH_FLEE = 1;

constexpr std::array<char const*, size_t(Activity::Max)> ActivityNames =
{
    "rare kill", "treasure", "world quest", "coalescing anguish", "trap disarmed", "remnant of anguish", "ambush survived", "riposte"
};

uint32 GetElement(Player const* player, uint32 element)
{
    std::variant<int64, float> value = player->GetDataElementCharacter(element);
    if (int64 const* intValue = std::get_if<int64>(&value))
        return uint32(*intValue);
    return 0;
}

void SetElement(Player* player, uint32 element, uint32 value)
{
    player->SetDataElementCharacter(element, int64(value));
}

// An Afflicted or Tormented Soul the hunter used before this Nightmare hunt; the better one counts first
uint32 GetSoulAura(Player const* player, HuntTarget const& target)
{
    if (target.Difficulty != Prey::HuntDifficulty::Nightmare)
        return 0;

    for (uint32 aura : { SPELL_TORMENTED_SOUL, SPELL_AFFLICTED_SOUL })
        if (player->HasAura(aura))
            return aura;
    return 0;
}

// The soul's own spell gives the chest and removes the soul's aura
void GiveSoulChest(Player* player, HuntTarget const& target)
{
    uint32 const aura = GetSoulAura(player, target);
    if (!aura)
        return;

    bool const given = player->GetPreyRewards()->AddBonusChest(uint8(target.Difficulty));
    if (given)
        player->CastSpell(player, aura == SPELL_TORMENTED_SOUL ? SPELL_TORMENTED_SOUL_CHEST : SPELL_AFFLICTED_SOUL_CHEST, true);
    else
        player->RemoveAurasDueToSpell(aura);

    TC_LOG_INFO("server.prey", "Prey hunt: {} ends the hunt of soul {}, bonus chest {}", player->GetName(), aura, given ? "given" : "already given this week");
}

bool IsPreyObjectDespawned(Player const* player, HuntObject const& object)
{
    if (object.Type == ObjectType::Remnant)
        return !ObjectAccessor::GetGameObject(*player, object.Guid);
    return !ObjectAccessor::GetCreature(*player, object.Guid);
}

void Despawn(Player* player, HuntObject const& object, Milliseconds delay = 0ms)
{
    if (object.Type == ObjectType::Remnant)
    {
        if (GameObject* go = ObjectAccessor::GetGameObject(*player, object.Guid))
            go->DespawnOrUnsummon(delay);
    }
    else if (Creature* creature = ObjectAccessor::GetCreature(*player, object.Guid))
        creature->DespawnOrUnsummon(delay);
}

void ShowToast(Player* player, int32 toastId)
{
    WorldPackets::Misc::PlayerShowUiEventToast toast;
    toast.Toast.UiEventToastID = toastId;
    player->SendDirectMessage(toast.Write());
}
}

struct PreyHuntMgr::Hunt
{
    HuntTarget const* Target = nullptr;
    std::vector<HuntObject> Objects;
    GuidUnorderedSet OpenedChests;
    time_t AcceptTime = 0;
    TimePoint NextObject = TimePoint::min();
    TimePoint NextAmbushRoll = TimePoint::min();
    TimePoint AmbushEnd = TimePoint::min();
    TimePoint TargetSpawn = TimePoint::max();
    bool AmbusherFlees = false;
    bool Scheduled = false;

    HuntObject* Find(ObjectType type)
    {
        auto itr = std::ranges::find(Objects, type, &HuntObject::Type);
        return itr != Objects.end() ? &*itr : nullptr;
    }

    HuntObject const* Find(ObjectGuid guid) const
    {
        auto itr = std::ranges::find(Objects, guid, &HuntObject::Guid);
        return itr != Objects.end() ? &*itr : nullptr;
    }

    void Forget(ObjectGuid guid)
    {
        std::erase_if(Objects, [guid](HuntObject const& object) { return object.Guid == guid; });
    }

    Creature* Summon(Player* player, ObjectType type, uint32 entry, Position const& pos, TempSummonType despawnType, Milliseconds duration)
    {
        TempSummon* summon = player->SummonCreature(entry, pos, despawnType, duration, 0, 0, player->GetGUID());
        if (summon)
            Objects.push_back({ .Type = type, .Guid = summon->GetGUID(), .Pos = pos });
        else
            TC_LOG_ERROR("server.prey", "Prey hunt: creature {} of {}'s hunt could not be summoned at {}", entry, player->GetName(), pos.ToString());
        return summon;
    }
};

class PreyHuntMgr::UpdateEvent : public BasicEvent
{
public:
    UpdateEvent(Player* player, std::shared_ptr<Hunt> hunt) : _player(player), _hunt(std::move(hunt)) { }

    bool Execute(uint64 /*e_time*/, uint32 /*p_time*/) override
    {
        // a hunt that ended, or that a new one replaced, stops here
        if (sPreyHuntMgr->GetHunt(_player) != _hunt)
            return true;

        if (_player->IsInWorld() && !_player->IsBeingTeleported())
            sPreyHuntMgr->Update(_player, *_hunt);

        _player->m_Events.AddEvent(this, _player->m_Events.CalculateTime(UPDATE_INTERVAL));
        return false;
    }

    void Abort(uint64 /*e_time*/) override
    {
        _hunt->Scheduled = false;
    }

private:
    Player* _player;
    std::shared_ptr<Hunt> _hunt;
};

PreyHuntMgr::PreyHuntMgr() = default;
PreyHuntMgr::~PreyHuntMgr() = default;

PreyHuntMgr* PreyHuntMgr::Instance()
{
    static PreyHuntMgr instance;
    return &instance;
}

void PreyHuntMgr::LoadFromDB()
{
    uint32 oldMSTime = getMSTime();

    _zones.clear();
    _targets.clear();
    _values.clear();
    _questIds.clear();
    _lines.clear();

    if (QueryResult result = WorldDatabase.Query("SELECT Zone, MapID, AreaID, KillAnguishChance FROM prey_hunt_zone"))
    {
        do
        {
            Field* fields = result->Fetch();
            HuntZone zone;
            zone.Zone = fields[0].GetUInt8();
            zone.MapId = fields[1].GetUInt32();
            zone.AreaId = fields[2].GetUInt32();
            zone.KillAnguishChance = fields[3].GetFloat();
            if (!zone.Zone || !sMapStore.LookupEntry(zone.MapId) || !sAreaTableStore.LookupEntry(zone.AreaId))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_hunt_zone` has zone {} with map {} or area {} that does not exist, skipped", zone.Zone, zone.MapId, zone.AreaId);
                continue;
            }
            _zones.push_back(zone);
        } while (result->NextRow());
    }

    //                                                          0           1         2           3              4           5         6            7                  8                 9                10
    if (QueryResult result = WorldDatabase.Query("SELECT Difficulty, MaxProgress, RareKill, Treasure, WorldQuest, CoalescingAnguish, TrapDisarmed, RemnantOfAnguish, AmbushSurvived, Riposte, AmbushLost, "
    //         11            12                13          14                  15           16              17                 18                 19
        "AmbushChance, TrapAmbushChance, TrapDamage, DisarmedTrapChance, ObjectCount, ObjectInterval, ObjectMinDistance, ObjectMaxDistance, RemnantCurrency FROM prey_hunt_value"))
    {
        do
        {
            Field* fields = result->Fetch();
            HuntValues values;
            values.MaxProgress = fields[1].GetUInt16();
            for (size_t i = 0; i < values.Progress.size(); ++i)
                values.Progress[i] = fields[2 + i].GetUInt16();
            values.AmbushLost = fields[10].GetUInt16();
            values.AmbushChance = fields[11].GetFloat();
            values.TrapAmbushChance = fields[12].GetFloat();
            values.TrapDamage = fields[13].GetFloat();
            values.DisarmedTrapChance = fields[14].GetFloat();
            values.ObjectCount = fields[15].GetUInt8();
            values.ObjectInterval = Seconds(fields[16].GetUInt16());
            values.ObjectMinDistance = fields[17].GetFloat();
            values.ObjectMaxDistance = fields[18].GetFloat();
            values.RemnantCurrency = fields[19].GetUInt16();
            if (!values.MaxProgress)
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_hunt_value` has difficulty {} with MaxProgress 0, skipped", fields[0].GetUInt8());
                continue;
            }
            _values[fields[0].GetUInt8()] = values;
        } while (result->NextRow());
    }

    //                                                     0       1     2           3            4         5         6         7             8            9              10
    if (QueryResult result = WorldDatabase.Query("SELECT QuestID, Zone, Difficulty, TargetIndex, CrystalX, CrystalY, CrystalZ, CrystalEntry, TargetEntry, AmbusherEntry, TrapEntry FROM prey_hunt_target ORDER BY TargetIndex, Zone"))
    {
        do
        {
            Field* fields = result->Fetch();
            HuntTarget target;
            target.QuestId = fields[0].GetUInt32();
            target.Zone = fields[1].GetUInt8();
            target.Difficulty = HuntDifficulty(fields[2].GetUInt8());
            target.TargetIndex = fields[3].GetUInt8();
            target.CrystalEntry = fields[7].GetUInt32();
            target.TargetEntry = fields[8].GetUInt32();
            target.AmbusherEntry = fields[9].GetUInt32();
            target.TrapEntry = fields[10].GetUInt32();

            HuntZone const* zone = GetZone(target.Zone);
            bool valid = zone && _values.contains(uint8(target.Difficulty)) && sObjectMgr->GetQuestTemplate(target.QuestId)
                && target.TargetIndex && target.TargetIndex <= LAST_TARGET;
            for (uint32 entry : { target.CrystalEntry, target.TargetEntry, target.AmbusherEntry, target.TrapEntry })
                valid = valid && sObjectMgr->GetCreatureTemplate(entry);
            if (!valid)
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_hunt_target` has quest {} zone {} with an unknown quest, zone, difficulty, target index or creature, skipped", target.QuestId, target.Zone);
                continue;
            }

            target.Crystal = WorldLocation(zone->MapId, fields[4].GetFloat(), fields[5].GetFloat(), fields[6].GetFloat());
            _questIds.insert(target.QuestId);
            _targets.push_back(target);
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT TargetIndex, Event, ConversationID FROM prey_hunt_line"))
    {
        do
        {
            Field* fields = result->Fetch();
            Line const line{ .TargetIndex = fields[0].GetUInt8(), .Event = LineEvent(fields[1].GetUInt8()), .ConversationId = fields[2].GetUInt32() };
            if (line.TargetIndex > LAST_TARGET || line.Event >= LineEvent::Max || !sConversationDataStore->GetConversationTemplate(line.ConversationId))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_hunt_line` has target {} event {} with an unknown target index, event or conversation {}, skipped",
                    line.TargetIndex, uint32(line.Event), line.ConversationId);
                continue;
            }
            _lines.push_back(line);
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} Prey hunt targets and {} lines in {} ms", _targets.size(), _lines.size(), GetMSTimeDiffToNow(oldMSTime));
}

int32 PreyHuntMgr::GetOfferWorldState(HuntTarget const& target)
{
    return (target.TargetIndex > LAST_ROTATING_TARGET ? WORLD_STATE_ISLE_TARGET_OFFER_BASE : WORLD_STATE_OFFER_BASE) + target.TargetIndex;
}

int32 PreyHuntMgr::GetOfferValue(HuntTarget const& target)
{
    if (target.Zone != ZONE_COILED_ISLE)
        return 3 * (target.Zone - 1) + int32(target.Difficulty);

    if (target.TargetIndex > LAST_ROTATING_TARGET)
        return 0;

    // which of the isle's two Hard places a target takes is an estimate: both are on the map of every Hard quest
    return OFFER_COILED_ISLE_HARD + (target.TargetIndex + 1) % 2;
}

void PreyHuntMgr::UpdateOffers()
{
    // The offers change with the daily reset, an estimate: no source gives the period.
    uint32 const period = uint32(sWorld->GetNextDailyQuestsResetTime() / DAY);

    std::map<int32, std::vector<HuntTarget const*>> rotating;           // by offer value: one target each
    std::map<uint8, std::vector<HuntTarget const*>> alwaysOffered;      // by target: one zone each
    std::map<int32, int32> offers;                                      // world state -> value
    for (HuntTarget const& target : _targets)
    {
        if (target.TargetIndex > LAST_ROTATING_TARGET)
            alwaysOffered[target.TargetIndex].push_back(&target);
        else
        {
            rotating[GetOfferValue(target)].push_back(&target);
            offers[GetOfferWorldState(target)] = 0;
        }
    }

    for (auto& [value, candidates] : rotating)
    {
        std::erase_if(candidates, [&](HuntTarget const* target) { return offers[GetOfferWorldState(*target)] != 0; });
        if (!candidates.empty())
            offers[GetOfferWorldState(*candidates[period % candidates.size()])] = value;
    }

    // the targets are in different zones
    for (auto const& [targetIndex, candidates] : alwaysOffered)
    {
        HuntTarget const* target = candidates[(period + targetIndex) % candidates.size()];
        offers[GetOfferWorldState(*target)] = GetOfferValue(*target);
    }

    for (auto const& [worldState, value] : offers)
        WorldStateMgr::SetValue(worldState, value, false, nullptr);
}

bool PreyHuntMgr::OpenHuntTable(Player* player, Creature* table)
{
    if (!player->IsAlive() || !player->IsWithinDistInMap(table, HUNT_TABLE_RANGE))
        return false;

    player->CastSpell(player, SPELL_MAP_VALIDATION, true);
    player->PlayerTalkClass->GetInteractionData().StartInteraction(table->GetGUID(), PlayerInteractionType::AdventureMap);

    WorldPackets::NPC::GossipOptionNPCInteraction npcInteraction;
    npcInteraction.GossipGUID = table->GetGUID();
    npcInteraction.GossipNpcOptionID = GOSSIP_NPC_OPTION_HUNT_TABLE;
    player->SendDirectMessage(npcInteraction.Write());

    TC_LOG_INFO("server.prey", "Prey hunt: {} opened the Hunt Table", player->GetName());
    return true;
}

bool PreyHuntMgr::IsAtHuntTable(Player const* player) const
{
    return player->HasAura(SPELL_MAP_VALIDATION);
}

bool PreyHuntMgr::UpdateHuntTable(Player* player, Creature const* table)
{
    if (player->PlayerTalkClass->GetInteractionData().IsInteractingWith(table->GetGUID(), PlayerInteractionType::AdventureMap)
        && player->IsWithinDistInMap(table, HUNT_TABLE_RANGE))
        return true;

    player->RemoveAurasDueToSpell(SPELL_MAP_VALIDATION);
    TC_LOG_INFO("server.prey", "Prey hunt: {} left the Hunt Table", player->GetName());
    return false;
}

std::vector<HuntTarget const*> PreyHuntMgr::GetOffers() const
{
    std::vector<HuntTarget const*> offers;
    for (HuntTarget const& target : _targets)
        if (WorldStateMgr::GetValue(GetOfferWorldState(target), nullptr) == GetOfferValue(target))
            offers.push_back(&target);
    return offers;
}

bool PreyHuntMgr::IsShownOnMap(Player const* player, uint32 questId)
{
    return std::ranges::any_of(sAdventureMapPOIStore, [&](AdventureMapPOIEntry const* poi)
    {
        return poi->QuestID == questId && player->MeetPlayerCondition(poi->PlayerConditionID);
    });
}

bool PreyHuntMgr::IsUnlocked(Player const* player)
{
    std::variant<int64, float> const element = player->GetDataElementAccount(ELEMENT_ACCOUNT_UNLOCKED_DIFFICULTY);
    int64 const* unlocked = std::get_if<int64>(&element);
    return unlocked && *unlocked >= int64(HuntDifficulty::Normal);
}

bool PreyHuntMgr::IsCampaignComplete(Player const* player)
{
    return ConditionMgr::IsPlayerMeetingCondition(player, PLAYER_CONDITION_CAMPAIGN_COMPLETE);
}

bool PreyHuntMgr::CanAcceptHunt(Player const* player, uint32 questId) const
{
    if (!IsAtHuntTable(player) || GetActiveTarget(player) || !sPreyRewardMgr->CanStartHunt(player) || !IsShownOnMap(player, questId))
        return false;

    return std::ranges::any_of(GetOffers(), [questId](HuntTarget const* target) { return target->QuestId == questId; });
}

bool PreyHuntMgr::AcceptHunt(Player* player, uint32 questId)
{
    WorldPackets::AdventureMap::AdventureMapStartQuest startQuest{ WorldPacket(CMSG_ADVENTURE_MAP_START_QUEST) };
    startQuest.QuestID = questId;
    player->GetSession()->HandleAdventureMapStartQuest(startQuest);

    HuntTarget const* target = GetActiveTarget(player);
    return target && target->QuestId == questId;
}

HuntTarget const* PreyHuntMgr::GetActiveTarget(Player const* player) const
{
    uint32 const targetIndex = GetElement(player, ELEMENT_TARGET);
    if (!targetIndex)
        return nullptr;

    uint32 const difficulty = GetElement(player, ELEMENT_DIFFICULTY);
    uint32 const zone = GetElement(player, ELEMENT_ZONE);
    auto itr = std::ranges::find_if(_targets, [=](HuntTarget const& target)
    {
        return target.TargetIndex == targetIndex && uint32(target.Difficulty) == difficulty && target.Zone == zone;
    });
    return itr != _targets.end() ? &*itr : nullptr;
}

Optional<HuntStatus> PreyHuntMgr::GetHuntStatus(Player const* player) const
{
    HuntTarget const* target = GetActiveTarget(player);
    if (!target)
        return {};

    HuntStatus status;
    status.Target = target;
    status.Zone = GetZone(target->Zone);
    status.Progress = GetElement(player, ELEMENT_PROGRESS);
    status.MaxProgress = GetElement(player, ELEMENT_MAX_PROGRESS);
    if (player->GetQuestStatus(target->QuestId) == QUEST_STATUS_COMPLETE)
        status.Stage = Stage::Slain;
    else if (GetElement(player, ELEMENT_STAGE) == uint32(Stage::Revealed))
        status.Stage = Stage::Revealed;
    else
        status.Stage = Stage::Hunting;
    return status;
}

std::vector<HuntObject> PreyHuntMgr::GetHuntObjects(Player const* player) const
{
    std::vector<HuntObject> objects;
    if (std::shared_ptr<Hunt> hunt = GetHunt(player))
    {
        objects = hunt->Objects;
        for (HuntObject& object : objects)
            if (Creature const* creature = object.Type != ObjectType::Remnant ? ObjectAccessor::GetCreature(*player, object.Guid) : nullptr)
                object.Pos = creature->GetPosition();
    }
    return objects;
}

bool PreyHuntMgr::GivesKillCredit(HuntTarget const& target, uint32 creditEntry)
{
    return std::ranges::contains(sObjectMgr->GetCreatureTemplate(target.TargetEntry)->KillCredit, creditEntry);
}

bool PreyHuntMgr::IsHuntKillCredit(uint32 creditEntry) const
{
    return creditEntry && std::ranges::any_of(_targets, [=](HuntTarget const& target) { return GivesKillCredit(target, creditEntry); });
}

bool PreyHuntMgr::IsInHuntZone(Player const* player) const
{
    HuntTarget const* target = GetActiveTarget(player);
    HuntZone const* zone = target ? GetZone(target->Zone) : nullptr;
    return zone && player->GetMapId() == zone->MapId && DB2Manager::IsInArea(player->GetAreaId(), zone->AreaId);
}

bool PreyHuntMgr::IsInZone(HuntZone const& zone, WorldLocation const& place)
{
    return place.GetMapId() == zone.MapId && DB2Manager::IsInArea(sTerrainMgr.GetAreaId(PhasingHandler::GetEmptyPhaseShift(), place), zone.AreaId);
}

bool PreyHuntMgr::IsAmbushed(Player const* player) const
{
    std::shared_ptr<Hunt> hunt = GetHunt(player);
    return hunt && hunt->Find(ObjectType::Ambusher);
}

bool PreyHuntMgr::OfferHunt(uint32 questId, uint8 zone) const
{
    auto itr = std::ranges::find_if(_targets, [=](HuntTarget const& target) { return target.QuestId == questId && target.Zone == zone; });
    if (itr == _targets.end())
        return false;

    WorldStateMgr::SetValue(GetOfferWorldState(*itr), GetOfferValue(*itr), false, nullptr);
    return true;
}

bool PreyHuntMgr::SetHuntProgress(Player* player, uint32 progress)
{
    std::shared_ptr<Hunt> hunt = GetHunt(player);
    if (!hunt || GetElement(player, ELEMENT_STAGE) != uint32(Stage::Hunting))
        return false;

    SetProgress(player, *hunt, progress, "command");
    return true;
}

bool PreyHuntMgr::OfferReward(Player* player)
{
    HuntTarget const* target = GetActiveTarget(player);
    Quest const* quest = target ? sObjectMgr->GetQuestTemplate(target->QuestId) : nullptr;
    if (!quest || player->GetQuestStatus(target->QuestId) != QUEST_STATUS_COMPLETE)
        return false;

    player->PlayerTalkClass->SendQuestGiverOfferReward(quest, player->GetGUID(), true);
    return true;
}

bool PreyHuntMgr::CompleteHunt(Player* player)
{
    HuntTarget const* target = GetActiveTarget(player);
    Quest const* quest = target ? sObjectMgr->GetQuestTemplate(target->QuestId) : nullptr;
    if (!quest || player->GetQuestStatus(target->QuestId) != QUEST_STATUS_COMPLETE || !player->CanRewardQuest(quest, false))
        return false;

    player->RewardQuest(quest, LootItemType::Item, 0, player);
    return true;
}

void PreyHuntMgr::OnQuestStatusChange(Player* player, uint32 questId)
{
    if (!IsHuntQuest(questId))
    {
        Quest const* quest = GetHunt(player) ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (quest && quest->IsWorldQuest() && player->GetQuestStatus(questId) == QUEST_STATUS_REWARDED && IsInHuntZone(player))
            if (std::shared_ptr<Hunt> hunt = GetHunt(player))
                AddProgress(player, *hunt, Activity::WorldQuest);
        return;
    }

    HuntTarget const* active = GetActiveTarget(player);
    if (active && active->QuestId != questId)
        return;

    if (player->FindQuestSlot(questId) < MAX_QUEST_LOG_SIZE)
    {
        if (active)
            return;

        auto isAccepted = [questId](HuntTarget const* target) { return target->QuestId == questId; };
        std::vector<HuntTarget const*> const offers = GetOffers();
        if (auto itr = std::ranges::find_if(offers, isAccepted); itr != offers.end())
            StartHunt(player, **itr);
        else
            TC_LOG_ERROR("server.prey", "Prey hunt: {} took quest {}, which the Hunt Table does not offer; no hunt started", player->GetName(), questId);
        return;
    }

    if (!active)
        return;

    bool const rewarded = player->IsQuestRewarded(questId) || !player->SatisfyQuestWeek(sObjectMgr->GetQuestTemplate(questId), false);
    std::shared_ptr<Hunt> const hunt = GetHunt(player);
    ResetHunt(player);
    if (rewarded)
    {
        SayLine(player, *active, LineEvent::TurnedIn);
        if (hunt && hunt->AcceptTime)
            ShowDefeatedBanner(player, hunt->AcceptTime);
    }

    TC_LOG_INFO("server.prey", "Prey hunt: {} {} quest {}, the hunt's state is reset", player->GetName(), rewarded ? "turned in" : "dropped", questId);
}

void PreyHuntMgr::OnLogin(Player* player)
{
    player->RemoveAurasDueToSpell(SPELL_MAP_VALIDATION);
    player->GetPreyRewards()->UpdateHuntsAvailable();

    if (!GetElement(player, ELEMENT_TARGET))
        return;

    HuntTarget const* target = GetActiveTarget(player);
    if (!target || player->FindQuestSlot(target->QuestId) >= MAX_QUEST_LOG_SIZE)
    {
        TC_LOG_INFO("server.prey", "Prey hunt: {} no longer has the quest of its hunt, the hunt's state is reset", player->GetName());
        ResetHunt(player);
        return;
    }

    ResumeHunt(player);
}

void PreyHuntMgr::OnLogout(Player* player)
{
    std::shared_ptr<Hunt> hunt;
    {
        std::unique_lock lock(_huntsLock);
        auto itr = _hunts.find(player->GetGUID());
        if (itr == _hunts.end())
            return;
        hunt = std::move(itr->second);
        _hunts.erase(itr);
        // a chest already counted stays counted when the hunter logs in again
        if (!hunt->OpenedChests.empty())
            _openedChests[player->GetGUID()] = std::move(hunt->OpenedChests);
    }
    if (player->IsInWorld())
        RemoveObjects(player, *hunt);
}

void PreyHuntMgr::OnCreatureKill(Player* killer, Creature* killed)
{
    CreatureClassifications const classification = killed->GetCreatureClassification();
    bool const isRare = classification == CreatureClassifications::Rare || classification == CreatureClassifications::RareElite;

    auto credit = [&](Player* player)
    {
        std::shared_ptr<Hunt> hunt = GetHunt(player);
        if (!hunt || !player->IsAtGroupRewardDistance(killed) || !IsInHuntZone(player))
            return;

        if (isRare)
            AddProgress(player, *hunt, Activity::RareKill);
        else
            LeaveCoalescingAnguish(player, *hunt, killed);
    };

    if (!killed->GetTapList().contains(killer->GetGUID()))
        credit(killer);
    for (ObjectGuid const& guid : killed->GetTapList())
        if (Player* player = ObjectAccessor::GetPlayer(*killed, guid))
            credit(player);
}

void PreyHuntMgr::LeaveCoalescingAnguish(Player* player, Hunt& hunt, Creature const* killed) const
{
    HuntZone const* zone = GetZone(hunt.Target->Zone);
    if (!zone || GetElement(player, ELEMENT_STAGE) != uint32(Stage::Hunting) || hunt.Find(killed->GetGUID())
        || hunt.Find(ObjectType::CoalescingAnguish) || hunt.Find(ObjectType::CoalescedAnguish)
        || !player->isHonorOrXPTarget(killed) || !roll_chance(zone->KillAnguishChance))
        return;

    if (hunt.Summon(player, ObjectType::CoalescingAnguish, NPC_COALESCING_ANGUISH, killed->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, OBJECT_DURATION))
        TC_LOG_INFO("server.prey", "Prey hunt: {} killed by {} left a Coalescing Anguish", killed->GetName(), player->GetName());
}

void PreyHuntMgr::OnChestOpened(Player* player, GameObject const* chest)
{
    std::shared_ptr<Hunt> hunt = GetHunt(player);
    if (!hunt || chest->GetGoType() != GAMEOBJECT_TYPE_CHEST || chest->GetGOInfo()->chest.questID || !IsInHuntZone(player))
        return;

    // an ore vein or a herb is a chest behind a profession lock
    if (LockEntry const* lock = sLockStore.LookupEntry(chest->GetGOInfo()->GetLockId()))
        for (size_t i = 0; i < lock->Type.size(); ++i)
            if (lock->Type[i] == LOCK_KEY_SKILL && SkillByLockType(LockType(lock->Index[i])) != SKILL_NONE)
                return;

    if (hunt->OpenedChests.insert(chest->GetGUID()).second)
        AddProgress(player, *hunt, Activity::Treasure);
}

void PreyHuntMgr::OnObjectUsed(Player* player, Creature* creature, uint32 spellId)
{
    std::shared_ptr<Hunt> hunt = GetHunt(player);
    HuntObject const* found = hunt ? hunt->Find(creature->GetGUID()) : nullptr;
    if (!found)
        return;

    HuntObject const object = *found;
    switch (object.Type)
    {
        case ObjectType::CoalescingAnguish:
            if (spellId != SPELL_EMPOWER_ANGUISH)
                return;
            hunt->Forget(object.Guid);
            if (Creature* add = hunt->Summon(player, ObjectType::CoalescedAnguish, NPC_COALESCED_ANGUISH, creature->GetPosition(), TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60s))
            {
                add->SetFaction(FACTION_MONSTER);
                add->EngageWithTarget(player);
            }
            creature->DespawnOrUnsummon();
            break;
        case ObjectType::Trap:
            if (spellId != SPELL_DISARM_TRAP)
                return;
            hunt->Forget(object.Guid);
            creature->DespawnOrUnsummon();
            player->KilledMonsterCredit(CREDIT_TRAP_DISARMED);
            if (roll_chance(GetValues(*hunt->Target).DisarmedTrapChance))
            {
                // a hunter who carries the most traps allowed gets no more, without an inventory complaint
                ItemPosCountVec dest;
                if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, ITEM_DISARMED_TRAP, 1) == EQUIP_ERR_OK)
                    player->AddItem(ITEM_DISARMED_TRAP, 1);
            }
            if (roll_chance(DISARMED_TRAP_REMNANT_CHANCE))
                SpawnRemnant(player, *hunt, object.Pos);
            AddProgress(player, *hunt, Activity::TrapDisarmed);
            if (roll_chance(GetValues(*hunt->Target).TrapAmbushChance))
                StartAmbush(player, *hunt, "trap");
            break;
        case ObjectType::WoundedPrey:
            if (spellId != SPELL_RIPOSTE)
                return;
            hunt->Forget(object.Guid);
            creature->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            creature->CastSpell(creature, SPELL_FALLBACK);
            creature->DespawnOrUnsummon(FALLBACK_DURATION);
            AddProgress(player, *hunt, Activity::Riposte);
            break;
        case ObjectType::Crystal:
            if (spellId != SPELL_ASTALORS_CHALLENGE || hunt->Find(ObjectType::Target) || hunt->TargetSpawn != TimePoint::max())
                return;
            creature->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            hunt->TargetSpawn = GameTime::Now() + TARGET_DELAY;
            TC_LOG_INFO("server.prey", "Prey hunt: {} used the crystal, target {} comes in {} s", player->GetName(), hunt->Target->TargetEntry, Seconds(3s).count());
            break;
        default:
            break;
    }
}

void PreyHuntMgr::OnRemnantUsed(Player* player, GameObject* remnant)
{
    std::shared_ptr<Hunt> hunt = GetHunt(player);
    if (!hunt || !hunt->Find(remnant->GetGUID()))
        return;

    hunt->Forget(remnant->GetGUID());
    remnant->DespawnOrUnsummon();
    if (uint32 amount = GetValues(*hunt->Target).RemnantCurrency)
        player->AddCurrency(CURRENCY_REMNANT_OF_ANGUISH, amount, CurrencyGainSource::Loot);
    AddProgress(player, *hunt, Activity::RemnantOfAnguish);
}

bool PreyHuntMgr::OnAmbusherDamaged(Creature* ambusher, uint32& damage)
{
    Player* player = ObjectAccessor::GetPlayer(*ambusher, ambusher->GetPrivateObjectOwner());
    std::shared_ptr<Hunt> hunt = player ? GetHunt(player) : nullptr;
    HuntObject const* object = hunt ? hunt->Find(ambusher->GetGUID()) : nullptr;
    if (!object || object->Type != ObjectType::Ambusher)
        return false;

    if (hunt->AmbusherFlees)
    {
        damage = 0;
        return true;
    }

    uint64 const threshold = ambusher->CountPctFromMaxHealth(AMBUSH_FLEE_HEALTH_PCT);
    if (ambusher->GetHealth() > threshold + damage)
        return false;

    damage = ambusher->GetHealth() > threshold ? uint32(ambusher->GetHealth() - threshold) : 0;

    // the next update of the hunt runs the escape, outside the damage event
    hunt->AmbusherFlees = true;
    hunt->AmbushEnd = GameTime::Now() + FALLBACK_DURATION;
    return true;
}

std::shared_ptr<PreyHuntMgr::Hunt> PreyHuntMgr::GetHunt(Player const* player) const
{
    std::shared_lock lock(_huntsLock);
    auto itr = _hunts.find(player->GetGUID());
    return itr != _hunts.end() ? itr->second : nullptr;
}

HuntValues const& PreyHuntMgr::GetValues(HuntTarget const& target) const
{
    return _values.at(uint8(target.Difficulty));
}

HuntZone const* PreyHuntMgr::GetZone(uint8 zone) const
{
    auto itr = std::ranges::find(_zones, zone, &HuntZone::Zone);
    return itr != _zones.end() ? &*itr : nullptr;
}

void PreyHuntMgr::StartHunt(Player* player, HuntTarget const& target)
{
    SetElement(player, ELEMENT_TARGET, target.TargetIndex);
    SetElement(player, ELEMENT_DIFFICULTY, uint32(target.Difficulty));
    SetElement(player, ELEMENT_ZONE, target.Zone);
    SetElement(player, ELEMENT_PROGRESS, 0);
    SetElement(player, ELEMENT_MAX_PROGRESS, GetValues(target).MaxProgress);
    SetElement(player, ELEMENT_STAGE, uint32(Stage::Hunting));
    player->KilledMonsterCredit(CREDIT_TARGET_SELECTED);

    TC_LOG_INFO("server.prey", "Prey hunt: {} accepted quest {} (target {}, zone {}, difficulty {}), progress 0/{}", player->GetName(), target.QuestId,
        target.TargetIndex, target.Zone, uint32(target.Difficulty), GetValues(target).MaxProgress);
    ResumeHunt(player);
    SayLine(player, target, LineEvent::Accepted);
    ShowToast(player, target.TargetIndex < FIRST_COILED_ISLE_TARGET ? UI_EVENT_TOAST_FIRST_TARGET + target.TargetIndex - 1
        : UI_EVENT_TOAST_FIRST_COILED_ISLE + target.TargetIndex - FIRST_COILED_ISLE_TARGET);

    if (GetSoulAura(player, target))
        if (std::shared_ptr<Hunt> hunt = GetHunt(player))
            SetProgress(player, *hunt, GetValues(target).MaxProgress, "soul");
}

void PreyHuntMgr::ResumeHunt(Player* player)
{
    std::shared_ptr<Hunt> hunt = std::make_shared<Hunt>();
    hunt->Target = GetActiveTarget(player);
    if (hunt->Target)
        if (QuestStatusData const* status = Trinity::Containers::MapGetValuePtr(player->getQuestStatusMap(), hunt->Target->QuestId))
            hunt->AcceptTime = status->AcceptTime;
    {
        std::unique_lock lock(_huntsLock);
        if (auto opened = _openedChests.extract(player->GetGUID()))
            hunt->OpenedChests = std::move(opened.mapped());
        _hunts[player->GetGUID()] = hunt;
    }

    if (Optional<HuntStatus> status = GetHuntStatus(player))
        TC_LOG_INFO("server.prey", "Prey hunt: {} hunts quest {}, stage {}, progress {}/{}", player->GetName(), hunt->Target->QuestId,
            uint32(status->Stage), status->Progress, status->MaxProgress);
    Schedule(player, hunt);
}

void PreyHuntMgr::Schedule(Player* player, std::shared_ptr<Hunt> const& hunt) const
{
    if (hunt->Scheduled)
        return;

    hunt->Scheduled = true;
    player->m_Events.AddEventAtOffset(new UpdateEvent(player, hunt), UPDATE_INTERVAL);
}

void PreyHuntMgr::ResetHunt(Player* player)
{
    std::shared_ptr<Hunt> hunt;
    {
        std::unique_lock lock(_huntsLock);
        if (auto itr = _hunts.find(player->GetGUID()); itr != _hunts.end())
        {
            hunt = std::move(itr->second);
            _hunts.erase(itr);
        }
        _openedChests.erase(player->GetGUID());
    }
    if (hunt && player->IsInWorld())
        RemoveObjects(player, *hunt);

    player->CastSpell(player, SPELL_RESET_DATA, true);
    for (uint32 spellId : { SPELL_ACTIVE_HUNT, SPELL_ON_THE_HUNT, SPELL_FINAL_STRIKE, SPELL_PERSONAL_PHASE, SPELL_AMBUSH_BLOCKER, SPELL_ACTIVE_AMBUSH })
        player->RemoveAurasDueToSpell(spellId);
    RemoveTorments(player);
    if (player->IsInWorld())
        PhasingHandler::OnConditionChange(player);
}

void PreyHuntMgr::RemoveObjects(Player* player, Hunt& hunt) const
{
    for (HuntObject const& object : hunt.Objects)
        Despawn(player, object);
    hunt.Objects.clear();
}

void PreyHuntMgr::SayLine(Player* player, HuntTarget const& target, LineEvent event) const
{
    std::vector<uint32> conversations;
    for (Line const& line : _lines)
        if (line.Event == event && (!line.TargetIndex || line.TargetIndex == target.TargetIndex))
            conversations.push_back(line.ConversationId);

    if (conversations.empty() || !player->IsInWorld())
        return;

    uint32 const conversationId = Trinity::Containers::SelectRandomContainerElement(conversations);
    if (Conversation::CreateConversation(conversationId, player, player->GetPosition(), player->GetGUID()))
        TC_LOG_INFO("server.prey", "Prey hunt: Astalor speaks to {} (event {}, conversation {})", player->GetName(), uint32(event), conversationId);
}

void PreyHuntMgr::ShowDefeatedBanner(Player* player, time_t acceptTime) const
{
    uint32 const seconds = uint32(std::max<time_t>(GameTime::GetGameTime() - acceptTime, 0));
    SetElement(player, ELEMENT_TOTAL_SECONDS, seconds);
    player->m_Events.AddEventAtOffset([player, seconds]
    {
        ShowToast(player, UI_EVENT_TOAST_PREY_DEFEATED);
        TC_LOG_INFO("server.prey", "Prey hunt: {} sees the banner of its defeated prey, total time {} s", player->GetName(), seconds);
    }, DEFEATED_BANNER_DELAY);
}

void PreyHuntMgr::AddProgress(Player* player, Hunt& hunt, Activity activity)
{
    if (GetElement(player, ELEMENT_STAGE) != uint32(Stage::Hunting))
        return;

    if (uint32 amount = GetValues(*hunt.Target).Progress[size_t(activity)])
        SetProgress(player, hunt, GetElement(player, ELEMENT_PROGRESS) + amount, ActivityNames[size_t(activity)]);
}

void PreyHuntMgr::SetProgress(Player* player, Hunt& hunt, uint32 progress, std::string_view cause)
{
    uint32 const maxProgress = GetElement(player, ELEMENT_MAX_PROGRESS);
    progress = std::min(progress, maxProgress);
    SetElement(player, ELEMENT_PROGRESS, progress);
    TC_LOG_INFO("server.prey", "Prey hunt: {} progress {}/{} ({})", player->GetName(), progress, maxProgress, cause);

    if (progress >= maxProgress)
        Reveal(player, hunt);
}

void PreyHuntMgr::Reveal(Player* player, Hunt& hunt)
{
    SetElement(player, ELEMENT_STAGE, uint32(Stage::Revealed));
    RemoveObjects(player, hunt);
    hunt.AmbusherFlees = false;
    player->RemoveAurasDueToSpell(SPELL_ACTIVE_AMBUSH);
    player->CastSpell(player, SPELL_HUNT_YOUR_PREY_CREDIT, true);
    SayLine(player, *hunt.Target, LineEvent::Revealed);

    ShowToast(player, UI_EVENT_TOAST_REVEALED);

    TC_LOG_INFO("server.prey", "Prey hunt: {} revealed its target, crystal at {}", player->GetName(), hunt.Target->Crystal.ToString());
}

void PreyHuntMgr::Update(Player* player, Hunt& hunt)
{
    Optional<HuntStatus> const status = GetHuntStatus(player);
    if (!status)
        return;

    std::erase_if(hunt.Objects, [player](HuntObject const& object) { return IsPreyObjectDespawned(player, object); });

    UpdateTorments(player, *status);

    if (status->Stage == Stage::Slain)
        return;

    if (player->IsAlive())
    {
        for (uint32 spellId : { SPELL_ACTIVE_HUNT, SPELL_ON_THE_HUNT })
            if (!player->HasAura(spellId))
                player->CastSpell(player, spellId, true);

        if (status->Stage == Stage::Revealed)
        {
            // Final Strike brings phase 169 in before the personal phase, which alone would hide the unphased world
            if (!player->HasAura(SPELL_FINAL_STRIKE))
            {
                player->CastSpell(player, SPELL_FINAL_STRIKE, true);
                PhasingHandler::OnConditionChange(player);
            }
            if (!player->HasAura(SPELL_PERSONAL_PHASE))
                player->CastSpell(player, SPELL_PERSONAL_PHASE, true);
        }
    }

    if (status->Stage == Stage::Revealed)
        UpdateFinalFight(player, hunt);
    else
        UpdateHunting(player, hunt);
}

// On Hard and Nightmare the hunter carries the torments in the zone of the target until it is slain. Prey: Torments links
// the heartbeats of Pack Ambush, Exploding Corpse Snakes and Toxic Snare, whose scripts are the Curse of the Isle's too.
void PreyHuntMgr::UpdateTorments(Player* player, HuntStatus const& status) const
{
    if (status.Stage == Stage::Slain || status.Target->Difficulty == HuntDifficulty::Normal || !IsInHuntZone(player))
    {
        RemoveTorments(player);
        return;
    }

    if (!player->IsAlive())
        return;

    if (!player->HasAura(SPELL_TORMENTS))
        TC_LOG_INFO("server.prey", "Prey hunt: torments of {} start", player->GetName());
    for (uint32 spellId : { SPELL_TORMENTS, SPELL_TORMENT })
        if (!player->HasAura(spellId))
            player->CastSpell(player, spellId, true);

    // "stacks based on your Prey hunt progress": the client data limits it to ten stacks, one per tenth of the progress is an estimate
    uint8 const stacks = status.MaxProgress ? uint8(std::min<uint32>(TORMENT_MAX_STACKS * status.Progress / status.MaxProgress, TORMENT_MAX_STACKS)) : 0;
    Aura* torment = player->GetAura(SPELL_TORMENT_STACKS);
    if ((torment ? torment->GetStackAmount() : 0) == stacks)
        return;

    if (!stacks)
        player->RemoveAurasDueToSpell(SPELL_TORMENT_STACKS);
    else if (torment)
        torment->SetStackAmount(stacks);
    else
        player->CastSpell(player, SPELL_TORMENT_STACKS, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, stacks));
    TC_LOG_INFO("server.prey", "Prey hunt: Torment of {} at {} stacks", player->GetName(), stacks);
}

void PreyHuntMgr::RemoveTorments(Player* player) const
{
    if (player->HasAura(SPELL_TORMENTS))
        TC_LOG_INFO("server.prey", "Prey hunt: torments of {} end", player->GetName());
    for (uint32 spellId : { SPELL_TORMENTS, SPELL_TORMENT, SPELL_TORMENT_STACKS })
        player->RemoveAurasDueToSpell(spellId);
}

void PreyHuntMgr::UpdateHunting(Player* player, Hunt& hunt)
{
    // an ambush runs to its end even when the hunter leaves the zone or dies
    UpdateAmbush(player, hunt);

    if (HuntObject const* add = hunt.Find(ObjectType::CoalescedAnguish))
    {
        Creature const* creature = ObjectAccessor::GetCreature(*player, add->Guid);
        if (creature && !creature->IsAlive())
        {
            hunt.Forget(creature->GetGUID());
            AddProgress(player, hunt, Activity::CoalescingAnguish);
        }
    }

    // full progress above ends this part of the hunt
    if (!player->IsAlive() || !IsInHuntZone(player) || GetElement(player, ELEMENT_STAGE) != uint32(Stage::Hunting))
        return;

    std::vector<HuntObject> const objects = hunt.Objects;
    for (HuntObject const& object : objects)
    {
        if (object.Type == ObjectType::Trap && !player->IsMounted() && player->IsWithinDist3d(&object.Pos, TRAP_SPRING_DISTANCE))
            SpringTrap(player, hunt, object.Guid);
        else if (object.Type == ObjectType::AmbushTrail && player->IsWithinDist3d(&object.Pos, TRAIL_REACH_DISTANCE))
        {
            Despawn(player, object);
            hunt.Forget(object.Guid);
            if (Creature* prey = hunt.Summon(player, ObjectType::WoundedPrey, hunt.Target->AmbusherEntry, object.Pos, TEMPSUMMON_TIMED_DESPAWN, WOUNDED_DURATION))
            {
                prey->SetReactState(REACT_PASSIVE);
                prey->SetFaction(FACTION_FRIENDLY);
                prey->SetImmuneToAll(true);
                prey->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
                prey->CastSpell(prey, SPELL_RECOVERING_STRENGTH, true);
                TC_LOG_INFO("server.prey", "Prey hunt: {} found the wounded prey, open to a Riposte", player->GetName());
            }
        }
        else if ((object.Type == ObjectType::Trap || object.Type == ObjectType::CoalescingAnguish) && !player->IsWithinDist3d(&object.Pos, OBJECT_LOSE_DISTANCE))
        {
            Despawn(player, object);
            hunt.Forget(object.Guid);
        }
    }

    TimePoint const now = GameTime::Now();
    if (now >= hunt.NextAmbushRoll)
    {
        hunt.NextAmbushRoll = now + 1s;
        if (player->IsInCombat() && !player->HasAura(SPELL_AMBUSH_BLOCKER) && roll_chance(GetValues(*hunt.Target).AmbushChance))
            StartAmbush(player, hunt, "combat");
    }

    if (now >= hunt.NextObject)
        SpawnActivity(player, hunt);
}

void PreyHuntMgr::SpringTrap(Player* player, Hunt& hunt, ObjectGuid trapGuid)
{
    HuntObject const* found = hunt.Find(trapGuid);
    if (!found)
        return;

    HuntObject const trap = *found;
    Despawn(player, trap);
    hunt.Forget(trapGuid);

    // a trap never kills: the hazard's damage has no source
    HuntValues const& values = GetValues(*hunt.Target);
    uint64 const damage = std::min(player->CountPctFromMaxHealth(values.TrapDamage), player->GetHealth() - 1);
    TC_LOG_INFO("server.prey", "Prey hunt: {} walked into a trap, {} damage", player->GetName(), damage);
    if (damage)
        Unit::DealDamage(player, player, uint32(damage), nullptr, SELF_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, nullptr, false);

    SpawnRemnant(player, hunt, trap.Pos);
    if (roll_chance(values.TrapAmbushChance))
        StartAmbush(player, hunt, "trap");
}

void PreyHuntMgr::SpawnRemnant(Player* player, Hunt& hunt, Position const& pos) const
{
    if (GameObject* remnant = player->SummonGameObject(GO_REMNANT_OF_ANGUISH, pos, QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.0f, 0.0f),
        duration_cast<Seconds>(REMNANT_DURATION), GO_SUMMON_TIMED_DESPAWN, player->GetGUID()))
        hunt.Objects.push_back({ .Type = ObjectType::Remnant, .Guid = remnant->GetGUID(), .Pos = pos });
}

void PreyHuntMgr::StartAmbush(Player* player, Hunt& hunt, std::string_view cause)
{
    if (GetElement(player, ELEMENT_STAGE) != uint32(Stage::Hunting) || player->HasAura(SPELL_AMBUSH_BLOCKER) || hunt.Find(ObjectType::Ambusher))
        return;

    Position const pos = player->GetFirstCollisionPosition(12.0f, frand(0.0f, float(2 * M_PI)));
    Creature* ambusher = hunt.Summon(player, ObjectType::Ambusher, hunt.Target->AmbusherEntry, pos, TEMPSUMMON_TIMED_DESPAWN, AMBUSH_DURATION + 10s);
    if (!ambusher)
        return;

    // the blocker takes the active ambush off, so it goes first
    player->CastSpell(player, SPELL_AMBUSH_BLOCKER, true);
    player->CastSpell(player, SPELL_ACTIVE_AMBUSH, true);
    player->CastSpell(player, SPELL_AMBUSH_ALERT, true);

    hunt.AmbusherFlees = false;
    hunt.AmbushEnd = GameTime::Now() + AMBUSH_DURATION;
    if (hunt.Target->Difficulty != HuntDifficulty::Normal)
    {
        ambusher->CastSpell(ambusher, hunt.Target->Difficulty == HuntDifficulty::Hard ? SPELL_AMBUSH_HEALTH_HARD : SPELL_AMBUSH_HEALTH_NIGHTMARE, true);
        ambusher->SetFullHealth();
    }
    ambusher->SetFaction(FACTION_MONSTER);
    ambusher->SetFacingToObject(player);
    ambusher->CastSpell(ambusher, SPELL_AMBUSH, true);
    ambusher->TextEmote("Ambushed!", player, true);
    ambusher->AI()->Talk(TEXT_AMBUSH, player);
    ambusher->EngageWithTarget(player);

    TC_LOG_INFO("server.prey", "Prey hunt: {} is ambushed by {} ({}), level {}, health {}", player->GetName(), ambusher->GetEntry(), cause,
        ambusher->GetLevel(), ambusher->GetMaxHealth());
}

void PreyHuntMgr::UpdateAmbush(Player* player, Hunt& hunt)
{
    HuntObject const* found = hunt.Find(ObjectType::Ambusher);
    if (!found)
        return;

    HuntObject const object = *found;
    Creature* ambusher = ObjectAccessor::GetCreature(*player, object.Guid);
    if (!ambusher)
        return;

    auto endAmbush = [&](Milliseconds despawnDelay)
    {
        hunt.Forget(object.Guid);
        hunt.AmbusherFlees = false;
        ambusher->DespawnOrUnsummon(despawnDelay);
        player->RemoveAurasDueToSpell(SPELL_ACTIVE_AMBUSH);
    };

    TimePoint const now = GameTime::Now();
    if (hunt.AmbusherFlees)
    {
        if (!ambusher->IsImmuneToAll())
        {
            TC_LOG_INFO("server.prey", "Prey hunt: the ambusher of {} flees at {:.1f}% health", player->GetName(), ambusher->GetHealthPct());
            ambusher->InterruptNonMeleeSpells(false);
            ambusher->SetReactState(REACT_PASSIVE);
            ambusher->AttackStop();
            ambusher->SetImmuneToAll(true, false);
            ambusher->StopMoving();
            ambusher->RemoveAllAreaTriggers();
            ambusher->AI()->Talk(TEXT_AMBUSH_FLEE, player);
            ambusher->CastSpell(ambusher, SPELL_FALLBACK);
        }

        if (now < hunt.AmbushEnd)
            return;

        Position const pos = ambusher->GetPosition();
        endAmbush(0ms);
        SpawnRemnant(player, hunt, pos);
        Position const trail = player->GetFirstCollisionPosition(frand(15.0f, 25.0f), frand(0.0f, float(2 * M_PI)));
        if (Creature* cloud = hunt.Summon(player, ObjectType::AmbushTrail, NPC_AMBUSH_TRAIL, trail, TEMPSUMMON_TIMED_DESPAWN, TRAIL_DURATION))
            cloud->SetImmuneToAll(true);
        AddProgress(player, hunt, Activity::AmbushSurvived);
        return;
    }

    if (!player->IsAlive())
    {
        endAmbush(0ms);
        uint32 const progress = GetElement(player, ELEMENT_PROGRESS);
        SetProgress(player, hunt, progress - std::min(progress, GetValues(*hunt.Target).AmbushLost), "ambush lost");
        return;
    }

    if (now >= hunt.AmbushEnd)
    {
        TC_LOG_INFO("server.prey", "Prey hunt: the ambusher of {} gave up", player->GetName());
        endAmbush(0ms);
    }
}

PlaceRefusal PreyHuntMgr::TryPlace(WorldObject const* hunter, Position const& origin, HuntValues const& values, Position& place)
{
    Map* map = hunter->GetMap();
    float const angle = frand(0.0f, float(2 * M_PI));
    float const distance = frand(values.ObjectMinDistance, values.ObjectMaxDistance);
    float const x = origin.GetPositionX() + distance * std::cos(angle);
    float const y = origin.GetPositionY() + distance * std::sin(angle);
    float const z = map->GetHeight(hunter->GetPhaseShift(), x, y, origin.GetPositionZ() + 20.0f, true, 60.0f);
    if (z <= INVALID_HEIGHT)
        return PlaceRefusal::NoGround;
    if (map->IsInWater(hunter->GetPhaseShift(), x, y, z))
        return PlaceRefusal::Water;

    // level ground only: on a slope the hunter slides off before it can use the object
    for (int32 side = 0; side < 4; ++side)
    {
        float const sideX = x + LEVEL_GROUND_RADIUS * std::cos(side * float(M_PI_2));
        float const sideY = y + LEVEL_GROUND_RADIUS * std::sin(side * float(M_PI_2));
        if (std::fabs(map->GetHeight(hunter->GetPhaseShift(), sideX, sideY, z + 5.0f, true, 20.0f) - z) > LEVEL_GROUND_MAX_STEP)
            return PlaceRefusal::Slope;
    }

    PathGenerator path(hunter);
    if (!path.CalculatePath(origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ(), x, y, z) || path.GetPathType() != PATHFIND_NORMAL)
        return PlaceRefusal::NoPath;
    if (path.GetPathLength() > 2.0f * values.ObjectMaxDistance)
        return PlaceRefusal::LongPath;
    // the path is snapped to the walkable ground: a point on a rock or a roof over it is none the hunter reaches
    if (std::fabs(path.GetActualEndPosition().z - z) > LEVEL_GROUND_MAX_STEP + 1.0f)
        return PlaceRefusal::NoPath;

    place.Relocate(x, y, z, frand(0.0f, float(2 * M_PI)));
    return PlaceRefusal::None;
}

void PreyHuntMgr::SpawnActivity(Player* player, Hunt& hunt)
{
    HuntValues const& values = GetValues(*hunt.Target);
    TimePoint const now = GameTime::Now();

    uint32 const crystals = std::ranges::count(hunt.Objects, ObjectType::CoalescingAnguish, &HuntObject::Type);
    uint32 const traps = std::ranges::count(hunt.Objects, ObjectType::Trap, &HuntObject::Type);
    if (crystals + traps >= values.ObjectCount || player->IsFlying() || player->IsInFlight() || player->GetTransport())
    {
        hunt.NextObject = now + 2s;
        return;
    }

    // one try per update until a point the hunter can walk to comes up
    hunt.NextObject = now + 1s;
    Position place;
    if (TryPlace(player, player->GetPosition(), values, place) != PlaceRefusal::None)
        return;

    bool const isCrystal = roll_chance(COALESCING_ANGUISH_CHANCE);
    if (hunt.Summon(player, isCrystal ? ObjectType::CoalescingAnguish : ObjectType::Trap, isCrystal ? uint32(NPC_COALESCING_ANGUISH) : hunt.Target->TrapEntry,
        place, TEMPSUMMON_TIMED_DESPAWN, OBJECT_DURATION))
        hunt.NextObject = now + values.ObjectInterval;
}

void PreyHuntMgr::UpdateFinalFight(Player* player, Hunt& hunt)
{
    // the crystal and the target stand in the hunter's personal phase only
    auto summon = [&](ObjectType type, uint32 entry, Position const& pos, TempSummonType despawnType, Milliseconds duration)
    {
        Creature* creature = hunt.Summon(player, type, entry, pos, despawnType, duration);
        if (creature)
        {
            PhasingHandler::InitDbPhaseShift(creature->GetPhaseShift(), 0, PHASE_PREY_PERSONAL, 0);
            PhasingHandler::InitDbPersonalOwnership(creature->GetPhaseShift(), player->GetGUID());
            creature->UpdateObjectVisibility();
        }
        return creature;
    };

    HuntObject const* crystalObject = hunt.Find(ObjectType::Crystal);
    Creature* crystal = crystalObject ? ObjectAccessor::GetCreature(*player, crystalObject->Guid) : nullptr;

    auto endFight = [&](Creature* target)
    {
        hunt.TargetSpawn = TimePoint::max();
        if (target)
        {
            hunt.Forget(target->GetGUID());
            target->DespawnOrUnsummon();
        }
        if (crystal)
            crystal->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    };

    if (HuntObject const* targetObject = hunt.Find(ObjectType::Target))
    {
        Creature* target = ObjectAccessor::GetCreature(*player, targetObject->Guid);
        if (!target)
            return;

        if (!target->IsAlive())
        {
            hunt.Forget(target->GetGUID());
            hunt.TargetSpawn = TimePoint::max();
            if (crystal)
            {
                hunt.Forget(crystal->GetGUID());
                crystal->DespawnOrUnsummon(5s);
            }
            TC_LOG_INFO("server.prey", "Prey hunt: {} killed its target {}", player->GetName(), target->GetEntry());
            GiveSoulChest(player, *hunt.Target);
            player->KilledMonsterCredit(CREDIT_TARGET_SLAIN);
            player->CastSpell(player, SPELL_KILL_CLEANUP, true);
            if (sPreyRewardMgr->GetJourneyRank(player) >= SANCTUM_PORTAL_JOURNEY_RANK)
                SchedulePortal(player, player->GetMapId(), SANCTUM_PORTAL_DELAY);
            return;
        }

        if (!player->IsAlive() || target->IsInEvadeMode() || !player->IsWithinDist(target, TARGET_LEASH_DISTANCE))
        {
            TC_LOG_INFO("server.prey", "Prey hunt: {} lost the fight with its target, the crystal can be used again", player->GetName());
            endFight(target);
        }
        return;
    }

    if (hunt.TargetSpawn != TimePoint::max())
    {
        if (!crystal || !player->IsAlive())
        {
            endFight(nullptr);
            return;
        }

        if (GameTime::Now() < hunt.TargetSpawn)
            return;

        hunt.TargetSpawn = TimePoint::max();
        Position const pos = crystal->GetFirstCollisionPosition(6.0f, crystal->GetRelativeAngle(player) + float(M_PI));
        if (Creature* target = summon(ObjectType::Target, hunt.Target->TargetEntry, pos, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120s))
        {
            target->SetScalesWithItemLevel(true);
            target->SetFaction(FACTION_MONSTER);
            target->SetFacingToObject(player);
            target->EngageWithTarget(player);
            TC_LOG_INFO("server.prey", "Prey hunt: target {} of {} appears, level {}, health {}, x{:.3f} health and x{:.3f} damage at item level {:.1f}", target->GetEntry(), player->GetName(),
                target->GetLevel(), target->GetMaxHealth(), target->GetHealthMultiplierForTarget(player), target->GetDamageMultiplierForTarget(player), player->GetAverageItemLevel());
        }
        else
            endFight(nullptr);
        return;
    }

    WorldLocation const& point = hunt.Target->Crystal;
    if (!crystal)
    {
        if (player->GetMapId() != point.GetMapId() || !player->IsWithinDist2d(&point, CRYSTAL_SPAWN_DISTANCE))
            return;

        Position pos = point;
        float const ground = player->GetMap()->GetHeight(player->GetPhaseShift(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 5.0f, true, 30.0f);
        if (ground > INVALID_HEIGHT)
            pos.m_positionZ = ground;
        summon(ObjectType::Crystal, hunt.Target->CrystalEntry, pos, TEMPSUMMON_TIMED_DESPAWN, 30min);
    }
    else if (!crystal->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
        endFight(nullptr);      // the target despawned before it was killed
}

// The event is the hunter's and not the hunt's: a quest turned in at once ends the hunt, and the portal opens all the same.
void PreyHuntMgr::SchedulePortal(Player* player, uint32 mapId, Milliseconds delay) const
{
    player->m_Events.AddEventAtOffset([this, player, mapId]
    {
        if (player->IsInWorld() && player->GetMapId() != mapId)
            return;

        if (player->IsInWorld() && player->IsAlive() && !player->IsBeingTeleported())
            OpenPortal(player);
        else
            SchedulePortal(player, mapId, SANCTUM_PORTAL_RETRY);
    }, delay);
}

void PreyHuntMgr::OpenPortal(Player* player) const
{
    player->CastSpell(player, SPELL_OPEN_SANCTUM_PORTAL, true);
    GameObject* portal = GetPortal(player);
    if (!portal)
    {
        TC_LOG_ERROR("server.prey", "Prey hunt: no portal opened for {} at {}", player->GetName(), player->GetPosition().ToString());
        return;
    }

    // The spell makes it the hunter's own. It outlasts the personal phase of the fight, which ends with the turn-in.
    PhasingHandler::InitDbPhaseShift(portal->GetPhaseShift(), PHASE_USE_FLAGS_ALWAYS_VISIBLE, 0, 0);
    portal->UpdateObjectVisibility();
    TC_LOG_INFO("server.prey", "Prey hunt: a portal to the Sanctum opens for {} at {}, {:.1f} yd away", player->GetName(), portal->GetPosition().ToString(), player->GetExactDist(portal));
}

GameObject* PreyHuntMgr::GetPortal(Player const* player) const
{
    return player->FindNearestGameObjectWithOptions(SANCTUM_PORTAL_SEARCH_DISTANCE, { .GameObjectId = GO_SANCTUM_PORTAL, .IgnorePhases = true, .PrivateObjectOwnerGuid = player->GetGUID() });
}
