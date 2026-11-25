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

#include "InstanceScript.h"
#include "ScriptMgr.h"
#include "den_of_nalorakk.h"

static constexpr ObjectData creatureData[] =
{
    { BOSS_THE_HOARDMONGER,    DATA_THE_HOARDMONGER    },
    { BOSS_SENTINEL_OF_WINTER, DATA_SENTINEL_OF_WINTER },
    { BOSS_NALORAKK,           DATA_NALORAKK           }
};

static constexpr DungeonEncounterData const encounters[] =
{
    { DATA_THE_HOARDMONGER,    {{ 3207 }} },
    { DATA_SENTINEL_OF_WINTER, {{ 3208 }} },
    { DATA_NALORAKK,           {{ 3209 }} }
};

// Vine Door (4954.7, -4853.3, -23.0) stands in the entrance of Nalorakk's arena, between the Grizzled
// Warbringers and Nalorakk, beside Zul'jarra.
static constexpr DoorData doorData[] =
{
    { GO_VINE_DOOR, DATA_NALORAKK, EncounterDoorBehavior::OpenWhenNotInProgress }
};

class instance_den_of_nalorakk : public InstanceMapScript
{
public:
    instance_den_of_nalorakk() : InstanceMapScript(DNScriptName, 2825) { }

    struct instance_den_of_nalorakk_InstanceMapScript : public InstanceScript
    {
        instance_den_of_nalorakk_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, {});
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }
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
