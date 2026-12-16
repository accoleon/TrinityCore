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

#include "GameObject.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "CreatureAI.h"
#include "Map.h"
#include "TemporarySummon.h"
#include "ScriptMgr.h"
#include "the_venomous_abyss.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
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

static constexpr DoorData doorData[] =
{
    { GO_SOULCOIL_WELL_NORTH_GATE, DATA_NEKZALI, EncounterDoorBehavior::OpenWhenDone },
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

// A raid finder wing: the LFGDungeons row it is queued by and its two encounters, the second waiting for the first.
struct VenomousAbyssRaidFinderWing
{
    uint32 LfgDungeonsId;
    uint32 FirstBossId;
    uint32 SecondBossId;
    char const* Name;
};

constexpr uint32 RaidFinderSoulcoilers = 3316;
// The Pit of Fangs lies east of the Blood Altar door: the first living player past this x speaks the Pit of Fangs
// conversation.
constexpr float PitOfFangsEntryX = 540.0f;

static constexpr VenomousAbyssRaidFinderWing RaidFinderWings[] =
{
    { 3316, DATA_NEKZALI,            DATA_TWIN_FANGS, "The Soulcoilers"     },
    { 3317, DATA_ENTOMBED_SENTINELS, DATA_VASHNIK,    "The Essence of Venom" },
    { 3318, DATA_LOST_EXPLORERS,     DATA_SSZORAK,    "The Serpent Warren"  },
    { 3319, DATA_COILED_ALTAR,       DATA_ULATEK,     "The Tomb of Ula'tek" }
};

// The trash creatures of the raid's own spawns (creature rows of map 3004). A raid finder wing instance holds only the
// trash of its own wing's sections; bosses, friendly creatures, summons and encounter adds are never filtered.
static constexpr uint32 VenomousAbyssTrashEntries[] =
{
    261477, // Venomfang Juggernaut
    261479, // Venomfang Infuser
    261480, // Lurking Venomspitter
    261484, // Ravenous Hatchling
    261486, // Venomfang Tracker
    261487, // Thunderous Amazard
    261488, // Writhing Behemoth
    261489, // Venomous Skyfiend
    261490, // Venomfang Seer
    261491, // Noxiss Venomcrest
    261492, // Gorefang the Reaver
    261502, // Corrosive Venom
    261503, // Frightmaw
    261889, // Vigilant Protector
    261890, // Soulcoiler Revenant
    261892, // Soulcoiler Oracle
    261893, // Soulcoiler Defender
    263039, // Venomfang Assassin
    263594, // Venomweaver Vexhiss
    266447, // Insatiable Wind Serpent
    266538, // Shriekcoil
    268376, // Venomfang Acolyte
    268485, // Venomfang Venomcaller
    269071  // Hatchling of Vexhul
};

bool IsVenomousAbyssTrash(uint32 entry)
{
    return std::find(std::begin(VenomousAbyssTrashEntries), std::end(VenomousAbyssTrashEntries), entry) != std::end(VenomousAbyssTrashEntries);
}

// The raid finder wing whose sections a trash spawn point lies in (its LFGDungeons id), 0 for none:
// - 3316 The Soulcoilers: the entry corridor, The Soulcoil Well, the corridor past Gorefang the Reaver and the Pit of Fangs
//   (x below 740, within 100 yd of the y = 0 axis);
// - 3317 The Essence of Venom: the south wing (The Vile Crypt, The Venomducts, Halls of the Malignant, The Chamber of
//   Virulence), y below -100;
// - 3318 The Serpent Warren: the north wing (Crypt of the Soulcoilers, Mor'zahi's Tomb, The Serpent Warren, Altar of the
//   Six Winds), y above 100;
// - 3319 The Tomb of Ula'tek: the east line from the wing's entrance (x 802) to The Coiled Altar, x above 780.
// The Juggernauts between the Pit and the east line's entrance (x 756-765) belong to no wing: wing 4 enters east of them
// and wing 1 ends at The Twin Fangs.
uint32 RaidFinderWingOfTrashSpawn(float x, float y)
{
    if (y < -100.0f)
        return 3317;
    if (y > 100.0f)
        return 3318;
    if (x > 780.0f)
        return 3319;
    if (x < 740.0f)
        return 3316;
    return 0;
}

VenomousAbyssRaidFinderWing const* FindRaidFinderWing(uint32 lfgDungeonsId)
{
    for (VenomousAbyssRaidFinderWing const& wing : RaidFinderWings)
        if (wing.LfgDungeonsId == lfgDungeonsId)
            return &wing;
    return nullptr;
}

// The Venomfang Seers the Blood Sacrifice Altar calls come in at the two sides of the room before the Pit of Fangs door.
Position const BloodAltarSeerSpawns[] = { { 450.0f, 20.0f, 511.55f, 4.7f }, { 450.0f, -20.0f, 511.63f, 1.6f } };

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
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
            // Normal and Heroic are flex: the creature health rows hold the 10-player value, scaled by the players inside.
            SetGroupSizeHealthScaling(true);

            // A raid finder instance holds one wing: the LFGDungeons row the finder created it for (the teleport's
            // LfgDungeonsId, InstanceMap::GetLfgDungeonsId) names it. Normal, Heroic and Mythic are the whole route.
            if (map->IsLFR())
            {
                if (Optional<uint32> lfgDungeonsId = map->GetLfgDungeonsId())
                    _wing = FindRaidFinderWing(*lfgDungeonsId);
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: instance {} difficulty {} created for LFGDungeons {}: gate mode {}{}",
                    map->GetInstanceId(), uint32(map->GetDifficultyID()), map->GetLfgDungeonsId().value_or(0),
                    _wing ? "raid finder wing " : "raid finder, wing not known yet", _wing ? _wing->Name : "");
            }
            else
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: instance {} difficulty {} created: gate mode full route",
                    map->GetInstanceId(), uint32(map->GetDifficultyID()));
        }

        // The raid finder wing of an instance the finder did not name (a member entered without the finder's
        // teleport) is the wing of the entering player's finder group.
        void LearnWingFromGroup(Player* player)
        {
            if (_wing || !instance->IsLFR() || !player)
                return;
            Group* group = player->GetGroup();
            if (!group || !group->isLFGGroup())
                return;
            uint32 const dungeonId = sLFGMgr->GetDungeon(group->GetGUID());
            _wing = FindRaidFinderWing(dungeonId);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: instance {} learns its raid finder wing from {}'s group: LFGDungeons {} -> {}",
                instance->GetInstanceId(), player->GetName(), dungeonId, _wing ? _wing->Name : "no wing of this raid");
            if (_wing)
            {
                RefreshAllGates();
                UpdateEntranceDoor();
                std::vector<Creature*> removed;
                for (auto const& [spawnId, creature] : instance->GetCreatureBySpawnIdStore())
                    if (!KeepsTrash(creature))
                        removed.push_back(creature);
                for (Creature* creature : removed)
                    RemoveOtherWingTrash(creature);
            }
        }

        // Whether this instance keeps a creature: every creature outside a raid finder wing instance, and inside one
        // everything but the trash spawns of the other wings' sections.
        bool KeepsTrash(Creature const* creature) const
        {
            if (!_wing || !creature->GetSpawnId() || !IsVenomousAbyssTrash(creature->GetEntry()))
                return true;
            CreatureData const* data = creature->GetCreatureData();
            if (!data)
                return true;
            return RaidFinderWingOfTrashSpawn(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY()) == _wing->LfgDungeonsId;
        }

        void RemoveOtherWingTrash(Creature* creature)
        {
            CreatureData const* data = creature->GetCreatureData();
            uint32 const owner = data ? RaidFinderWingOfTrashSpawn(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY()) : 0;
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: trash {} ({}) spawn {} at ({:.0f}, {:.0f}) in instance {}: despawned, "
                "it stands in {} and this instance is raid finder wing {}", creature->GetName(), creature->GetEntry(), creature->GetSpawnId(),
                creature->GetHomePosition().GetPositionX(), creature->GetHomePosition().GetPositionY(), instance->GetInstanceId(),
                owner ? Trinity::StringFormat("raid finder wing {}", owner) : std::string("no raid finder wing"), _wing ? _wing->LfgDungeonsId : 0);
            RemoveTrash(creature);
        }

        // The creature stays despawned: the respawn timer is a week, longer than any instance.
        static void RemoveTrash(Creature* creature)
        {
            creature->m_Events.AddEventAtOffset([creature]() { creature->DespawnOrUnsummon(0ms, Seconds(7 * DAY)); }, 100ms);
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

            if (state == DONE && id == DATA_NEKZALI && _wing && _wing->LfgDungeonsId == RaidFinderSoulcoilers)
                _killLineTimer = 1000;
            if (state == DONE)
            {
                RefreshAllGates();
                AnnounceWingProgress(id);
            }

            if (id == DATA_LOST_EXPLORERS)
            {
                UpdateTombBridges();
                // After a wipe the explorers killed in the attempt return a minute later.
                _explorersRespawnTimer = state == FAIL ? 60000 : 0;
                if (state == IN_PROGRESS)
                    PlaceExplorersAdds();
                else
                    RemoveExplorersAdds();
            }
            return true;
        }

        // Normal, Heroic and Mythic: Nek'zali opens the two branches (Entombed Sentinels -> Vashnik, The Lost Explorers ->
        // Sszorak) and The Coiled Altar; The Twin Fangs waits for the four branch bosses, Ula'tek for The Coiled Altar.
        // Raid finder: only the instance's wing is engageable, its second boss waits for its first. The check never
        // looks at the player, so a GM account skipping the required bosses meets it too.
        bool CheckRequiredBosses(uint32 bossId, Player const* /*player*/ = nullptr) const override
        {
            return RequirementsMet(bossId);
        }

        Optional<uint32> GetBossIdOfCreatureEntry(uint32 entry) const override
        {
            for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
                if (boss.Entry == entry)
                    return boss.BossId;
            // The second Vashnik the Malignant creature (the one the raid guides name) is Vashnik's encounter too.
            if (entry == NPC_VASHNIK_GUIDE)
                return DATA_VASHNIK;
            // The friendly Mor'zahi standing at the explorers' camp (the one the raid guides name) is The Lost Explorers.
            if (entry == NPC_MORZAHI_GUIDE)
                return DATA_LOST_EXPLORERS;
            return {};
        }

        bool RequirementsMet(uint32 bossId) const
        {
            if (_wing)
            {
                if (bossId == _wing->FirstBossId)
                    return true;
                if (bossId == _wing->SecondBossId)
                    return GetBossState(_wing->FirstBossId) == DONE;
                return false;
            }

            switch (bossId)
            {
                case DATA_ENTOMBED_SENTINELS:
                case DATA_LOST_EXPLORERS:
                case DATA_COILED_ALTAR:
                    return GetBossState(DATA_NEKZALI) == DONE;
                case DATA_VASHNIK:
                    return GetBossState(DATA_ENTOMBED_SENTINELS) == DONE;
                case DATA_SSZORAK:
                    return GetBossState(DATA_LOST_EXPLORERS) == DONE;
                case DATA_TWIN_FANGS:
                    return GetBossState(DATA_ENTOMBED_SENTINELS) == DONE && GetBossState(DATA_VASHNIK) == DONE
                        && GetBossState(DATA_LOST_EXPLORERS) == DONE && GetBossState(DATA_SSZORAK) == DONE;
                case DATA_ULATEK:
                    return GetBossState(DATA_COILED_ALTAR) == DONE;
                default:
                    return true;
            }
        }

        // Whether the gate can hold this encounter: every encounter of a raid finder wing instance, every encounter
        // after Nek'zali on the full route.
        bool Gateable(uint32 bossId) const
        {
            return _wing || bossId != DATA_NEKZALI;
        }

        std::string MissingRequirements(uint32 bossId) const
        {
            std::string missing;
            if (_wing)
            {
                if (bossId == _wing->SecondBossId && GetBossState(_wing->FirstBossId) != DONE)
                    missing = Trinity::StringFormat("encounter {} ({})", _wing->FirstBossId, GetBossStateName(GetBossState(_wing->FirstBossId)));
                else if (bossId != _wing->FirstBossId && bossId != _wing->SecondBossId)
                    missing = Trinity::StringFormat("not in raid finder wing {}", _wing->Name);
                return missing;
            }
            auto add = [&](uint32 required, char const* name)
            {
                if (GetBossState(required) != DONE)
                    missing += Trinity::StringFormat("{}{} ({})", missing.empty() ? "" : ", ", name, GetBossStateName(GetBossState(required)));
            };
            switch (bossId)
            {
                case DATA_ENTOMBED_SENTINELS:
                case DATA_LOST_EXPLORERS:
                case DATA_COILED_ALTAR:
                    add(DATA_NEKZALI, "Nek'zali");
                    break;
                case DATA_VASHNIK:
                    add(DATA_ENTOMBED_SENTINELS, "Entombed Sentinels");
                    break;
                case DATA_SSZORAK:
                    add(DATA_LOST_EXPLORERS, "The Lost Explorers");
                    break;
                case DATA_TWIN_FANGS:
                    add(DATA_ENTOMBED_SENTINELS, "Entombed Sentinels");
                    add(DATA_VASHNIK, "Vashnik");
                    add(DATA_LOST_EXPLORERS, "The Lost Explorers");
                    add(DATA_SSZORAK, "Sszorak");
                    break;
                case DATA_ULATEK:
                    add(DATA_COILED_ALTAR, "The Coiled Altar");
                    break;
                default:
                    break;
            }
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
                if (!Gateable(boss.BossId))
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
            if (creature->GetEntry() == NPC_BLOOD_SACRIFICE_ALTAR)
            {
                _altar = creature->GetGUID();
                UpdateAltar();
            }
            else if (creature->GetEntry() == NPC_WAYSTONE)
                _waystone = creature->GetGUID();
            if (!KeepsTrash(creature))
                RemoveOtherWingTrash(creature);
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);
            if (go->GetEntry() == GO_SOULCOILERS_ENTRANCE_DOOR)
            {
                _entranceDoor = go->GetGUID();
                UpdateEntranceDoor();
                return;
            }
            if (go->GetEntry() == GO_PIT_OF_FANGS_DOOR)
            {
                _pitDoor = go->GetGUID();
                UpdatePitDoor();
                return;
            }
            if (go->GetEntry() != GO_TOMB_BRIDGE && go->GetEntry() != GO_TOMB_BRIDGE_WEST)
                return;
            _tombBridges.push_back(go->GetGUID());
            UpdateTombBridge(go);
        }

        void OnGameObjectRemove(GameObject* go) override
        {
            InstanceScript::OnGameObjectRemove(go);
            std::erase(_tombBridges, go->GetGUID());
            if (go->GetGUID() == _entranceDoor)
                _entranceDoor.Clear();
            if (go->GetGUID() == _pitDoor)
                _pitDoor.Clear();
        }

        // The Blood Sacrifice Altar before the door to the Pit of Fangs. Each player who clicks it channels Sacrifice
        // (60 s, a bleed every second); every tick of every channel fills the Blood Sacrificed bar (world state 31579,
        // 0-100) by SacrificePerTick hundredths of a point: twenty channels fill it in about 33 s. Players near the
        // altar carry the aura that shows the bar while it fills. A quarter of the way the altar calls two Venomfang
        // Seers to the channellers; at 100 the bar goes, the channels end and the door opens four seconds later.
        bool BloodBarFull() const { return _bloodSacrificed >= BloodSacrificedMax; }

        uint32 BloodBarValue() const { return std::min<uint32>(_bloodSacrificed, BloodSacrificedMax) / 100; }

        void UpdateAltar()
        {
            Creature* altar = _altar.IsEmpty() ? nullptr : instance->GetCreature(_altar);
            if (altar && BloodBarFull() && altar->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                altar->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        }

        void BloodSacrificeTick()
        {
            if (BloodBarFull() || _pitDoorOpen != 0)
                return;
            uint32 const before = BloodBarValue();
            _bloodSacrificed = std::min<uint32>(_bloodSacrificed + SacrificePerTick, BloodSacrificedMax);
            uint32 const after = BloodBarValue();
            if (!_sacrificeStartMs)
            {
                _sacrificeStartMs = GameTime::GetGameTimeMS();
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Blood Sacrifice Altar: the first Sacrifice tick in instance {}",
                    instance->GetInstanceId());
            }
            if (after == before)
                return;
            instance->SetWorldStateValue(WORLD_STATE_BLOOD_SACRIFICED, int32(after), false);
            if (after / 10 != before / 10 || after == 100)
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Blood Sacrificed {} (world state {}) in instance {}, {} channelling, {:.1f} s after the first tick",
                    after, uint32(WORLD_STATE_BLOOD_SACRIFICED), instance->GetInstanceId(), CountChannellers(),
                    (GameTime::GetGameTimeMS() - _sacrificeStartMs) / 1000.0);
            if (!_seersCalled && after >= SeersCallValue)
                CallSeers();
            if (!BloodBarFull())
                return;
            UpdateAltar();
            for (MapReference const& ref : instance->GetPlayers())
                if (Player* player = ref.GetSource())
                {
                    if (player->HasAura(SPELL_SACRIFICE))
                        player->InterruptSpell(CURRENT_CHANNELED_SPELL);
                    player->RemoveAurasDueToSpell(SPELL_SACRIFICE_WIDGET);
                }
            _pitDoorTimer = PitDoorDelayMs;
        }

        uint32 CountChannellers() const
        {
            uint32 count = 0;
            for (MapReference const& ref : instance->GetPlayers())
                if (Player const* player = ref.GetSource())
                    if (player->HasAura(SPELL_SACRIFICE))
                        ++count;
            return count;
        }

        // The Seers come from the Pit of Fangs side of the room and each attacks a channelling player.
        void CallSeers()
        {
            _seersCalled = true;
            Creature* altar = _altar.IsEmpty() ? nullptr : instance->GetCreature(_altar);
            if (!altar)
                return;
            std::vector<Player*> channellers;
            for (MapReference const& ref : instance->GetPlayers())
                if (Player* player = ref.GetSource())
                    if (player->IsAlive() && player->HasAura(SPELL_SACRIFICE))
                        channellers.push_back(player);
            for (Position const& from : BloodAltarSeerSpawns)
            {
                Creature* seer = altar->SummonCreature(NPC_VENOMFANG_SEER, from, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60s);
                if (!seer)
                    continue;
                Player* victim = channellers.empty() ? nullptr : channellers[urand(0, uint32(channellers.size()) - 1)];
                if (victim && seer->IsAIEnabled())
                    seer->AI()->AttackStart(victim);
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Blood Sacrifice Altar calls {} ({}) at ({:.1f}, {:.1f}) on {}",
                    seer->GetName(), seer->GetEntry(), from.GetPositionX(), from.GetPositionY(), victim ? victim->GetName() : std::string("nobody"));
            }
        }

        // Every second: the players within BloodWidgetRangeYd of the altar see the bar while it fills.
        void UpdateBloodWidget(uint32 diff)
        {
            _widgetTimer += diff;
            if (_widgetTimer < 1000)
                return;
            _widgetTimer = 0;
            Creature* altar = _altar.IsEmpty() ? nullptr : instance->GetCreature(_altar);
            bool const shown = altar && !BloodBarFull() && _pitDoorOpen == 0;
            for (MapReference const& ref : instance->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!player)
                    continue;
                bool const near = shown && player->IsAlive() && player->IsWithinDist(altar, BloodWidgetRangeYd);
                if (near && !player->HasAura(SPELL_SACRIFICE_WIDGET))
                    player->CastSpell(player, SPELL_SACRIFICE_WIDGET, true);
                else if (!near && player->HasAura(SPELL_SACRIFICE_WIDGET))
                    player->RemoveAurasDueToSpell(SPELL_SACRIFICE_WIDGET);
            }
        }

        // A raid finder instance of another wing does not pass this door: it stands open there.
        bool PitDoorOpens() const
        {
            return _pitDoorOpen != 0 || (_wing && _wing->LfgDungeonsId != 3316);
        }

        void UpdatePitDoor()
        {
            GameObject* go = _pitDoor.IsEmpty() ? nullptr : instance->GetGameObject(_pitDoor);
            if (!go)
                return;
            bool const open = PitDoorOpens();
            GOState const goState = open ? GO_STATE_ACTIVE : GO_STATE_READY;
            if (go->GetGoState() == goState)
                return;
            go->SetGoState(goState);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) at ({:.1f}, {:.1f}) in instance {} {} (Blood Sacrificed {})", go->GetName(),
                go->GetEntry(), go->GetPositionX(), go->GetPositionY(), instance->GetInstanceId(), open ? "opens" : "is shut", BloodBarValue());
        }

        void OpenPitDoor()
        {
            _pitDoorOpen = 1;
            UpdatePitDoor();
            UpdateCheckpoint();
        }

        // A released player comes back at the Waystone inside the door once the door is open, else at the entrance.
        void UpdateCheckpoint()
        {
            if (_pitDoorOpen == 0 || GetEntranceLocation() == SAFE_LOC_PIT_WAYSTONE)
                return;
            SetEntranceLocation(SAFE_LOC_PIT_WAYSTONE);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: checkpoint is now world_safe_locs {} (the Waystone inside the Pit of Fangs door) in instance {}",
                SAFE_LOC_PIT_WAYSTONE, instance->GetInstanceId());
        }

        Optional<uint32> ComputeEntranceLocationForCompletedEncounters(uint32 /*completedEncountersMask*/) const override
        {
            if (_pitDoorOpen != 0)
                return SAFE_LOC_PIT_WAYSTONE;
            return {};
        }

        // A player who steps through the open door onto the landing at the head of the stair (past the passage's east end,
        // where the Waystone stands) discovers it.
        static bool PastPitDoor(Player const* player)
        {
            return player->GetPositionX() > PitPassageEastX && player->GetPositionX() < PitLandingEndX
                && std::abs(player->GetPositionY()) < PitLandingHalfWidth && player->GetPositionZ() > PitLandingMinZ;
        }

        void UpdateWaystoneDiscovery()
        {
            if (_pitDoorOpen == 0)
                return;
            for (MapReference const& ref : instance->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!player || !player->IsAlive() || _waystoneDiscovered.contains(player->GetGUID()) || !PastPitDoor(player))
                    continue;
                _waystoneDiscovered.insert(player->GetGUID());
                player->CastSpell(player, SPELL_WAYSTONE, true);
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} discovers the Waystone inside the Pit of Fangs door in instance {}",
                    player->GetName(), instance->GetInstanceId());
            }
        }

        // The Venomfang Juggernauts of the first trash pack: the ones spawned in the entry corridor, before the arch.
        static bool IsEntrancePackJuggernaut(Creature const* creature)
        {
            if (creature->GetEntry() != NPC_VENOMFANG_JUGGERNAUT || !creature->GetSpawnId())
                return false;
            CreatureData const* data = creature->GetCreatureData();
            return data && data->spawnPoint.GetPositionX() < EntranceArchX;
        }

        // The entrance arch opens when the pack before it is dead. A raid finder instance of another wing holds no such
        // pack (its trash is removed), so its arch stands open.
        bool EntranceDoorOpens() const
        {
            return _entranceDoorOpen != 0 || (_wing && _wing->LfgDungeonsId != RaidFinderSoulcoilers);
        }

        void UpdateEntranceDoor()
        {
            GameObject* go = _entranceDoor.IsEmpty() ? nullptr : instance->GetGameObject(_entranceDoor);
            if (!go)
                return;
            bool const open = EntranceDoorOpens();
            GOState const goState = open ? GO_STATE_ACTIVE : GO_STATE_READY;
            if (go->GetGoState() == goState)
                return;
            go->SetGoState(goState);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) at ({:.1f}, {:.1f}) in instance {} {}", go->GetName(), go->GetEntry(),
                go->GetPositionX(), go->GetPositionY(), instance->GetInstanceId(), open ? "opens" : "is shut");
        }

        void OnUnitDeath(Unit* unit) override
        {
            Creature* creature = unit->ToCreature();
            if (!creature || _entranceDoorOpen != 0 || !IsEntrancePackJuggernaut(creature))
                return;
            uint32 alive = 0;
            for (auto const& [spawnId, other] : instance->GetCreatureBySpawnIdStore())
                if (other != creature && other->IsAlive() && IsEntrancePackJuggernaut(other))
                    ++alive;
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) spawn {} of the entrance pack died in instance {}, {} of the pack alive",
                creature->GetName(), creature->GetEntry(), creature->GetSpawnId(), instance->GetInstanceId(), alive);
            if (alive)
                return;
            _entranceDoorOpen = 1;
            UpdateEntranceDoor();
            // The raid passes the arch into the Soulcoil Well: Zul'jarra and Orweyna answer.
            if (_wing && _wing->LfgDungeonsId == RaidFinderSoulcoilers)
                _wellLineTimer = 2000;
        }

        // A bridge is extended and walkable in GO_STATE_READY (its collision is on) and withdrawn in GO_STATE_ACTIVE.
        void UpdateTombBridge(GameObject* go)
        {
            EncounterState const state = GetBossState(DATA_LOST_EXPLORERS);
            bool const extended = go->GetEntry() == GO_TOMB_BRIDGE_WEST ? state == DONE : state != IN_PROGRESS;
            GOState const goState = extended ? GO_STATE_READY : GO_STATE_ACTIVE;
            if (go->GetGoState() == goState)
                return;
            go->SetGoState(goState);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) at ({:.1f}, {:.1f}) {} (The Lost Explorers {})",
                go->GetName(), go->GetEntry(), go->GetPositionX(), go->GetPositionY(), extended ? "extends" : "withdraws",
                GetBossStateName(state));
        }

        void RespawnDeadExplorers()
        {
            if (GetBossState(DATA_LOST_EXPLORERS) == DONE || GetBossState(DATA_LOST_EXPLORERS) == IN_PROGRESS)
                return;
            for (uint32 slot : { DATA_CREATURE_NAMA, DATA_CREATURE_IKU, DATA_CREATURE_GEBBO })
            {
                Creature* explorer = GetCreature(slot);
                if (!explorer || explorer->IsAlive())
                    continue;
                explorer->Respawn(true);
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) respawns after the wipe", explorer->GetName(), explorer->GetEntry());
            }
        }

        void UpdateTombBridges()
        {
            for (ObjectGuid const& guid : _tombBridges)
                if (GameObject* go = instance->GetGameObject(guid))
                    UpdateTombBridge(go);
        }

        void AfterDataLoad() override
        {
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: saved lock loaded, bosses {}, entrance arch {}",
                GetSaveStateSummary(), _entranceDoorOpen != 0 ? "open" : "shut");
            for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
                if (Creature* creature = GetCreature(boss.Slot))
                    ApplyGate(creature, true);
            UpdateEntranceDoor();
            instance->SetWorldStateValue(WORLD_STATE_BLOOD_SACRIFICED, int32(BloodBarValue()), false);
            UpdateAltar();
            UpdatePitDoor();
            UpdateCheckpoint();
        }

        std::string GetSaveStateSummary() const
        {
            std::string summary;
            for (uint32 i = 0; i < EncounterCount; ++i)
                summary += Trinity::StringFormat("{}{}={}", i ? " " : "", i, GetBossStateName(GetBossState(i)));
            return summary;
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_REFRESH_GATE)
                RefreshAllGates();
            else if (type == DATA_BLOOD_SACRIFICE_TICK && data == NPC_BLOOD_SACRIFICE_ALTAR)
                BloodSacrificeTick();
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

        void OnPlayerEnter(Player* player) override
        {
            LearnWingFromGroup(player);
            if (_greeted)
                return;
            _greeted = true;
            if (_wing && _wing->LfgDungeonsId == RaidFinderSoulcoilers)
                PlayConversation(player, CONVERSATION_ENTRY, 93994);
        }

        void PlayConversation(Unit* source, uint32 conversationId, uint32 firstLineId)
        {
            if (source)
                PlayVenomousAbyssConversation(source, conversationId, firstLineId);
        }

        void AnnounceWingProgress(uint32 id)
        {
            if (_wing)
                return;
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

        // A wipe: an engaged boss with no living player within WipeCheckRangeYd for WipeCheckGraceMs evades. Players
        // that died and released come back alive at the instance entrance and stay on the threat list, so a raid boss
        // (which does not evade for an unreachable target) would otherwise stay engaged with nobody fighting it.
        void CheckWipes(uint32 diff)
        {
            _wipeCheckTimer += diff;
            if (_wipeCheckTimer < 1000)
                return;
            uint32 const elapsed = _wipeCheckTimer;
            _wipeCheckTimer = 0;

            for (uint32 bossId = 0; bossId < EncounterCount; ++bossId)
            {
                if (GetBossState(bossId) != IN_PROGRESS)
                {
                    _wipeMs[bossId] = 0;
                    continue;
                }
                Creature* engaged = nullptr;
                bool fought = false;
                for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
                {
                    if (boss.BossId != bossId)
                        continue;
                    Creature* creature = GetCreature(boss.Slot);
                    if (!creature || !creature->IsAlive() || !creature->IsEngaged())
                        continue;
                    engaged = creature;
                    for (MapReference const& ref : instance->GetPlayers())
                        if (Player const* player = ref.GetSource())
                            if (player->IsAlive() && !player->IsGameMaster() && player->IsWithinDist(creature, WipeCheckRangeYd))
                                fought = true;
                }
                if (!engaged || fought)
                {
                    _wipeMs[bossId] = 0;
                    continue;
                }
                _wipeMs[bossId] += elapsed;
                if (_wipeMs[bossId] < WipeCheckGraceMs)
                    continue;
                _wipeMs[bossId] = 0;
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: encounter {} wipe: no living player within {:.0f} yd of {} ({}) for {} s, it evades",
                    bossId, WipeCheckRangeYd, engaged->GetName(), engaged->GetEntry(), WipeCheckGraceMs / 1000);
                if (engaged->IsAIEnabled())
                    engaged->AI()->EnterEvadeMode(EvadeReason::NoHostiles);
            }
        }

        // The Soulcoilers wing's speech: the Soulcoil Well line after the arch opens, Zul'jarra after Nek'zali's kill and
        // Orweyna and Zul'jarra at the Pit of Fangs.
        void UpdateWingSpeech(uint32 diff)
        {
            if (!_wing || _wing->LfgDungeonsId != RaidFinderSoulcoilers)
                return;
            Creature* zuljarra = GetCreature(DATA_CREATURE_ZULJARRA);
            if (_wellLineTimer)
            {
                _wellLineTimer = _wellLineTimer > diff ? _wellLineTimer - diff : 0;
                if (!_wellLineTimer && zuljarra)
                    PlayConversation(zuljarra, CONVERSATION_SOULCOIL_WELL, 94001);
            }
            if (_killLineTimer)
            {
                _killLineTimer = _killLineTimer > diff ? _killLineTimer - diff : 0;
                if (!_killLineTimer && zuljarra)
                    PlayConversation(zuljarra, CONVERSATION_ZULJARRA_KILL, 94003);
            }
            _pitCheckMs += diff;
            if (_pitSpoken || _pitCheckMs < 1000 || GetBossState(DATA_NEKZALI) != DONE)
                return;
            _pitCheckMs = 0;
            for (MapReference const& ref : instance->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (player && player->IsAlive() && player->GetPositionX() >= PitOfFangsEntryX)
                {
                    _pitSpoken = true;
                    PlayConversation(player, CONVERSATION_PIT_OF_FANGS, 97054);
                    break;
                }
            }
        }

        void Update(uint32 diff) override
        {
            CheckWipes(diff);
            UpdateBloodWidget(diff);
            UpdateWaystoneDiscovery();

            if (_pitDoorTimer)
            {
                if (_pitDoorTimer > diff)
                    _pitDoorTimer -= diff;
                else
                {
                    _pitDoorTimer = 0;
                    OpenPitDoor();
                }
            }

            if (_explorersRespawnTimer)
            {
                if (_explorersRespawnTimer > diff)
                    _explorersRespawnTimer -= diff;
                else
                {
                    _explorersRespawnTimer = 0;
                    RespawnDeadExplorers();
                }
            }

            UpdateWingSpeech(diff);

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
        std::vector<ObjectGuid> _tombBridges;
        uint32 _explorersRespawnTimer = 0;
        uint32 _wipeCheckTimer = 0;
        std::array<uint32, EncounterCount> _wipeMs = { };
        static constexpr float WipeCheckRangeYd = 100.0f;
        static constexpr uint32 WipeCheckGraceMs = 10000;
        bool _greeted = false;
        uint32 _wellLineTimer = 0;
        uint32 _killLineTimer = 0;
        uint32 _pitCheckMs = 0;
        bool _pitSpoken = false;
        uint32 _secondLineTimer = 0;
        VenomousAbyssRaidFinderWing const* _wing = nullptr;
        ObjectGuid _entranceDoor;
        PersistentInstanceScriptValue<uint32> _entranceDoorOpen{ *this, "EntranceDoorOpen", 0 };
        static constexpr float EntranceArchX = 100.0f;
        ObjectGuid _pitDoor;
        ObjectGuid _altar;
        ObjectGuid _waystone;
        PersistentInstanceScriptValue<uint32> _bloodSacrificed{ *this, "BloodSacrificed", 0 }; // hundredths of a point
        PersistentInstanceScriptValue<uint32> _pitDoorOpen{ *this, "PitOfFangsDoorOpen", 0 };
        uint32 _pitDoorTimer = 0;
        uint32 _widgetTimer = 0;
        uint32 _sacrificeStartMs = 0;
        bool _seersCalled = false;
        std::set<ObjectGuid> _waystoneDiscovered;
        static constexpr uint32 BloodSacrificedMax = 10000;
        static constexpr uint32 SacrificePerTick = 15;
        static constexpr uint32 SeersCallValue = 25;
        static constexpr uint32 PitDoorDelayMs = 4000;
        static constexpr float BloodWidgetRangeYd = 40.0f;
        static constexpr float PitPassageEastX = 470.0f;
        static constexpr float PitLandingEndX = 495.0f;
        static constexpr float PitLandingHalfWidth = 25.0f;
        static constexpr float PitLandingMinZ = 495.0f;
        static constexpr uint32 SAFE_LOC_PIT_WAYSTONE = 918230;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_the_venomous_abyss_InstanceMapScript(map);
    }
};

// 1296697 - Sacrifice: each tick of the channel's bleed fills the Blood Sacrificed bar of the instance.
class spell_venomous_abyss_sacrifice : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (InstanceScript* instance = GetTarget()->GetInstanceScript())
            instance->SetData(DATA_BLOOD_SACRIFICE_TICK, NPC_BLOOD_SACRIFICE_ALTAR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_venomous_abyss_sacrifice::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

void AddSC_instance_the_venomous_abyss()
{
    new instance_the_venomous_abyss();
    RegisterSpellScript(spell_venomous_abyss_sacrifice);
}
