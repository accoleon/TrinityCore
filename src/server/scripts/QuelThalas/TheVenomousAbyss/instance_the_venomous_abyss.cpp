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

#include "GameTime.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "the_venomous_abyss.h"
#include <array>

static constexpr ObjectData creatureData[] =
{
    { BOSS_NEKZALI,             DATA_CREATURE_NEKZALI         },
    { BOSS_BLOOD_OF_ULATEK,     DATA_CREATURE_BLOOD_OF_ULATEK },
    { BOSS_BREATH_OF_ULATEK,    DATA_CREATURE_BREATH_OF_ULATEK },
    { BOSS_FIRST_MATE_NAMA,     DATA_CREATURE_NAMA            },
    { BOSS_SCROLLSAGE_IKU,      DATA_CREATURE_IKU             },
    { BOSS_TRADER_GEBBO,        DATA_CREATURE_GEBBO           },
    { BOSS_VASHNIK,             DATA_CREATURE_VASHNIK         },
    { BOSS_SSZORAK,             DATA_CREATURE_SSZORAK         },
    { BOSS_ITHRAZ,              DATA_CREATURE_ITHRAZ          },
    { BOSS_VEXHUL,              DATA_CREATURE_VEXHUL          },
    { BOSS_ZULJAN,              DATA_CREATURE_ZULJAN          },
    { BOSS_HEX_LORD_MALACRASS,  DATA_CREATURE_MALACRASS       },
    { BOSS_ULATEK,              DATA_CREATURE_ULATEK          },
    { 0,                        0                             }
};

static constexpr DungeonEncounterData const encounters[] =
{
    { DATA_NEKZALI,            {{ 3470 }} },
    { DATA_ENTOMBED_SENTINELS, {{ 3445 }} },
    { DATA_LOST_EXPLORERS,     {{ 3497 }} },
    { DATA_VASHNIK,            {{ 3455 }} },
    { DATA_SSZORAK,            {{ 3420 }} },
    { DATA_TWIN_FANGS,         {{ 3421 }} },
    { DATA_COILED_ALTAR,       {{ 3429 }} },
    { DATA_ULATEK,             {{ 3492 }} }
};

class instance_the_venomous_abyss : public InstanceMapScript
{
public:
    instance_the_venomous_abyss() : InstanceMapScript(VAScriptName, 3004) { }

    struct instance_the_venomous_abyss_InstanceMapScript : public InstanceScript
    {
        instance_the_venomous_abyss_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(VADataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, {});
            LoadDungeonEncounterData(encounters);
        }

        bool SetBossState(uint32 id, EncounterState state) override
        {
            EncounterState const previous = GetBossState(id);
            if (!InstanceScript::SetBossState(id, state))
                return false;

            if (state == IN_PROGRESS && id < EncounterCount)
                _encounterStart[id] = GameTime::GetGameTimeMS();

            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: encounter {} (DungeonEncounter {}) {} -> {}",
                id, id < EncounterCount ? encounters[id].DungeonEncounterId[0] : 0, GetBossStateName(previous), GetBossStateName(state));
            return true;
        }

        uint32 GetData(uint32 type) const override
        {
            if (type >= DATA_ENCOUNTER_ELAPSED && type < DATA_ENCOUNTER_ELAPSED + EncounterCount)
            {
                uint32 const start = _encounterStart[type - DATA_ENCOUNTER_ELAPSED];
                return start ? GameTime::GetGameTimeMS() - start : 0;
            }
            return 0;
        }

    private:
        std::array<uint32, EncounterCount> _encounterStart = { };
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_the_venomous_abyss_InstanceMapScript(map);
    }
};

void AddSC_instance_the_venomous_abyss()
{
    new instance_the_venomous_abyss();
}
