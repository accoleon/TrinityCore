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
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "Player.h"
#include "CreatureAI.h"
#include "Map.h"
#include "TemporarySummon.h"
#include "ScriptMgr.h"
#include "the_venomous_abyss.h"
#include <array>
#include <cmath>
#include <vector>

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
    { BOSS_GORE_RATTLE,         DATA_CREATURE_GORE_RATTLE     },
    { NPC_ZULJARRA,             DATA_CREATURE_ZULJARRA        },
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

            if (state == DONE)
            {
                RefreshAllGates();
                AnnounceWingProgress(id);
            }

            if (id == DATA_LOST_EXPLORERS)
            {
                if (state == IN_PROGRESS)
                    PlaceExplorersAdds();
                else
                    RemoveExplorersAdds();
            }
            return true;
        }

        // The wings gate the bosses: The Twin Fangs waits for the four wing bosses, The Coiled Altar and Ula'tek wait for
        // The Twin Fangs. The check never looks at the player, so a GM account skipping the required bosses meets it too.
        bool CheckRequiredBosses(uint32 bossId, Player const* /*player*/ = nullptr) const override
        {
            return RequirementsMet(bossId);
        }

        bool RequirementsMet(uint32 bossId) const
        {
            switch (bossId)
            {
                case DATA_TWIN_FANGS:
                    return GetBossState(DATA_ENTOMBED_SENTINELS) == DONE && GetBossState(DATA_VASHNIK) == DONE
                        && GetBossState(DATA_LOST_EXPLORERS) == DONE && GetBossState(DATA_SSZORAK) == DONE;
                case DATA_COILED_ALTAR:
                case DATA_ULATEK:
                    return GetBossState(DATA_TWIN_FANGS) == DONE;
                default:
                    return true;
            }
        }

        std::string MissingRequirements(uint32 bossId) const
        {
            std::string missing;
            auto add = [&](uint32 required, char const* name)
            {
                if (GetBossState(required) != DONE)
                    missing += Trinity::StringFormat("{}{} ({})", missing.empty() ? "" : ", ", name, GetBossStateName(GetBossState(required)));
            };
            if (bossId == DATA_TWIN_FANGS)
            {
                add(DATA_ENTOMBED_SENTINELS, "Entombed Sentinels");
                add(DATA_VASHNIK, "Vashnik");
                add(DATA_LOST_EXPLORERS, "The Lost Explorers");
                add(DATA_SSZORAK, "Sszorak");
            }
            else if (bossId == DATA_COILED_ALTAR || bossId == DATA_ULATEK)
                add(DATA_TWIN_FANGS, "The Twin Fangs");
            return missing;
        }

        // A gated boss cannot be attacked: UNIT_FLAG_NON_ATTACKABLE and UNIT_FLAG_IMMUNE_TO_PC hold until the requirements are met.
        void ApplyGate(Creature* creature, bool logChange)
        {
            for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
            {
                if (boss.Entry != creature->GetEntry())
                    continue;

                bool const gated = !RequirementsMet(boss.BossId);
                if (boss.BossId != DATA_TWIN_FANGS && boss.BossId != DATA_COILED_ALTAR && boss.BossId != DATA_ULATEK)
                    return;

                uint32 const templateFlags = creature->GetCreatureTemplate()->unit_flags;
                bool changed = false;
                for (UnitFlags flag : { UNIT_FLAG_NON_ATTACKABLE, UNIT_FLAG_IMMUNE_TO_PC })
                {
                    if (gated && !creature->HasUnitFlag(flag))
                    {
                        creature->SetUnitFlag(flag);
                        changed = true;
                    }
                    else if (!gated && creature->HasUnitFlag(flag) && !(templateFlags & flag))
                    {
                        creature->RemoveUnitFlag(flag);
                        changed = true;
                    }
                }
                if (changed || logChange)
                    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) {} (encounter {}{}{})", creature->GetName(), creature->GetEntry(),
                        gated ? "gated" : "ungated", boss.BossId, gated ? ", missing " : "", gated ? MissingRequirements(boss.BossId) : std::string());
                return;
            }
        }

        void RefreshAllGates()
        {
            for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
                if (Creature* creature = GetCreature(boss.Slot))
                    ApplyGate(creature, false);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);
            for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
                if (boss.Entry == creature->GetEntry())
                    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) spawned (spawn {}), encounter {} {}", creature->GetName(),
                        creature->GetEntry(), creature->GetSpawnId(), boss.BossId, GetBossStateName(GetBossState(boss.BossId)));
            ApplyGate(creature, true);
        }

        void AfterDataLoad() override
        {
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: saved lock loaded, bosses {}",
                GetSaveStateSummary());
            for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
                if (Creature* creature = GetCreature(boss.Slot))
                    ApplyGate(creature, true);
        }

        std::string GetSaveStateSummary() const
        {
            std::string summary;
            for (uint32 i = 0; i < EncounterCount; ++i)
                summary += Trinity::StringFormat("{}{}={}", i ? " " : "", i, GetBossStateName(GetBossState(i)));
            return summary;
        }

        void SetData(uint32 type, uint32 /*data*/) override
        {
            if (type == DATA_REFRESH_GATE)
                RefreshAllGates();
        }

        // Zul'jarra greets the first player and reports the wing progress.
        void Say(uint8 group, uint32 broadcastTextId)
        {
            Creature* zuljarra = GetCreature(DATA_CREATURE_ZULJARRA);
            if (!zuljarra)
            {
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Zul'jarra line {} (broadcast text {}) not said, Zul'jarra is not in the instance", group, broadcastTextId);
                return;
            }
            sCreatureTextMgr->SendChat(zuljarra, group);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Zul'jarra says group {} (broadcast text {})", group, broadcastTextId);
        }

        void OnPlayerEnter(Player* /*player*/) override
        {
            if (_greeted)
                return;
            _greeted = true;
            Say(0, 312348);
        }

        void AnnounceWingProgress(uint32 id)
        {
            bool const wingBoss = id == DATA_ENTOMBED_SENTINELS || id == DATA_VASHNIK || id == DATA_LOST_EXPLORERS || id == DATA_SSZORAK;
            if (!wingBoss)
                return;

            if (RequirementsMet(DATA_TWIN_FANGS))
            {
                Say(2, 312360);
                _secondLineTimer = 6000;
            }
            else if ((id == DATA_ENTOMBED_SENTINELS || id == DATA_VASHNIK) && GetBossState(DATA_ENTOMBED_SENTINELS) == DONE && GetBossState(DATA_VASHNIK) == DONE)
                Say(1, 312359);
        }

        void Update(uint32 diff) override
        {
            if (!_secondLineTimer)
                return;
            if (_secondLineTimer > diff)
            {
                _secondLineTimer -= diff;
                return;
            }
            _secondLineTimer = 0;
            Say(3, 312361);
        }

        // The Lost Explorers: Mor'zahi watches from the far side of the camp, Hoji prowls beside it and seven Creepy
        // Statues ring the camp. They are placed when the explorers are pulled and leave when the encounter ends.
        void PlaceExplorersAdds()
        {
            RemoveExplorersAdds();
            Creature* reference = GetCreature(DATA_CREATURE_GEBBO);
            if (!reference)
                return;

            Position const center(699.0f, 460.0f, 451.684f);
            auto place = [&](uint32 entry, float x, float y)
            {
                float z = center.GetPositionZ();
                reference->UpdateAllowedPositionZ(x, y, z);
                Position const pos(x, y, z, std::atan2(center.GetPositionY() - y, center.GetPositionX() - x));
                if (TempSummon* add = instance->SummonCreature(entry, pos))
                {
                    _explorersAdds.push_back(add->GetGUID());
                    if (add->AI())
                        add->AI()->DoAction(ACTION_ENCOUNTER_START);
                }
            };

            place(NPC_MORZAHI, center.GetPositionX() + 16.0f, center.GetPositionY());
            place(NPC_HOJI, center.GetPositionX() + 12.0f, center.GetPositionY() - 12.0f);
            for (uint32 i = 0; i < 7; ++i)
            {
                float const angle = float(i) * 2.0f * float(M_PI) / 7.0f;
                place(NPC_CREEPY_STATUE, center.GetPositionX() + 24.0f * std::cos(angle), center.GetPositionY() + 24.0f * std::sin(angle));
            }
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3497 t=0.0s] The Lost Explorers: {} encounter adds placed (Mor'zahi, Hoji, Creepy Statue x7)",
                _explorersAdds.size());
        }

        void RemoveExplorersAdds()
        {
            if (_explorersAdds.empty())
                return;
            for (ObjectGuid const& guid : _explorersAdds)
                if (Creature* add = instance->GetCreature(guid))
                    add->DespawnOrUnsummon();
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: The Lost Explorers: {} encounter adds despawned", _explorersAdds.size());
            _explorersAdds.clear();
        }

        uint32 GetData(uint32 type) const override
        {
            if (type >= DATA_ENCOUNTER_GATED && type < DATA_ENCOUNTER_GATED + EncounterCount)
                return RequirementsMet(type - DATA_ENCOUNTER_GATED) ? 0 : 1;
            if (type >= DATA_ENCOUNTER_ELAPSED && type < DATA_ENCOUNTER_ELAPSED + EncounterCount)
            {
                uint32 const start = _encounterStart[type - DATA_ENCOUNTER_ELAPSED];
                return start ? GameTime::GetGameTimeMS() - start : 0;
            }
            return 0;
        }

    private:
        std::array<uint32, EncounterCount> _encounterStart = { };
        std::vector<ObjectGuid> _explorersAdds;
        bool _greeted = false;
        uint32 _secondLineTimer = 0;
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
