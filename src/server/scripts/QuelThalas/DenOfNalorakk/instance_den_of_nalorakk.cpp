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

#include "AreaTrigger.h"
#include "Conversation.h"
#include "ConversationDataStore.h"
#include "Creature.h"
#include "GameTime.h"
#include "CreatureTextMgr.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"
#include "den_of_nalorakk.h"
#include <cmath>
#include <map>
#include <set>

// The traversal (docs/reference/den-of-nalorakk.md): hub pyre -> the dream (six offerings, The Hoardmonger, Sentinel
// of Winter) -> the snow pyre back to the hub -> Cave Door -> Nalorakk's arena (Loa Speaker Nanea's trial, Nalorakk
// defeated at 1% health).

static constexpr ObjectData creatureData[] =
{
    { BOSS_THE_HOARDMONGER,    DATA_THE_HOARDMONGER    },
    { BOSS_SENTINEL_OF_WINTER, DATA_SENTINEL_OF_WINTER },
    { BOSS_NALORAKK,           DATA_NALORAKK           },
    { 0,                       0                       }
};

static constexpr ObjectData gameObjectData[] =
{
    { GO_CAVE_DOOR, DATA_CAVE_DOOR },
    { 0,            0              }
};

static constexpr DungeonEncounterData const encounters[] =
{
    { DATA_THE_HOARDMONGER,    {{ 3207 }} },
    { DATA_SENTINEL_OF_WINTER, {{ 3208 }} },
    { DATA_NALORAKK,           {{ 3209 }} }
};

// Vine Door (4954.7, -4853.3, -23.0) stands in the entrance of Nalorakk's arena, between the Grizzled
// Warbringers and Nalorakk, beside Zul'jarra.
// Water Door (4241.7, -5284.2, 109.6) stands behind The Hoardmonger's arena and closes the cave tunnel the party walks
// on to Sentinel of Winter (docs/reference/den-of-nalorakk.md, the dream stretch): it opens when The Hoardmonger is
// DONE, and the dream's only walkable way to Sentinel of Winter runs through it.
static constexpr DoorData doorData[] =
{
    { GO_VINE_DOOR,  DATA_NALORAKK,        EncounterDoorBehavior::OpenWhenNotInProgress },
    { GO_WATER_DOOR, DATA_THE_HOARDMONGER, EncounterDoorBehavior::OpenWhenDone }
};

namespace DenOfNalorakkTraversal
{
// Pyre spell visuals (client data; no sniff): Fade to Black 1239421 (screen effect 2308, among the Den's offering
// spells 1239xxx) and the sleeping "Zzz" 1236801 while the player sits asleep.
constexpr uint32 SPELL_FADE_TO_BLACK    = 1239421;
constexpr uint32 SPELL_SLEEP_ZZZ        = 1236801;
constexpr Milliseconds MeditateDuration = 3s;

// Zygor's teleport links (LibRover data_dungeons.lua): hub pyre -> /1 19.54,55.31 = (4349.8, -4951.1) in the dream;
// the snow pyre -> /0 50.84,34.71 = (4486.4, -4911.8) at the hub pyre. z: the ground there (.go xyz x y, 104.94) and
// the hub pyre's own z.
Position const DreamArrival = { 4349.8f, -4951.1f, 104.94f, 3.45f };
Position const HubArrival   = { 4486.4f, -4911.8f, 13.40f, 3.14f };

// Nanea answers each offering; which of her three lines plays at which count is not known: A's order (300984, 300982,
// 300983) is used and repeats.
constexpr std::array<uint32, 3> OfferingConversations =
{
    CONVERSATION_NANEA_OFFERING_1, CONVERSATION_NANEA_OFFERING_2, CONVERSATION_NANEA_OFFERING_3
};

// Checkpoints: the world_safe_locs a player who releases comes back at (Player::RepopAtGraveyard ->
// Player::GetDungeonEntrance -> Player::GetInstanceEntrance -> InstanceScript::GetEntranceLocation). Map 2825 has no
// graveyard and no areatrigger_teleport row, so without one a released player stays a ghost where it died.
// Rows in sql/updates/world/master (den_of_nalorakk_checkpoints).
constexpr uint32 SAFE_LOC_ENTRANCE            = 912190; // the Instance Portal, where the party arrives
constexpr uint32 SAFE_LOC_WING_WAYSTONE       = 912191; // Waystone 247012 beside the wing pyre (sniffed spawn)
constexpr uint32 SAFE_LOC_HOARDMONGER_WAYSTONE = 912192; // the Waystone past The Hoardmonger's arena (authored)
constexpr uint32 SAFE_LOC_HUB_WAYSTONE        = 912193; // the Waystone beside the hub pyre (authored)
constexpr uint32 SAFE_LOC_SNOW_PYRE           = 912194; // beside the snow Ethereal Pyre (spawn group 12190)

// Stage by stage (the doc's sections 1, 3 and 5): before the dream the entrance; in the dream the Waystone the party
// last passed ("New Respawn Point" at the wing arrival, video G 0:30; "Discovery: Waystone" past The Hoardmonger,
// video A 5:37); after the return from the dream the hub Waystone (video A 12:13), where the Cave Door is open.
// The dream is entered by a pyre, not on foot, so a player who dies there before The Hoardmonger is dead comes back at
// the wing Waystone once anyone has woken in the dream (instance data): from the entrance it could only walk back to
// the hub pyre and meditate again. Between the Sentinel of Winter's death and the first wake at the hub the Cave Door is
// still shut, so the hub would be a dead end: the checkpoint is beside the snow pyre, the way back.
uint32 CheckpointFor(bool hoardmongerDone, bool sentinelDone, bool dreamEntered, bool caveDoorOpen)
{
    if (caveDoorOpen)
        return SAFE_LOC_HUB_WAYSTONE;
    if (sentinelDone)
        return SAFE_LOC_SNOW_PYRE;
    if (hoardmongerDone)
        return SAFE_LOC_HOARDMONGER_WAYSTONE;
    if (dreamEntered)
        return SAFE_LOC_WING_WAYSTONE;
    return SAFE_LOC_ENTRANCE;
}
}

// The Harsh Winds cycle: the emote at the cycle start, the wind four seconds later for 11.2 seconds, a new cycle every
// fifty seconds. Players on the dirt patches the snow does not cover are Sheltered and the wind skips them.
constexpr uint32 WINDS_PERIOD_MS = 50000;
constexpr uint32 WINDS_BEGIN_MS  = 4000;
constexpr uint32 WINDS_END_MS    = 15200;
constexpr uint32 WINDS_TICK_MS   = 250;
// The wind reaches Enduring Winter past this line, which crosses the way from the dream's edge to the first shelters: it
// parts the members the wind strikes from those that stand a whole wind out in the open snow without a tick. The cycle starts
// as the first player crosses it.
constexpr BotShelterEdge WINDS_EDGE = { 0.45399f, 0.89101f, -2978.3f };
// Reported as Nalorakk's time to attackable while Nanea's intro runs: longer than any pre-pull countdown.
constexpr uint32 INTRO_WAIT_MS   = 60000;
// The length of the conversation after Nanea's defeat.
constexpr uint32 NANEA_DEFEATED_MS = 25000;
// The length of Nanea's intro lines, from a member's arrival to her first attack.
constexpr uint32 NANEA_INTRO_MS  = 10200;

// A shelter is the union of the ellipses of one order; each ellipse's area equals that of the part of the patch it
// covers. The patches are the bright brown leaf-and-dirt ground (texture 12zam_grass03, FileDataID 5888025) of the
// map-2825 ADTs, each with boulders or ice blocks on it or at its rim; the dark dirt strips along the middle of the
// route (12zam_dirt02, 5869897) are open ground and give no shelter.
struct ShelterPatch
{
    float x, y, rx, ry;
    uint32 order; // the patch's number in path order (docs/reference/den-of-nalorakk-harsh-winds.md)
};

constexpr ShelterPatch ShelterPatches[] =
{
    { 4423.1f, -5575.2f,  6.3f,  5.2f, 1 },
    { 4402.7f, -5531.5f,  4.1f,  4.4f, 2 },
    { 4423.1f, -5506.5f,  9.4f,  9.2f, 3 },
    { 4517.7f, -5538.7f, 11.7f,  9.0f, 4 },
    { 4499.0f, -5533.3f, 10.4f, 14.8f, 4 },
    { 4508.0f, -5540.0f,  9.0f,  7.5f, 4 },
    { 4523.4f, -5498.2f,  9.6f,  9.2f, 4 },
    { 4533.6f, -5515.9f,  7.1f, 12.1f, 4 },
    { 4456.5f, -5457.8f,  8.3f,  7.3f, 5 },
    { 4467.9f, -5394.1f,  5.3f,  4.9f, 6 },
    { 4488.1f, -5344.6f,  3.6f,  3.5f, 7 },
    { 4539.8f, -5375.1f, 16.9f,  6.5f, 8 }
};

// The Winter Squall's Harsh Winter ring (areatrigger 44242, created by SPELL_HARSH_WINTER) is a shelter while it fights.
constexpr float HARSH_WINTER_RADIUS = 10.0f;
constexpr uint32 HARSH_WINTER_ORDER = 9;              // after the last patch of the path

bool PastWindsEdge(Position const* pos)
{
    return WINDS_EDGE.PastYd(pos->GetPositionX(), pos->GetPositionY()) >= 0.0f;
}

bool IsOnShelter(Position const& pos)
{
    for (ShelterPatch const& patch : ShelterPatches)
    {
        float dx = (pos.GetPositionX() - patch.x) / patch.rx;
        float dy = (pos.GetPositionY() - patch.y) / patch.ry;
        if (dx * dx + dy * dy <= 1.0f)
            return true;
    }
    return false;
}

using namespace DenOfNalorakkTraversal;

Conversation* StartDenOfNalorakkConversation(uint32 conversationId, Unit* creator, Position const& pos, std::initializer_list<Unit*> actors)
{
    if (!creator)
        return nullptr;

    Conversation* conversation = Conversation::CreateConversation(conversationId, creator, pos, ObjectGuid::Empty, nullptr, false);
    if (!conversation)
    {
        TC_LOG_ERROR("scripts.nalorakk", "Den of Nalorakk: conversation {} has no template", conversationId);
        return nullptr;
    }

    uint32 index = 0;
    for (Unit* actor : actors)
    {
        if (actor)
            conversation->AddActor(int32(actor->GetEntry()), index, actor->GetGUID());
        else
            conversation->AddActor(int32(NPC_LOA_SPEAKER_NANEA), index, ConversationActorType::TalkingHead, NPC_LOA_SPEAKER_NANEA, DISPLAY_LOA_SPEAKER_NANEA);
        ++index;
    }

    if (!conversation->Start())
    {
        TC_LOG_ERROR("scripts.nalorakk", "Den of Nalorakk: conversation {} failed to start", conversationId);
        delete conversation;
        return nullptr;
    }

    TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: conversation {} started by {} ({} actors) at ({:.1f}, {:.1f}, {:.1f})",
        conversationId, creator->GetName(), index, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
    return conversation;
}

void DenOfNalorakkMeditate(Player* player, uint32 pyreEntry)
{
    bool toDream = pyreEntry == GO_HUB_PYRE;
    Position const& dest = toDream ? DreamArrival : HubArrival;

    TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} meditates at Ethereal Pyre {} ({:.1f}, {:.1f}, {:.1f}) -> {}",
        player->GetName(), pyreEntry, player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), toDream ? "the dream" : "the hub");

    if (toDream && player->GetMapId() == 2825)
        if (InstanceScript* pyreInstance = player->GetInstanceScript())
            pyreInstance->SetData(DATA_PYRE_CLICKED, 1);

    player->CastSpell(player, SPELL_SLEEP_ZZZ, true);
    player->CastSpell(player, SPELL_FADE_TO_BLACK, true);
    player->SetStandState(UNIT_STAND_STATE_SLEEP);

    player->m_Events.AddEventAtOffset([player, dest, toDream]()
    {
        player->RemoveAurasDueToSpell(SPELL_SLEEP_ZZZ);
        player->SetStandState(UNIT_STAND_STATE_STAND);
        if (player->GetMapId() != 2825)
            return;

        player->NearTeleportTo(dest);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} wakes in {} at ({:.1f}, {:.1f}, {:.1f}) map {}",
            player->GetName(), toDream ? "the dream" : "the hub", dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), player->GetMapId());

        if (InstanceScript* instance = player->GetInstanceScript())
            instance->SetData(toDream ? DATA_DREAM_ARRIVAL : DATA_HUB_RETURN, 1);
    }, MeditateDuration);
}

class instance_den_of_nalorakk : public InstanceMapScript
{
public:
    instance_den_of_nalorakk() : InstanceMapScript(DNScriptName, 2825) { }

    struct instance_den_of_nalorakk_InstanceMapScript : public InstanceScript, public InstanceBotInfo
    {
        instance_den_of_nalorakk_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _offeringsGathered(*this, "OfferingsGathered", 0),
            _caveDoorOpen(*this, "CaveDoorOpen", 0),
            _nalorakkTrial(*this, "NalorakkTrial", TRIAL_NOT_STARTED),
            _dreamEntered(*this, "DreamEntered", 0),
            _pyreClicked(*this, "PyreClicked", 0),
            _urnsDone(*this, "UrnsDone", 0)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
            instance->SetWorldStateValue(WORLD_STATE_OFFERINGS_ACQUIRED, 0, false);
            instance->SetWorldStateValue(WORLD_STATE_HOARDMONGER_ENGAGED, 0, false);
            instance->SetWorldStateValue(WORLD_STATE_OFFERINGS_SHOWN, 0, false);
            instance->SetWorldStateValue(WORLD_STATE_HOARDMONGER_AWAKE, 0, false);
        }

        void SetWidgetState(uint32 id, int32 value, char const* reason)
        {
            if (instance->GetWorldStateValue(id) == value)
                return;
            DoUpdateWorldState(id, value);
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: world state {} = {} ({})", id, value, reason);
        }

        void Create() override
        {
            InstanceScript::Create();
            UpdateCheckpoint();
            LogTraversalState("created");
        }

        void AfterDataLoad() override
        {
            instance->SetWorldStateValue(WORLD_STATE_OFFERINGS_ACQUIRED, int32(std::min<uint32>(_offeringsGathered, OFFERINGS_REQUIRED)), false);
            bool shown = _pyreClicked || _dreamEntered || _offeringsGathered > 0;
            instance->SetWorldStateValue(WORLD_STATE_OFFERINGS_SHOWN, shown ? 1 : 0, false);
            instance->SetWorldStateValue(WORLD_STATE_HOARDMONGER_ENGAGED, GetBossState(DATA_THE_HOARDMONGER) == NOT_STARTED ? 0 : 1, false);
            instance->SetWorldStateValue(WORLD_STATE_HOARDMONGER_AWAKE, _urnsDone ? 1 : 0, false);
            UpdateCheckpoint();
            LogTraversalState("loaded");
        }

        void LogTraversalState(char const* how) const
        {
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: instance {} {} - Offerings Acquired {}/{}, bosses {}/{}/{}, Cave Door open {}, Nalorakk's trial {}, dream entered {}, checkpoint world_safe_locs {}",
                instance->GetInstanceId(), how, uint32(_offeringsGathered), uint32(OFFERINGS_REQUIRED), uint32(GetBossState(DATA_THE_HOARDMONGER)),
                uint32(GetBossState(DATA_SENTINEL_OF_WINTER)), uint32(GetBossState(DATA_NALORAKK)), uint32(_caveDoorOpen), uint32(_nalorakkTrial),
                uint32(_dreamEntered), GetEntranceLocation());
        }

        Optional<uint32> ComputeEntranceLocationForCompletedEncounters(uint32 completedEncountersMask) const override
        {
            return CheckpointFor(IsEncounterCompletedInMaskByBossId(completedEncountersMask, DATA_THE_HOARDMONGER),
                IsEncounterCompletedInMaskByBossId(completedEncountersMask, DATA_SENTINEL_OF_WINTER), _dreamEntered != 0, _caveDoorOpen != 0);
        }

        void UpdateCheckpoint()
        {
            uint32 checkpoint = CheckpointFor(GetBossState(DATA_THE_HOARDMONGER) == DONE, GetBossState(DATA_SENTINEL_OF_WINTER) == DONE,
                _dreamEntered != 0, _caveDoorOpen != 0);
            if (checkpoint == GetEntranceLocation())
                return;

            SetEntranceLocation(checkpoint);
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: checkpoint is now world_safe_locs {} (The Hoardmonger {}, Sentinel of Winter {}, dream entered {}, Cave Door open {})",
                checkpoint, uint32(GetBossState(DATA_THE_HOARDMONGER)), uint32(GetBossState(DATA_SENTINEL_OF_WINTER)), uint32(_dreamEntered), uint32(_caveDoorOpen));
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_LOA_SPEAKER_NANEA:
                    // The wing spawn (4316.6, -4958.4) greets the party in the dream; the arena one is the trial.
                    if (creature->GetPositionZ() < 0.0f)
                        _naneaArena = creature->GetGUID();
                    else if (creature->GetPositionY() > -5000.0f)
                        _naneaWing = creature->GetGUID();
                    break;
                case NPC_AVATAR_OF_STARVATION:
                    // The six Avatars before The Hoardmonger: each walks to an urn and eats. With the urns done they are gone.
                    _avatars[creature->GetSpawnId()] = creature->GetGUID();
                    if (_urnsDone)
                        creature->m_Events.AddEventAtOffset([creature]() { creature->DespawnOrUnsummon(0ms, Seconds(7 * DAY)); }, 100ms);
                    break;
                case NPC_THE_WINTER_SQUALL:
                    _squall = creature->GetGUID();
                    break;
                case NPC_ZULJARRA_DN:
                    if (creature->GetPositionZ() < 0.0f)
                        _zuljarraArena = creature->GetGUID();
                    else
                        _zuljarraHub = creature->GetGUID();
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            if (go->GetEntry() == GO_CAVE_DOOR)
            {
                go->SetGoState(_caveDoorOpen ? GO_STATE_ACTIVE : GO_STATE_READY);
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Cave Door {} spawned in instance {} (go state {})", go->GetSpawnId(),
                    instance->GetInstanceId(), uint32(go->GetGoState()));
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_OFFERINGS_COUNT:
                    return _offeringsGathered;
                case DATA_CAVE_DOOR_OPEN:
                    return _caveDoorOpen;
                case DATA_ZULJARRA_HUB_INTRO:
                    return _zuljarraHubIntro ? 1 : 0;
                case DATA_NALORAKK_TRIAL:
                    return _nalorakkTrial;
                case DATA_URNS_DONE:
                    return _urnsDone;
                case DATA_OFFERINGS_HELD:
                    return _offeringsGathered > _urnsPlaced.size() ? _offeringsGathered - uint32(_urnsPlaced.size()) : 0;
                default:
                    return 0;
            }
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case DATA_OFFERING:
                    GatherOffering(data);
                    break;
                case DATA_PYRE_CLICKED:
                    _pyreClicked = 1;
                    SetWidgetState(WORLD_STATE_OFFERINGS_SHOWN, 1, "hub Ethereal Pyre clicked");
                    break;
                case DATA_DREAM_ARRIVAL:
                    if (!_dreamEntered)
                    {
                        _dreamEntered = 1;
                        UpdateCheckpoint();
                    }
                    if (!_dreamGreeted)
                    {
                        _dreamGreeted = true;
                        if (Creature* nanea = instance->GetCreature(_naneaWing))
                            StartDenOfNalorakkConversation(CONVERSATION_NANEA_DREAM, nanea, nanea->GetPosition(), { nanea });
                    }
                    break;
                case DATA_HUB_RETURN:
                    OpenCaveDoor();
                    break;
                case DATA_ZULJARRA_HUB_INTRO:
                    _zuljarraHubIntro = data != 0;
                    break;
                case DATA_NALORAKK_TRIAL:
                    SetNalorakkTrial(NalorakkTrialState(data));
                    break;
                case DATA_URNS_ARM:
                    ArmUrns("boss reset");
                    break;
                case DATA_URNS_DONE:
                    if (data && !_urnsDone)
                    {
                        _urnsDone = 1;
                        SetWidgetState(WORLD_STATE_HOARDMONGER_AWAKE, 1, "the urns are eaten, The Hoardmonger is attackable");
                    }
                    break;
                default:
                    break;
            }
        }

        // The first offering: the six Food Offering urns appear (a manual spawn group). Each takes one gathered offering, so
        // they are filled while the last offerings are still gathered. Done again for an instance loaded with offerings and
        // the urns not done, which gets a fresh set (urn progress is not persisted).
        void ArmUrns(char const* why)
        {
            if (_urnsDone || !_offeringsGathered || _urnsArmed)
                return;

            _urnsArmed = true;
            _urnsPlaced.clear();
            _urnsEaten = 0;
            _avatarsSent.clear();
            _urnAvatars.clear();
            _urnMealEndsAt.clear();
            instance->SpawnGroupSpawn(SPAWNGROUP_URNS, true);
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: instance {} urns armed ({}): spawn group {} spawned, active {}", instance->GetInstanceId(), why,
                uint32(SPAWNGROUP_URNS), instance->IsSpawnGroupActive(SPAWNGROUP_URNS) ? 1 : 0);
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            switch (type)
            {
                case DATA_URN_PLACED:
                    UrnPlaced(guid);
                    break;
                case DATA_URN_MEAL:
                    _urnMealEndsAt[guid] = GameTime::GetGameTimeMS() + uint32(UrnMealTime.count());
                    break;
                case DATA_URN_EATEN:
                    UrnEaten(guid);
                    break;
                default:
                    break;
            }
        }

        // A player filled an urn: the nearest Avatar of Starvation not yet sent walks to it (the urn is Despawned when it ate).
        void UrnPlaced(ObjectGuid urnGuid)
        {
            Creature* urn = instance->GetCreature(urnGuid);
            if (!urn || !_urnsPlaced.insert(urnGuid).second)
                return;

            Creature* best = nullptr;
            for (auto const& [spawnId, guid] : _avatars)
            {
                Creature* avatar = instance->GetCreature(guid);
                if (!avatar || !avatar->IsAlive() || _avatarsSent.contains(guid))
                    continue;
                if (!best || avatar->GetExactDist2d(urn) < best->GetExactDist2d(urn))
                    best = avatar;
            }

            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: instance {} urn {} (spawn {}) placed ({}/{} placed), avatar {}", instance->GetInstanceId(),
                urnGuid.ToString(), urn->GetSpawnId(), uint32(_urnsPlaced.size()), uint32(OFFERINGS_REQUIRED),
                best ? Trinity::StringFormat("sent (spawn {})", best->GetSpawnId()) : std::string("none left: the urn is eaten at once"));
            if (best && best->IsAIEnabled())
            {
                _avatarsSent.insert(best->GetGUID());
                _urnAvatars[urnGuid] = best->GetGUID();
                best->AI()->SetGUID(urnGuid, 0);
            }
            else
            {
                SetGuidData(DATA_URN_MEAL, urnGuid);
                urn->m_Events.AddEventAtOffset([this, urnGuid]() { UrnEaten(urnGuid); }, UrnMealTime);
            }
        }

        void UrnEaten(ObjectGuid urnGuid)
        {
            if (!_urnsEaten_set.insert(urnGuid).second)
                return;

            ++_urnsEaten;
            if (Creature* urn = instance->GetCreature(urnGuid))
                urn->DespawnOrUnsummon(0ms, Seconds(7 * DAY));
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: instance {} urn {} eaten ({}/{})", instance->GetInstanceId(), urnGuid.ToString(),
                _urnsEaten, uint32(OFFERINGS_REQUIRED));
            if (_urnsEaten < OFFERINGS_REQUIRED)
                return;

            // About 12 s from the last meal to the fight in the video (the wake-up is boss_the_hoardmonger.cpp).
            Creature* hoardmonger = GetCreature(DATA_THE_HOARDMONGER);
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: instance {} all {} urns eaten - The Hoardmonger {} wakes in {} ms", instance->GetInstanceId(),
                uint32(OFFERINGS_REQUIRED), hoardmonger ? hoardmonger->GetGUID().ToString() : std::string("(absent)"), HoardmongerWakeTime.count());
            _hoardmongerAttackableAt = GameTime::GetGameTimeMS() + uint32(HoardmongerAttackableAfterMeals.count());
            if (hoardmonger)
                hoardmonger->m_Events.AddEventAtOffset([hoardmonger]()
                {
                    if (hoardmonger->IsAIEnabled())
                        hoardmonger->AI()->DoAction(ACTION_HOARDMONGER_WAKE);
                }, HoardmongerWakeTime);
            else
                SetData(DATA_URNS_DONE, 1);
        }

        void GatherOffering(uint32 spawnId)
        {
            if (!_gatheredSpawns.insert(spawnId).second || _offeringsGathered >= OFFERINGS_REQUIRED)
                return;

            _offeringsGathered = _offeringsGathered + 1;
            uint32 count = _offeringsGathered;
            // World state 28803 is a map world state (world_state MapIDs 2825): the value is this instance's.
            DoUpdateWorldState(WORLD_STATE_OFFERINGS_ACQUIRED, int32(count));
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: offering from spawn {} gathered, Offerings Acquired: {}/{} (world state {})",
                spawnId, count, uint32(OFFERINGS_REQUIRED), uint32(WORLD_STATE_OFFERINGS_ACQUIRED));

            ArmUrns("offering gathered");

            Creature* hoardmonger = GetCreature(DATA_THE_HOARDMONGER);
            Creature* nanea = instance->GetCreature(_naneaWing);
            Unit* creator = nanea ? static_cast<Unit*>(nanea) : static_cast<Unit*>(hoardmonger);
            if (count < OFFERINGS_REQUIRED)
            {
                if (creator)
                    StartDenOfNalorakkConversation(OfferingConversations[(count - 1) % OfferingConversations.size()], creator, creator->GetPosition(), { nullptr });
                return;
            }

            // 6/6: the Avatars of Starvation stir (the emote is not in broadcast_text: the text from the video), Nanea
            // tells of the Hoardmonger and the boss can be engaged.
            if (hoardmonger)
            {
                hoardmonger->TextEmote("Avatars of Starvation sense a surplus of supplies and twitch in anticipation of a feast!", nullptr, true);
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Offerings Acquired 6/6 - The Hoardmonger {} stays asleep and immune until the urns are eaten (immune to players {})",
                    hoardmonger->GetGUID().ToString(), hoardmonger->IsImmuneToPC() ? 1 : 0);
            }
            if (creator)
                StartDenOfNalorakkConversation(CONVERSATION_NANEA_HOARDMONGER, creator, creator->GetPosition(), { nullptr });
        }

        void OpenCaveDoor()
        {
            // Inferred (the doc's section 4): the door opens when the party wakes back at the hub after the Sentinel of
            // Winter; a return before that leaves it shut.
            if (_caveDoorOpen || GetBossState(DATA_SENTINEL_OF_WINTER) != DONE)
            {
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: hub return - Cave Door stays {} (Sentinel of Winter state {})",
                    _caveDoorOpen ? "open" : "closed", uint32(GetBossState(DATA_SENTINEL_OF_WINTER)));
                return;
            }

            _caveDoorOpen = 1;
            UpdateCheckpoint();
            if (GameObject* door = GetGameObject(DATA_CAVE_DOOR))
            {
                door->SetGoState(GO_STATE_ACTIVE);
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Cave Door {} opens (go state {})", door->GetSpawnId(), uint32(door->GetGoState()));
            }
        }

        void SetNalorakkTrial(NalorakkTrialState state)
        {
            if (uint32(state) <= _nalorakkTrial || GetBossState(DATA_NALORAKK) == DONE)
                return;

            _nalorakkTrial = state;
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Nalorakk's trial state {}", uint32(state));

            Creature* zuljarra = instance->GetCreature(_zuljarraArena);
            Creature* nanea = instance->GetCreature(_naneaArena);
            Creature* nalorakk = GetCreature(DATA_NALORAKK);

            switch (state)
            {
                case TRIAL_INTRO:
                {
                    Milliseconds hostileAfter = 8s;
                    if (zuljarra && nanea && nalorakk)
                        if (Conversation* conversation = StartDenOfNalorakkConversation(CONVERSATION_NALORAKK_ARENA, zuljarra, zuljarra->GetPosition(), { zuljarra, nanea, nalorakk }))
                            if (Milliseconds const* start = conversation->GetLineStartTime(LOCALE_enUS, 85317))
                                hostileAfter = *start;
                    _naneaHostileAt = GameTime::GetGameTimeMS() + uint32(hostileAfter.count());
                    // She turns on the party once her line (85316) is said.
                    if (nanea)
                        nanea->m_Events.AddEventAtOffset([this]() { SetNalorakkTrial(TRIAL_NANEA_FIGHT); }, hostileAfter);
                    break;
                }
                case TRIAL_NANEA_FIGHT:
                    if (nanea && nanea->IsAIEnabled())
                        nanea->AI()->DoAction(ACTION_NANEA_START_TRIAL);
                    break;
                case TRIAL_PASSED:
                {
                    Milliseconds attackableAfter = 10s;
                    if (nanea && nalorakk)
                        if (Conversation* conversation = StartDenOfNalorakkConversation(CONVERSATION_NANEA_DEFEATED, nalorakk, nanea->GetPosition(), { nanea, nalorakk }))
                            attackableAfter = conversation->GetLastLineEndTime(LOCALE_enUS);
                    _nalorakkAttackableAt = GameTime::GetGameTimeMS() + uint32(attackableAfter.count());
                    if (nalorakk)
                        nalorakk->m_Events.AddEventAtOffset([nalorakk]()
                        {
                            if (nalorakk->IsAIEnabled())
                                nalorakk->AI()->DoAction(ACTION_NALORAKK_TRIAL_PASSED);
                        }, attackableAfter);
                    break;
                }
                default:
                    break;
            }
        }

        void Update(uint32 diff) override
        {
            InstanceScript::Update(diff);
            if (_windsEnded)
                return;

            _windsTick += diff;
            if (_windsTick < WINDS_TICK_MS)
                return;
            uint32 elapsed = _windsTick;
            _windsTick = 0;
            UpdateHarshWinds(elapsed);
        }

        // One tick of the cycle: starts it when a player stands past the winds' edge, says the emote, and gives or takes
        // Harsh Winds and Sheltered by each player's position.
        void UpdateHarshWinds(uint32 elapsed)
        {
            Player* entered = nullptr;
            bool anyInArea = false;
            for (MapReference const& ref : instance->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!player || !player->IsInWorld() || player->GetAreaId() != AREA_ENDURING_WINTER)
                    continue;
                anyInArea = true;
                if (PastWindsEdge(player))
                {
                    entered = player;
                    break;
                }
            }

            if (!_windsRunning)
            {
                if (!entered)
                    return;
                Creature* start = GetSquall(true);
                if (!start || !start->IsAlive())
                {
                    TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds not started: The Winter Squall is dead or missing", GameTime::GetGameTimeMS());
                    EndHarshWinds();
                    return;
                }
                _windsRunning = true;
                _windsClock = 0;
                ++_windsCycle;
                _windsEmoted = false;
                TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds cycle start (a player crossed the winds' edge, instance {}, cycle {})",
                    GameTime::GetGameTimeMS(), instance->GetInstanceId(), _windsCycle);
                // Nanea warns of the winds as the first player crosses their edge.
                if (!_windsWarned)
                {
                    _windsWarned = true;
                    Creature* nanea = instance->GetCreature(_naneaWing);
                    StartDenOfNalorakkConversation(CONVERSATION_NANEA_WINDS, nanea ? static_cast<Unit*>(nanea) : entered, entered->GetPosition(), { nullptr });
                }
            }
            else
            {
                if (!anyInArea)
                {
                    _windsRunning = false;
                    TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds cycle stop (no player in Enduring Winter)", GameTime::GetGameTimeMS());
                }
                else
                {
                    _windsClock += elapsed;
                    if (_windsClock >= WINDS_PERIOD_MS)
                    {
                        _windsClock -= WINDS_PERIOD_MS;
                        _windsEmoted = false;
                        ++_windsCycle;
                    }
                }
            }

            if (_windsRunning && !_windsEmoted)
            {
                _windsEmoted = true;
                Creature* squall = GetSquall(true);
                if (!squall || !squall->IsAlive())
                {
                    TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds emote: The Winter Squall is dead or missing", GameTime::GetGameTimeMS());
                    EndHarshWinds();
                    return;
                }
                if (squall)
                    sCreatureTextMgr->SendChat(squall, SAY_HARSH_WINDS_FORM, nullptr, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_MAP);
                TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds emote (Squall {})", GameTime::GetGameTimeMS(), squall ? "said it" : "not available");
            }

            bool windBlowing = _windsRunning && _windsClock >= WINDS_BEGIN_MS && _windsClock < WINDS_END_MS;
            if (windBlowing != _windBlowing)
            {
                _windBlowing = windBlowing;
                if (windBlowing)
                {
                    _windEligibleMs.clear();
                    _windExposedMs.clear();
                    _windRingLogged.clear();
                    TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds begin (instance {}, cycle {})", GameTime::GetGameTimeMS(),
                        instance->GetInstanceId(), _windsCycle);
                    _windVisuals.clear();
                }
                else
                {
                    LogWindEnd();
                    EndWindVisuals(false);
                }
            }

            Creature* squall = windBlowing ? GetSquall(false) : nullptr;
            for (MapReference const& ref : instance->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!player || !player->IsInWorld())
                    continue;

                bool inArea = player->GetAreaId() == AREA_ENDURING_WINTER;
                bool sheltered = inArea && IsOnShelter(*player);
                // Inside The Winter Squall's Harsh Winter ring its aura stands in for the wind.
                bool inRing = inArea && player->HasAura(SPELL_HARSH_WINTER_DAMAGE);
                bool windReaches = windBlowing && inArea && PastWindsEdge(player) && !sheltered && !inRing && player->IsAlive();
                if (windBlowing && inRing && _windRingLogged.insert(player->GetGUID()).second)
                    TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] {} stands in the Harsh Winter ring: no Harsh Winds 1252825 (instance {}, cycle {})",
                        GameTime::GetGameTimeMS(), player->GetName(), instance->GetInstanceId(), _windsCycle);

                SetPlayerAura(player, SPELL_SHELTERED, sheltered, nullptr);
                SetPlayerAura(player, SPELL_HARSH_WINDS, windReaches, squall);
                UpdateWindVisual(player, inArea);

                // The wind's account: the time each alive player in the area stood in it, and how much of it the wind
                // reached the player.
                if (windBlowing && inArea && player->IsAlive())
                {
                    _windEligibleMs[player->GetName()] += elapsed;
                    if (windReaches)
                        _windExposedMs[player->GetName()] += elapsed;
                }
            }
        }

        // The Hoardmonger's rest of sleep, known once the last urn is filled: the longest walk and meal left of the Avatars of
        // Starvation, then his waking. At least 1 until he is attackable.
        uint32 HoardmongerAttackableInMs() const
        {
            if (_urnsDone || _urnsPlaced.size() < OFFERINGS_REQUIRED)
                return 0;
            uint32 const now = GameTime::GetGameTimeMS();
            if (_hoardmongerAttackableAt)
                return uint32(std::max<int32>(int32(_hoardmongerAttackableAt - now), 1));

            uint32 mealsMs = 0;
            for (ObjectGuid const& urnGuid : _urnsPlaced)
            {
                if (_urnsEaten_set.contains(urnGuid))
                    continue;
                uint32 leftMs = uint32(UrnMealTime.count());
                if (auto const meal = _urnMealEndsAt.find(urnGuid); meal != _urnMealEndsAt.end())
                    leftMs = uint32(std::max<int32>(int32(meal->second - now), 0));
                else if (auto const sent = _urnAvatars.find(urnGuid); sent != _urnAvatars.end())
                {
                    Creature const* avatar = instance->GetCreature(sent->second);
                    Creature const* urn = instance->GetCreature(urnGuid);
                    if (avatar && urn)
                        leftMs += uint32(1000.0f * avatar->GetExactDist2d(urn) / std::max(1.0f, avatar->GetSpeed(MOVE_RUN)));
                }
                mealsMs = std::max(mealsMs, leftMs);
            }
            return mealsMs + uint32(HoardmongerAttackableAfterMeals.count());
        }

        InstanceBotInfo const* GetBotInfo() const override { return this; }

        Optional<uint32> GetUseLeftMs(Creature const* spawn) const override
        {
            if ((spawn->GetEntry() != NPC_SALMON_POOL_A && spawn->GetEntry() != NPC_SALMON_POOL_B) || !spawn->IsAIEnabled())
                return {};
            return spawn->AI()->GetData(DATA_FISH_BITES_IN);
        }

        uint32 GetBossAttackableInMs(Creature const* boss) const override
        {
            if (boss->GetEntry() == BOSS_THE_HOARDMONGER)
                return HoardmongerAttackableInMs();
            // Nanea turns on the party at the end of her intro, which a member's arrival starts.
            if (boss->GetGUID() == _naneaArena)
            {
                if (_nalorakkTrial == TRIAL_NOT_STARTED)
                    return NANEA_INTRO_MS;
                int32 const start = _nalorakkTrial == TRIAL_INTRO ? int32(_naneaHostileAt - GameTime::GetGameTimeMS()) : 0;
                return start > 0 ? uint32(start) : 0;
            }
            if (boss->GetEntry() != BOSS_NALORAKK)
                return 0;
            // Nanea's intro: she fights first.
            if (_nalorakkTrial == TRIAL_INTRO)
                return INTRO_WAIT_MS;
            // Nanea is nearly beaten: the conversation after her defeat follows.
            if (_nalorakkTrial == TRIAL_NANEA_FIGHT)
            {
                Creature* const nanea = instance->GetCreature(_naneaArena);
                uint32 const beatenInMs = nanea && nanea->IsAIEnabled() ? nanea->AI()->GetData(DATA_NANEA_BEATEN_IN_MS) : 0;
                return beatenInMs ? beatenInMs + NANEA_DEFEATED_MS : 0;
            }
            if (!_nalorakkAttackableAt)
                return 0;
            int32 const left = int32(_nalorakkAttackableAt - GameTime::GetGameTimeMS());
            return left > 0 ? uint32(left) : 0;
        }

        int32 GetNextSummonInMs(Creature const* creature) const override
        {
            if (creature->GetGUID() != _naneaArena || !creature->IsAIEnabled())
                return -1;
            uint32 const ms = creature->AI()->GetData(DATA_NANEA_TOTEMS_IN_MS);
            return ms ? int32(ms) : -1;
        }

        bool GetComingBurners(Creature const* creature, BotComingBurners& out) const override
        {
            int32 const ms = GetNextSummonInMs(creature);
            uint32 const beatenInMs = ms >= 0 ? creature->AI()->GetData(DATA_NANEA_BEATEN_IN_MS) : 0;
            if (ms < 0 || (beatenInMs && beatenInMs < uint32(ms)))
                return false;
            out = { NPC_VOLATILE_TOTEM, VOLATILE_TOTEMS_PER_CAST, SPELL_VOLATILE_FLAMES_PERIODIC, uint32(ms) };
            return true;
        }

        // The cycle's clock and the shelter patches, read by the bot framework: the same constants and patches the
        // cycle itself applies Harsh Winds and Sheltered by.
        bool GetShelterState(BotShelterState& out) const override
        {
            if (_windsEnded)
                return false;

            out.running = _windsRunning;
            out.areaId = AREA_ENDURING_WINTER;
            out.edge = WINDS_EDGE;
            out.windMs = WINDS_END_MS - WINDS_BEGIN_MS;
            out.periodMs = WINDS_PERIOD_MS;
            out.cycle = _windsCycle;
            if (_windsClock < WINDS_BEGIN_MS)
            {
                out.phase = BotShelterState::Phase::Warning;
                out.msUntilWind = WINDS_BEGIN_MS - _windsClock;
                out.msUntilCalm = WINDS_END_MS - _windsClock;
            }
            else if (_windsClock < WINDS_END_MS)
            {
                out.phase = BotShelterState::Phase::Wind;
                out.msUntilWind = 0;
                out.msUntilCalm = WINDS_END_MS - _windsClock;
            }
            else
            {
                out.phase = BotShelterState::Phase::Calm;
                out.msUntilWind = WINDS_PERIOD_MS - _windsClock + WINDS_BEGIN_MS;
                out.msUntilCalm = WINDS_PERIOD_MS - _windsClock + WINDS_END_MS;
            }

            out.shelters.clear();
            for (ShelterPatch const& patch : ShelterPatches)
            {
                BotShelterEllipse& ellipse = out.shelters.emplace_back();
                ellipse.X = patch.x;
                ellipse.Y = patch.y;
                ellipse.RadiusX = patch.rx;
                ellipse.RadiusY = patch.ry;
                ellipse.Order = patch.order;
            }
            // The Winter Squall puts its ring up as its fight begins, and its death ends the winds.
            if (Creature const* squall = instance->GetCreature(_squall))
                if (squall->IsAlive())
                {
                    out.ender = squall->GetGUID();
                    AreaTrigger const* ring = squall->IsInCombat() ? squall->GetAreaTrigger(SPELL_HARSH_WINTER) : nullptr;
                    BotShelterEllipse& ellipse = out.shelters.emplace_back();
                    ellipse.X = squall->GetPositionX();
                    ellipse.Y = squall->GetPositionY();
                    ellipse.RadiusX = HARSH_WINTER_RADIUS;
                    ellipse.RadiusY = HARSH_WINTER_RADIUS;
                    ellipse.Order = HARSH_WINTER_ORDER;
                    if (ring)
                        ellipse.Effect = ring->GetGUID();
                    else
                        ellipse.Opener = squall->GetGUID();
                }
            return true;
        }

        // The wind's streaks and sound: Wind Visual 1233875's SpellVisual 161413 plays its kit (the 10xp_wind_10 model
        // and SoundKit 319129) from AreaTriggerStart to AreaTriggerEnd, so it shows through an areatrigger that names
        // the spell as its SpellForVisuals. Every player in Enduring Winter gets one for the rest of the wind, sheltered
        // or not: attached to the player so it moves with them, and seen and heard by that player alone, so a party
        // standing together hears one wind each rather than one per member.
        void UpdateWindVisual(Player* player, bool inArea)
        {
            if (!_windBlowing)
                return;

            auto itr = _windVisuals.find(player->GetGUID());
            if (itr != _windVisuals.end())
            {
                if (itr->second.AreaTriggerGuid.IsEmpty() || player->GetExactDist2d(itr->second.LastLogged) < 5.0f)
                    return;
                itr->second.LastLogged = player->GetPosition();
                AreaTrigger const* at = ObjectAccessor::GetAreaTrigger(*player, itr->second.AreaTriggerGuid);
                if (at)
                    TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] {} wind visual areatrigger moves with them (at {:.1f}, {:.1f}; player at {:.1f}, {:.1f})",
                        GameTime::GetGameTimeMS(), player->GetName(), at->GetPositionX(), at->GetPositionY(), player->GetPositionX(), player->GetPositionY());
                else
                    TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] {} wind visual areatrigger is gone before the wind ends (player at {:.1f}, {:.1f})",
                        GameTime::GetGameTimeMS(), player->GetName(), player->GetPositionX(), player->GetPositionY());
                return;
            }

            if (!inArea)
                return;
            int32 remaining = int32(WINDS_END_MS) - int32(_windsClock);
            if (remaining <= 0)
                return;
            AreaTriggerCreateOptions options;
            options.AttachToTarget = true;
            options.VisibleOnlyToTarget = true;
            AreaTrigger* at = AreaTrigger::CreateAreaTrigger({ AREATRIGGER_WIND_VISUAL, true }, player->GetPosition(), remaining, player, player,
                { 0, 0 }, nullptr, nullptr, nullptr, options);
            _windVisuals[player->GetGUID()] = { at ? at->GetGUID() : ObjectGuid::Empty, player->GetPosition() };
            TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] {} wind visual areatrigger {} (Wind Visual 1233875, {} ms, attached, seen by them alone, at {:.1f}, {:.1f})",
                GameTime::GetGameTimeMS(), player->GetName(), at ? "gets" : "failed to get", remaining, player->GetPositionX(), player->GetPositionY());
        }

        // The wind's end: each areatrigger runs out with its duration; the Squall's death removes them at once.
        void EndWindVisuals(bool remove)
        {
            for (auto const& [playerGuid, visual] : _windVisuals)
            {
                if (visual.AreaTriggerGuid.IsEmpty())
                    continue;
                Player* player = ObjectAccessor::GetPlayer(instance, playerGuid);
                AreaTrigger* at = player ? ObjectAccessor::GetAreaTrigger(*player, visual.AreaTriggerGuid) : nullptr;
                if (remove && at)
                    at->Remove();
                TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] {} wind visual areatrigger {} (wind end)", GameTime::GetGameTimeMS(),
                    player ? player->GetName() : playerGuid.ToString(), !at ? "is gone" : remove ? "removed" : Trinity::StringFormat("ends in {} ms", at->GetDuration()));
            }
            _windVisuals.clear();
        }

        void SetPlayerAura(Player* player, uint32 spellId, bool wanted, Unit* caster)
        {
            bool has = player->HasAura(spellId);
            if (wanted == has)
                return;
            if (wanted)
                (caster ? caster : static_cast<Unit*>(player))->AddAura(spellId, player);
            else
                player->RemoveAurasDueToSpell(spellId);
            TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] {} {} {} (instance {}, at {:.1f}, {:.1f})", GameTime::GetGameTimeMS(), player->GetName(),
                wanted ? "gains" : "loses", spellId == SPELL_HARSH_WINDS ? "Harsh Winds 1252825" : "Sheltered 1233904", instance->GetInstanceId(),
                player->GetPositionX(), player->GetPositionY());
        }

        void LogWindEnd()
        {
            uint32 eligible = 0;
            uint32 exposed = 0;
            std::string members;
            for (auto const& [name, ms] : _windEligibleMs)
            {
                auto const it = _windExposedMs.find(name);
                uint32 const out = it != _windExposedMs.end() ? it->second : 0;
                eligible += ms;
                exposed += out;
                members += Trinity::StringFormat("{}{} {}/{}", members.empty() ? "" : ", ", name, out, ms);
            }
            TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds end (instance {}, cycle {}): exposed {} ms of {} ms eligible ({})",
                GameTime::GetGameTimeMS(), instance->GetInstanceId(), _windsCycle, exposed, eligible, members);
        }

        // The Squall's grid is far from the dream's edge: load it so the emote has a speaker.
        Creature* GetSquall(bool loadGrid)
        {
            Creature* squall = instance->GetCreature(_squall);
            if (!squall && loadGrid)
            {
                instance->LoadGrid(SquallSpawn.GetPositionX(), SquallSpawn.GetPositionY());
                squall = instance->GetCreature(_squall);
            }
            return squall;
        }

        void EndHarshWinds()
        {
            if (_windBlowing)
                LogWindEnd();
            EndWindVisuals(true);
            _windsEnded = true;
            _windsRunning = false;
            _windBlowing = false;
            for (MapReference const& ref : instance->GetPlayers())
                if (Player* player = ref.GetSource())
                {
                    player->RemoveAurasDueToSpell(SPELL_HARSH_WINDS);
                    player->RemoveAurasDueToSpell(SPELL_SHELTERED);
                }
            TC_LOG_DEBUG("scripts", "Den of Nalorakk: [{}] Harsh Winds ended for good (The Winter Squall died, instance {})", GameTime::GetGameTimeMS(),
                instance->GetInstanceId());
        }

        // A Magma Totem's health and damage follow the keystone level alone; the trial's Volatile Totem takes Fortified.
        bool IsUnaffectedByKeystoneAffixes(Creature const* creature) const override
        {
            return creature->GetEntry() == NPC_MAGMA_TOTEM;
        }

        void OnUnitDeath(Unit* unit) override
        {
            Creature* creature = unit->ToCreature();
            if (!creature)
                return;

            switch (creature->GetEntry())
            {
                case NPC_THE_WINTER_SQUALL:
                    EndHarshWinds();
                    break;
                case BOSS_THE_HOARDMONGER:
                    if (Creature* nanea = instance->GetCreature(_naneaWing))
                        StartDenOfNalorakkConversation(CONVERSATION_NANEA_HOARD_DEAD, nanea, creature->GetPosition(), { nullptr });
                    break;
                case NPC_LOA_SPEAKER_NANEA:
                    if (creature->GetGUID() == _naneaArena)
                        SetNalorakkTrial(TRIAL_PASSED);
                    break;
                default:
                    break;
            }
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: boss {} state {} (DungeonEncounter {})", type, uint32(state),
                type == DATA_THE_HOARDMONGER ? 3207 : type == DATA_SENTINEL_OF_WINTER ? 3208 : 3209);
            UpdateCheckpoint();
            if (type == DATA_THE_HOARDMONGER)
            {
                bool engaged = state == IN_PROGRESS || state == DONE;
                SetWidgetState(WORLD_STATE_HOARDMONGER_ENGAGED, engaged ? 1 : 0, engaged ? "The Hoardmonger engaged" : "The Hoardmonger reset");
            }
            return true;
        }

    private:
        PersistentInstanceScriptValue<uint32> _offeringsGathered;
        PersistentInstanceScriptValue<uint32> _caveDoorOpen;
        PersistentInstanceScriptValue<uint32> _nalorakkTrial;
        uint32 _naneaHostileAt = 0;         // game time ms Nanea's intro ends at
        uint32 _nalorakkAttackableAt = 0;   // game time ms Nalorakk's defeated-trial conversation ends at
        PersistentInstanceScriptValue<uint32> _dreamEntered;
        PersistentInstanceScriptValue<uint32> _pyreClicked;
        PersistentInstanceScriptValue<uint32> _urnsDone;
        std::map<ObjectGuid::LowType, ObjectGuid> _avatars;
        std::set<ObjectGuid> _avatarsSent;
        std::set<ObjectGuid> _urnsPlaced;
        std::set<ObjectGuid> _urnsEaten_set;
        std::map<ObjectGuid, ObjectGuid> _urnAvatars;       // by urn: the Avatar of Starvation sent to it
        std::map<ObjectGuid, uint32> _urnMealEndsAt;        // by urn: game time ms its meal ends at
        uint32 _hoardmongerAttackableAt = 0;                // game time ms The Hoardmonger is attackable at, once the urns are eaten
        uint32 _urnsEaten = 0;
        bool _urnsArmed = false;
        std::set<uint32> _gatheredSpawns;
        ObjectGuid _naneaWing;
        ObjectGuid _naneaArena;
        ObjectGuid _zuljarraHub;
        ObjectGuid _squall;
        Position const SquallSpawn = { 4519.33f, -5300.50f, 72.94f };
        uint32 _windsTick = 0;
        uint32 _windsClock = 0;
        uint32 _windsCycle = 0;
        std::map<std::string, uint32> _windEligibleMs;
        std::map<std::string, uint32> _windExposedMs;
        struct WindVisual
        {
            ObjectGuid AreaTriggerGuid;
            Position LastLogged;
        };
        std::map<ObjectGuid, WindVisual> _windVisuals;
        std::set<ObjectGuid> _windRingLogged;           // players the current wind skips inside the Harsh Winter ring
        bool _windsWarned = false;
        bool _windsRunning = false;
        bool _windsEmoted = false;
        bool _windBlowing = false;
        bool _windsEnded = false;
        ObjectGuid _zuljarraArena;
        bool _dreamGreeted = false;
        bool _zuljarraHubIntro = false;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_den_of_nalorakk_InstanceMapScript(map);
    }
};

void AddSC_instance_den_of_nalorakk()
{
    new instance_den_of_nalorakk();
}
