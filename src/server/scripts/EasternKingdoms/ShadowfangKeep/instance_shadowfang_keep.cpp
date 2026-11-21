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
#include "InstanceScript.h"
#include "Creature.h"

static constexpr ObjectData creatureData[] =
{
    { NPC_BARON_ASHBURY,        BOSS_BARON_ASHBURY          },
    { NPC_BARON_SILVERLAINE,    BOSS_BARON_SILVERLAINE      },
    { NPC_COMMANDER_SPRINGVALE, BOSS_COMMANDER_SPRINGVALE   },
    { NPC_LORD_WALDEN,          BOSS_LORD_WALDEN            },
    { NPC_LORD_GODFREY,         BOSS_LORD_GODFREY           },
};

static constexpr ObjectData gameobjectData[] =
{
    { GO_COURTYARD_DOOR,    DATA_COURTYARD_DOOR },
    { GO_SORCERERS_DOOR,    DATA_SORCERER_GATE  },
    { GO_ARUGALS_LAIR,      DATA_ARUGAL_DOOR    },
};

// The Courtyard Door opens once Baron Ashbury is dead, the Sorcerer's Gate and Arugal's Lair once Lord Walden is;
// Arugal's Lair closes while Lord Godfrey is fought. DoorData restores each door from the saved boss states.
static constexpr DoorData doorData[] =
{
    { GO_COURTYARD_DOOR,    BOSS_BARON_ASHBURY,     EncounterDoorBehavior::OpenWhenDone             },
    { GO_SORCERERS_DOOR,    BOSS_LORD_WALDEN,       EncounterDoorBehavior::OpenWhenDone             },
    { GO_ARUGALS_LAIR,      BOSS_LORD_WALDEN,       EncounterDoorBehavior::OpenWhenDone             },
    { GO_ARUGALS_LAIR,      BOSS_LORD_GODFREY,      EncounterDoorBehavior::OpenWhenNotInProgress    },
};

static constexpr DungeonEncounterData encounters[] =
{
    { BOSS_BARON_ASHBURY,           {{ 1069 }}  },
    { BOSS_BARON_SILVERLAINE,       {{ 1070 }}  },
    { BOSS_COMMANDER_SPRINGVALE,    {{ 1071 }}  },
    { BOSS_LORD_WALDEN,             {{ 1073 }}  },
    { BOSS_LORD_GODFREY,            {{ 1072 }}  },
    { BOSS_APOTHECARY_HUMMEL,       {{ 2879 }}  }
};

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
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        // Baron Ashbury, Baron Silverlaine, Commander Springvale, Lord Walden and Lord Godfrey have no boss script of
        // their own: their death ends their encounter. Apothecary Hummel's script sets his own state.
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
