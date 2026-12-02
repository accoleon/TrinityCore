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

#include "ScriptMgr.h"
#include "shadowfang_keep.h"
#include "Creature.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
constexpr ObjectData creatureData[] =
{
    { NPC_BARON_ASHBURY,        BOSS_BARON_ASHBURY          },
    { NPC_BARON_SILVERLAINE,    BOSS_BARON_SILVERLAINE      },
    { NPC_COMMANDER_SPRINGVALE, BOSS_COMMANDER_SPRINGVALE   },
    { NPC_LORD_WALDEN,          BOSS_LORD_WALDEN            },
    { NPC_LORD_GODFREY,         BOSS_LORD_GODFREY           },
    { NPC_DEBUG_ANNOUNCER,      DATA_DEBUG_ANNOUNCER        },
};

constexpr ObjectData gameobjectData[] =
{
    { GO_COURTYARD_DOOR,    DATA_COURTYARD_DOOR },
    { GO_SORCERERS_DOOR,    DATA_SORCERER_GATE  },
    { GO_ARUGALS_LAIR,      DATA_ARUGAL_DOOR    },
};

constexpr DungeonEncounterData encounters[] =
{
    { BOSS_BARON_ASHBURY,           {{ 1069 }}  },
    { BOSS_BARON_SILVERLAINE,       {{ 1070 }}  },
    { BOSS_COMMANDER_SPRINGVALE,    {{ 1071 }}  },
    { BOSS_LORD_WALDEN,             {{ 1073 }}  },
    { BOSS_LORD_GODFREY,            {{ 1072 }}  },
    { BOSS_APOTHECARY_HUMMEL,       {{ 2879 }}  }
};

// The spawn groups of the troop progression (sql: spawn_group_template 12194-12214). A group holds the troops one team
// meets at one point of the instance; the instance spawns them per team, the troops' SmartAI walks the scene.
enum SFKSpawnGroups : uint32
{
    SPAWN_GROUP_ENTRANCE_ALLIANCE                       = 12194, // Spawned by default when Baron Ashbury is not defeated for Alliance players
    SPAWN_GROUP_ENTRANCE_HORDE                          = 12195, // Spawned by default when Baron Ashbury is not defeated for Horde players

    SPAWN_GROUP_DISEASE_CLOUDS_ENTRANCE                 = 12196, // Spawned for Horde players when the first player enters
    SPAWN_GROUP_DISEASE_CLOUDS_BARON_ASHBURY            = 12197, // Spawned for Horde players when Baron Ashbury has been defeated
    SPAWN_GROUP_DISEASE_CLOUDS_BARON_SILVERLAINE        = 12198, // Spawned for Horde players when Baron Silverlaine has been defeated
    SPAWN_GROUP_DISEASE_CLOUDS_COMMANDER_SPRINGVALE     = 12199, // Spawned for Horde players when Commander Springvale has been defeated
    SPAWN_GROUP_DISEASE_CLOUDS_LORD_WALDEN              = 12200, // Spawned for Horde players when Lord Walden has been defeated

    SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_ALLIANCE       = 12201, // Spawned for Alliance players when Lord Walden has been defeated
    SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_HORDE          = 12202, // Spawned for Horde players when Lord Walden has been defeated

    SPAWN_GROUP_BARON_ASHBURY_TROUPS_ALLIANCE           = 12203, // Spawned for Alliance players when Baron Ashbury has been defeated
    SPAWN_GROUP_BARON_ASHBURY_TROUPS_HORDE              = 12204, // Spawned for Horde players when Baron Ashbury has been defeated

    SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_ALLIANCE       = 12205, // Spawned for Alliance players when Baron Silverlaine has been defeated
    SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_HORDE          = 12206, // Spawned for Horde players when Baron Silverlaine has been defeated

    SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_ALLIANCE    = 12207, // Spawned for Alliance players when Commander Springvale has been defeated
    SPAWN_GROUP_OUTSIDE_TROUPS_ALLIANCE                 = 12208, // Spawned for Alliance players when triggering an areatrigger after defeating Commander Springvale
    SPAWN_GROUP_LORD_WALDEN_TROUPS_ALLIANCE             = 12209, // Spawned for Alliance players when Lord Walden has been defeated

    SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_HORDE       = 12210, // Spawned for Horde players when Commander Springvale or Lord Walden has been defeated
    SPAWN_GROUP_COMMANDER_SPRINGVALE_BELMONT            = 12211, // Spawned for Horde players when Commander Springvale has been defeated
    SPAWN_GROUP_LORD_WALDEN_BELMONT                     = 12212, // Spawned for Horde players when Lord Walden has been defeated

    SPAWN_GROUP_LORD_GODFREY_IVAR_BLOODFANG             = 12213, // Spawned for Alliance players when triggering an areatrigger near Lord Godfrey's room
    SPAWN_GROUP_LORD_GODFREY_BELMONT                    = 12214  // Spawned for Horde players when triggering an areatrigger near Lord Godfrey's room
};

struct SpawnGroupInfo
{
    uint32 AllianceSpawnGroup = 0;
    uint32 HordeSpawnGroup = 0;
    uint32 DiseaseCloudsSpawnGroup = 0;
};

std::unordered_map<uint32 /*boss data id*/, SpawnGroupInfo> const SpawnGroupsByBossStateId =
{
    { BOSS_BARON_ASHBURY,           { SPAWN_GROUP_BARON_ASHBURY_TROUPS_ALLIANCE,        SPAWN_GROUP_BARON_ASHBURY_TROUPS_HORDE,         SPAWN_GROUP_DISEASE_CLOUDS_BARON_ASHBURY        } },
    { BOSS_BARON_SILVERLAINE,       { SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_ALLIANCE,    SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_HORDE,     SPAWN_GROUP_DISEASE_CLOUDS_BARON_SILVERLAINE    } },
    { BOSS_COMMANDER_SPRINGVALE,    { SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_ALLIANCE, SPAWN_GROUP_COMMANDER_SPRINGVALE_BELMONT,       SPAWN_GROUP_DISEASE_CLOUDS_COMMANDER_SPRINGVALE } },
    { BOSS_LORD_WALDEN,             { SPAWN_GROUP_LORD_WALDEN_TROUPS_ALLIANCE,          SPAWN_GROUP_LORD_WALDEN_BELMONT,                SPAWN_GROUP_DISEASE_CLOUDS_LORD_WALDEN          } },
};

// A door the troops open once their boss is dead. The troop SmartAI activates the gameobject; the instance opens it
// itself when that has not happened FallbackDelay after the boss' DONE, and keeps it open afterwards (a late SmartAI
// activation toggles an open door closed).
constexpr uint32 DoorFallbackDelay = 60 * IN_MILLISECONDS;

struct TroopDoor
{
    uint32 DoorData;
    uint32 DoorEntry;
    uint32 BossData;
    bool ClosedWhileGodfreyFight;   // Arugal's Lair: closed while Lord Godfrey is IN_PROGRESS

    // runtime
    bool Watching = false;          // boss is DONE and the door has not been seen open yet
    bool Opened = false;            // the door was seen open (troop) or opened by the fallback
    uint32 Elapsed = 0;
};
}

class instance_shadowfang_keep : public InstanceMapScript
{
public:
    instance_shadowfang_keep() : InstanceMapScript(SFKScriptName, 33) { }

    struct instance_shadowfang_keep_InstanceMapScript : public InstanceScript
    {
        instance_shadowfang_keep_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameobjectData);
            LoadDungeonEncounterData(encounters);

            // The three doors are not in DoorData: DoorData would hold them open from the start (OpenWhenNotInProgress)
            // or open them with the boss, while the troops open them. They are managed in OnGameObjectCreate, Update
            // and SetBossState below.
            _doors.push_back({ DATA_COURTYARD_DOOR, GO_COURTYARD_DOOR, BOSS_BARON_ASHBURY, false });
            _doors.push_back({ DATA_SORCERER_GATE,  GO_SORCERERS_DOOR, BOSS_LORD_WALDEN,   false });
            _doors.push_back({ DATA_ARUGAL_DOOR,    GO_ARUGALS_LAIR,   BOSS_LORD_WALDEN,   true  });
        }

        // Baron Ashbury, Baron Silverlaine, Commander Springvale, Lord Walden and Lord Godfrey have no boss script of
        // their own yet: their death ends their encounter. Apothecary Hummel's script sets his own state.
        void OnUnitDeath(Unit* unit) override
        {
            Creature* creature = unit->ToCreature();
            if (!creature)
                return;

            switch (creature->GetEntry())
            {
                case NPC_BARON_ASHBURY:
                    SetBossState(BOSS_BARON_ASHBURY, DONE);
                    break;
                case NPC_BARON_SILVERLAINE:
                    SetBossState(BOSS_BARON_SILVERLAINE, DONE);
                    break;
                case NPC_COMMANDER_SPRINGVALE:
                    SetBossState(BOSS_COMMANDER_SPRINGVALE, DONE);
                    break;
                case NPC_LORD_WALDEN:
                    SetBossState(BOSS_LORD_WALDEN, DONE);
                    break;
                case NPC_LORD_GODFREY:
                    SetBossState(BOSS_LORD_GODFREY, DONE);
                    break;
                default:
                    break;
            }
        }

        void OnPlayerEnter(Player* player) override
        {
            if (_teamInInstance.has_value())
                return;

            _teamInInstance = player->GetTeam();

            // Entrance troops while Baron Ashbury has not been defeated yet
            if (GetBossState(BOSS_BARON_ASHBURY) != DONE)
                SpawnGroup(IsAlliance() ? SPAWN_GROUP_ENTRANCE_ALLIANCE : SPAWN_GROUP_ENTRANCE_HORDE);

            // Disease clouds: the entrance ones and one set per defeated boss
            if (!IsAlliance())
            {
                SpawnGroup(SPAWN_GROUP_DISEASE_CLOUDS_ENTRANCE);
                for (uint32 bossId : { BOSS_BARON_ASHBURY, BOSS_BARON_SILVERLAINE, BOSS_COMMANDER_SPRINGVALE, BOSS_LORD_WALDEN })
                    if (GetBossState(bossId) == DONE)
                        SpawnGroup(SpawnGroupsByBossStateId.at(bossId).DiseaseCloudsSpawnGroup);
            }

            // Dead troops in front of Lord Godfrey when Lord Walden has been defeated already
            if (GetBossState(BOSS_LORD_WALDEN) == DONE)
                SpawnGroup(IsAlliance() ? SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_ALLIANCE : SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_HORDE);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_FORSAKEN_BLIGHTSPREADER:
                    creature->SetDisplayFromModel(0);
                    break;
                case NPC_HIGH_WARLORD_CROMUSH:
                    if (creature->IsSummon())
                        _cromushGUID = creature->GetGUID();
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            for (TroopDoor& door : _doors)
            {
                if (door.DoorEntry != go->GetEntry())
                    continue;

                // Restore the door from the saved boss state: open once its troops had their scene, closed before
                if (GetBossState(door.BossData) == DONE && !(door.ClosedWhileGodfreyFight && GetBossState(BOSS_LORD_GODFREY) == IN_PROGRESS))
                {
                    door.Opened = true;
                    door.Watching = false;
                    go->SetGoState(GO_STATE_ACTIVE);
                }
                else
                    go->SetGoState(GO_STATE_READY);
                break;
            }
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            // Arugal's Lair stays closed while Lord Godfrey is fought and opens again afterwards
            if (type == BOSS_LORD_GODFREY)
                ApplyDoorStates();

            if (state != DONE)
                return true;

            for (TroopDoor& door : _doors)
            {
                if (door.BossData != type || door.Opened)
                    continue;
                door.Watching = true;
                door.Elapsed = 0;
            }

            // A boss state set before any player entered (loaded instance, GM command) has no team to spawn for;
            // OnPlayerEnter spawns the troops that match the saved progress.
            if (!_teamInInstance.has_value())
                return true;

            auto itr = SpawnGroupsByBossStateId.find(type);
            if (itr == SpawnGroupsByBossStateId.end())
                return true;

            SpawnGroupInfo const& spawnGroupInfo = itr->second;

            // Clean up previous spawned groups
            DespawnPreviousTroups();

            // Spawn group linked to boss encounter
            SpawnGroup(IsAlliance() ? spawnGroupInfo.AllianceSpawnGroup : spawnGroupInfo.HordeSpawnGroup);

            // Spawn disease clouds linked to boss encounter
            if (!IsAlliance())
                SpawnGroup(spawnGroupInfo.DiseaseCloudsSpawnGroup);

            // Spawn dead troops after defeating Lord Walden
            if (type == BOSS_LORD_WALDEN)
                SpawnGroup(IsAlliance() ? SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_ALLIANCE : SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_HORDE);

            // Special case for Commander Springvale Horde troops
            if (!IsAlliance())
            {
                if ((type == BOSS_LORD_WALDEN && GetBossState(BOSS_COMMANDER_SPRINGVALE) != DONE)
                    || (type == BOSS_COMMANDER_SPRINGVALE && GetBossState(BOSS_LORD_WALDEN) != DONE))
                    SpawnGroup(SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_HORDE);
            }

            return true;
        }

        void SetData(uint32 type, uint32 /*value*/) override
        {
            if (!_teamInInstance.has_value())
                return;

            switch (type)
            {
                case DATA_OUTSIDE_TROUPS_SPAWN:
                    if (IsAlliance())
                        SpawnGroup(SPAWN_GROUP_OUTSIDE_TROUPS_ALLIANCE);
                    break;
                case DATA_GODFREY_INTRO_SPAWN:
                    if (IsAlliance())
                        DespawnGroup(SPAWN_GROUP_LORD_WALDEN_TROUPS_ALLIANCE);
                    else
                    {
                        DespawnGroup(SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_HORDE);
                        DespawnGroup(SPAWN_GROUP_LORD_WALDEN_BELMONT);
                    }

                    SpawnGroup(IsAlliance() ? SPAWN_GROUP_LORD_GODFREY_IVAR_BLOODFANG : SPAWN_GROUP_LORD_GODFREY_BELMONT);
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_TEAM_IN_INSTANCE:
                    return _teamInInstance.has_value() ? uint32(*_teamInInstance) : 0;
                default:
                    break;
            }
            return 0;
        }

        void Update(uint32 diff) override
        {
            for (TroopDoor& door : _doors)
            {
                if (!door.Watching)
                    continue;

                door.Elapsed += diff;

                GameObject* go = GetGameObject(door.DoorData);
                if (!go)
                    continue;

                if (go->GetGoState() == GO_STATE_ACTIVE)
                {
                    door.Watching = false;
                    door.Opened = true;
                    LogDoorOpened(door, "troop");
                }
                else if (door.Elapsed >= DoorFallbackDelay)
                {
                    door.Watching = false;
                    door.Opened = true;
                    if (!(door.ClosedWhileGodfreyFight && GetBossState(BOSS_LORD_GODFREY) == IN_PROGRESS))
                        go->SetGoState(GO_STATE_ACTIVE);
                    LogDoorOpened(door, "fallback");
                }
            }

            // A troop's late activation toggles an open door closed: keep the opened doors open
            ApplyDoorStates();
        }

    private:
        bool IsAlliance() const { return _teamInInstance.has_value() && *_teamInInstance == ALLIANCE; }
        char const* TeamName() const { return !_teamInInstance.has_value() ? "NONE" : (*_teamInInstance == ALLIANCE ? "ALLIANCE" : "HORDE"); }

        std::string GroupName(uint32 groupId) const
        {
            if (SpawnGroupTemplateData const* data = instance->GetSpawnGroupData(groupId))
                return data->name;
            return "?";
        }

        void SpawnGroup(uint32 groupId)
        {
            instance->SpawnGroupSpawn(groupId);
            _spawnedGroups.insert(groupId);
            TC_LOG_INFO("scripts.sfk", "SFK instance {} team {} spawn group {} ({})", instance->GetInstanceId(), TeamName(), groupId, GroupName(groupId));
        }

        void DespawnGroup(uint32 groupId)
        {
            // Only groups this instance spawned are despawned (and logged)
            if (!_spawnedGroups.erase(groupId))
                return;

            instance->SpawnGroupDespawn(groupId);
            TC_LOG_INFO("scripts.sfk", "SFK instance {} team {} despawn group {} ({})", instance->GetInstanceId(), TeamName(), groupId, GroupName(groupId));
        }

        void DespawnPreviousTroups()
        {
            if (IsAlliance())
            {
                DespawnGroup(SPAWN_GROUP_ENTRANCE_ALLIANCE);
                DespawnGroup(SPAWN_GROUP_BARON_ASHBURY_TROUPS_ALLIANCE);
                DespawnGroup(SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_ALLIANCE);
                DespawnGroup(SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_ALLIANCE);
                DespawnGroup(SPAWN_GROUP_OUTSIDE_TROUPS_ALLIANCE);
            }
            else
            {
                DespawnGroup(SPAWN_GROUP_ENTRANCE_HORDE);
                DespawnGroup(SPAWN_GROUP_BARON_ASHBURY_TROUPS_HORDE);
                DespawnGroup(SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_HORDE);
                DespawnGroup(SPAWN_GROUP_COMMANDER_SPRINGVALE_BELMONT);

                // Despawn the summoned Cromush version as he is not a part of the spawn groups
                if (Creature* cromush = instance->GetCreature(_cromushGUID))
                    cromush->DespawnOrUnsummon();
            }
        }

        void LogDoorOpened(TroopDoor const& door, char const* source) const
        {
            TC_LOG_INFO("scripts.sfk", "SFK instance {} door {} opened by {} at +{:.1f}s after boss {} DONE",
                instance->GetInstanceId(), door.DoorEntry, source, door.Elapsed / 1000.0f, door.BossData);
        }

        // An opened door stays open, except Arugal's Lair while Lord Godfrey is IN_PROGRESS (closed then, open again
        // when the encounter ends or is reset).
        void ApplyDoorStates()
        {
            for (TroopDoor const& door : _doors)
            {
                if (!door.Opened)
                    continue;

                GameObject* go = GetGameObject(door.DoorData);
                if (!go)
                    continue;

                GOState wanted = (door.ClosedWhileGodfreyFight && GetBossState(BOSS_LORD_GODFREY) == IN_PROGRESS) ? GO_STATE_READY : GO_STATE_ACTIVE;
                if (go->GetGoState() != wanted)
                    go->SetGoState(wanted);
            }
        }

        Optional<Team> _teamInInstance;
        ObjectGuid _cromushGUID;
        std::set<uint32> _spawnedGroups;
        std::vector<TroopDoor> _doors;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_shadowfang_keep_InstanceMapScript(map);
    }
};

void AddSC_instance_shadowfang_keep()
{
    new instance_shadowfang_keep();
}
