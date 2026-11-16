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
#include "deadmines.h"
#include "CreatureData.h"
#include "InstanceScript.h"
#include "Map.h"
#include <array>
#include <algorithm>

static constexpr ObjectData creatureData[] =
{
    { NPC_GLUBTOK,              BOSS_GLUBTOK            },
    { NPC_HELIX_GEARBREAKER,    BOSS_HELIX_GEARBREAKER  },
    { NPC_FOE_REAPER_5000,      BOSS_FOE_REAPER_5000    },
    { NPC_ADMIRAL_RIPSNARL,     BOSS_ADMIRAL_RIPSNARL   },
    { NPC_CAPTAIN_COOKIE,       BOSS_CAPTAIN_COOKIE     },
    { NPC_VANESSA_VAN_CLEEF,    BOSS_VANESSA_VANCLEEF   },
};

static constexpr DoorData doorData[] =
{
    { GO_FACTORY_DOOR,      BOSS_GLUBTOK,           EncounterDoorBehavior::OpenWhenDone             },
    { GO_MAST_ROOM_DOOR,    BOSS_HELIX_GEARBREAKER, EncounterDoorBehavior::OpenWhenDone             },
    { GO_HEAVY_DOOR,        BOSS_HELIX_GEARBREAKER, EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_FOUNDRY_DOOR,      BOSS_FOE_REAPER_5000,   EncounterDoorBehavior::OpenWhenDone             },
};

static constexpr DungeonEncounterData encounters[] =
{
    { BOSS_GLUBTOK,             {{ 2976, 2981 }}  },
    { BOSS_HELIX_GEARBREAKER,   {{ 2977, 2982 }}  },
    { BOSS_FOE_REAPER_5000,     {{ 2975, 2980 }}  },
    { BOSS_ADMIRAL_RIPSNARL,    {{ 2974, 2979 }}  },
    { BOSS_CAPTAIN_COOKIE,      {{ 2973, 2978 }}  },
    { BOSS_VANESSA_VANCLEEF,    {{ 1081 }}  }
};

// The entrance camps of the two teams (Lieutenant Horatio Laine's Stormwind investigators, Kagtha's Shattered Hand):
// one instance shows its own team's camp only. Both were spawned for everyone, and the Shattered Hand Assassins
// (faction 29, enemy of the Alliance) attacked an Alliance player at the entrance, where 26320's Incense Burner is used.
static constexpr std::array<uint32, 5> AllianceCampEntries = { 491, 46612, 46613, 46614, 50595 };
static constexpr std::array<uint32, 5> HordeCampEntries = { 46889, 46890, 46902, 46903, 46906 };

class instance_deadmines : public InstanceMapScript
{
public:
    instance_deadmines() : InstanceMapScript(DMScriptName, 36) {  }

    struct instance_deadmines_InstanceMapScript : public InstanceScript
    {
        instance_deadmines_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, {});
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType /*spawnId*/, CreatureData const* data) override
        {
            TeamId const team = instance->GetTeamIdInInstance();
            auto const& otherCamp = team == TEAM_ALLIANCE ? HordeCampEntries : AllianceCampEntries;
            if (team != TEAM_NEUTRAL && std::find(otherCamp.begin(), otherCamp.end(), data->id) != otherCamp.end())
                return 0;
            return data->id;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_deadmines_InstanceMapScript(map);
    }
};

void AddSC_instance_deadmines()
{
    new instance_deadmines();
}
