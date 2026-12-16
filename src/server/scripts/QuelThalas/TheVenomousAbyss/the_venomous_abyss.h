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

#ifndef DEF_THE_VENOMOUS_ABYSS_H_
#define DEF_THE_VENOMOUS_ABYSS_H_

#include "Conversation.h"
#include "CreatureAIImpl.h"
#include "GameTime.h"
#include "Log.h"
#include "Unit.h"

#define VAScriptName "instance_the_venomous_abyss"
#define VADataHeader "TheVenomousAbyss"

uint32 const EncounterCount = 8;

// Boss ids are the encounters in journal order (JournalEncounter 2888, 2874, 2894, 2882, 2871, 2887, 2883, 2895).
enum TheVenomousAbyssDataTypes
{
    DATA_NEKZALI           = 0, // DungeonEncounter 3470
    DATA_ENTOMBED_SENTINELS = 1, // 3445
    DATA_LOST_EXPLORERS    = 2, // 3497
    DATA_VASHNIK           = 3, // 3455
    DATA_SSZORAK           = 4, // 3420
    DATA_TWIN_FANGS        = 5, // 3421
    DATA_COILED_ALTAR      = 6, // 3429
    DATA_ULATEK            = 7, // 3492

    // Creature slots (InstanceScript::GetCreature): one per boss creature, apart from the encounter ids.
    DATA_CREATURE_NEKZALI = 20,
    DATA_CREATURE_BLOOD_OF_ULATEK,
    DATA_CREATURE_BREATH_OF_ULATEK,
    DATA_CREATURE_NAMA,
    DATA_CREATURE_IKU,
    DATA_CREATURE_GEBBO,
    DATA_CREATURE_VASHNIK,
    DATA_CREATURE_SSZORAK,
    DATA_CREATURE_ITHRAZ,
    DATA_CREATURE_VEXHUL,
    DATA_CREATURE_ZULJAN,
    DATA_CREATURE_MALACRASS,
    DATA_CREATURE_ULATEK,
    DATA_CREATURE_GORE_RATTLE,
    DATA_CREATURE_ZULJARRA,

    // InstanceScript::GetData(DATA_ENCOUNTER_ELAPSED + boss id): milliseconds since that encounter went IN_PROGRESS.
    DATA_ENCOUNTER_ELAPSED = 60,

    // InstanceScript::GetData(DATA_ENCOUNTER_GATED + boss id): 1 while the encounter's requirements are not met.
    DATA_ENCOUNTER_GATED = 70,

    // InstanceScript::SetData: a boss that evaded or came home asks for its gate flags to be applied again.
    DATA_REFRESH_GATE = 80,
    // InstanceScript::SetData: one tick of a player's Sacrifice channel at the Blood Sacrifice Altar (the value is the
    // altar creature's entry).
    DATA_BLOOD_SACRIFICE_TICK = 81
};

enum TheVenomousAbyssCreatureIds
{
    BOSS_NEKZALI           = 259927,
    BOSS_BLOOD_OF_ULATEK   = 258558,
    BOSS_BREATH_OF_ULATEK  = 258557,
    BOSS_FIRST_MATE_NAMA   = 261835,
    BOSS_SCROLLSAGE_IKU    = 261843,
    BOSS_TRADER_GEBBO      = 261848,
    BOSS_VASHNIK           = 259181,
    NPC_VASHNIK_GUIDE      = 266403, // Vashnik the Malignant, a second creature of the same name
    BOSS_SSZORAK           = 257347,
    BOSS_ITHRAZ            = 257368,
    BOSS_VEXHUL            = 257361,
    BOSS_ZULJAN            = 257911,
    BOSS_HEX_LORD_MALACRASS = 259854,
    BOSS_ULATEK            = 268956,
    BOSS_GORE_RATTLE       = 259555, // Ula'tek's tail: the second creature of DungeonEncounter 3492
    NPC_ZULJARRA           = 259319, // portal hall: announces the wing gates
    NPC_VENOMFANG_JUGGERNAUT = 261477, // the first trash pack stands before the entrance arch
    NPC_VENOMFANG_SEER     = 261490,
    NPC_BLOOD_SACRIFICE_ALTAR = 266208, // before the door to the Pit of Fangs (UiWidget set 2135)
    NPC_WAYSTONE           = 247012,

    NPC_RESTLESS_AMANI     = 261509, // Nek'zali: summoned by 1290322
    NPC_PROFANED_SARCOPHAGUS = 261542, // Nek'zali: the sarcophagi a Restless Amani rises from
    NPC_ECHO_OF_JAWAE      = 263050, // Nek'zali: summoned by 1289902
    NPC_LATENT_CULTIST     = 261908, // Nek'zali: the spirit that rises where Essence Rend ends (1289985)
    NPC_ESSENCE_REND_LINK  = 22517,  // Nek'zali: World Trigger (Large AOI), the caster of one Essence Rend link (1287427)
    NPC_VENOM_COAGULATION  = 260766, // Entombed Sentinels: Venom Coagulation 1284251

    // The Lost Explorers: Mor'zahi, Hoji and the Creepy Statues are placed by the encounter at the pull; the Bouncy
    // Mushrooms (Mushroom Toss 1292147) and the Useless Junk (Throw Junk 1291935, 1306127) land where Trader Gebbo throws.
    NPC_MORZAHI            = 261584,
    NPC_MORZAHI_GUIDE      = 267077, // Mor'zahi, the friendly creature at the explorers' camp the raid guides name
    NPC_HOJI               = 262030,
    NPC_CREEPY_STATUE      = 264706,
    NPC_BOUNCY_MUSHROOM    = 268045,
    NPC_USELESS_JUNK       = 270001,
    NPC_USELESS_JUNK_FISH  = 270069,

    // Vashnik the Malignant: the venom Imbibe draws from the Fountains of Ula'tek.
    NPC_CLOTTING_VENOM     = 259408,
    NPC_CLOTTING_VENOM_LARGE = 261679,
    NPC_BURNING_VENOM      = 260905,

    // The Twin Fangs: the progeny Venomous Emergence calls from the sea.
    NPC_SPAWN_OF_VEXHUL    = 264023,

    // The Coiled Altar: Axegrinder (Zul'jan's Axegrinder 1283832) and Manifestation of Dread (Malacrass's Dreadmarch).
    NPC_AXEGRINDER         = 260474,
    NPC_MANIFESTATION_OF_DREAD = 261218,
    // The Coalesced Venom globules Toxic Deluge leaves, and the fragments of Malacrass Soulbinding tears from Zul'jan.
    NPC_COALESCED_VENOM    = 264005,
    NPC_SOUL_FRAGMENT      = 261763,

    // Ula'tek: Spectral Coils (Gore Rattle), the Doomscale Egg of Rage of the Shackled, its Doomscale Wardens, the
    // Blightscale Clutches of Call of the Serpent, the Blightscale Viper a Clutch hatches and the Weakened Doomscale.
    NPC_SPECTRAL_COIL      = 267679,
    NPC_DOOMSCALE_EGG      = 268164,
    NPC_DOOMSCALE_WARDEN   = 264045,
    NPC_BLIGHTSCALE_CLUTCH = 263535,
    NPC_BLIGHTSCALE_VIPER  = 261915,
    NPC_WEAKENED_DOOMSCALE = 269200
};

// The Lost Explorers' platform is reached over stone bridges across the raid WMO's holes. The east bridge (from the
// entrance hall) and the north one (from Mor'zahi's Tomb) withdraw while the explorers are fought and extend again on a
// kill or a wipe; the west bridge (on toward Sszorak) extends once the encounter is done.
enum VenomousAbyssGameObjects
{
    GO_TOMB_BRIDGE         = 99138501, // east and north
    GO_TOMB_BRIDGE_WEST    = 99138503,
    // The north gate of The Soulcoil Well stays shut until Nek'zali is defeated. The entrance arch beyond the entry
    // corridor stays shut until both Venomfang Juggernauts in front of it are dead.
    GO_SOULCOIL_WELL_NORTH_GATE = 99138505,
    GO_SOULCOILERS_ENTRANCE_DOOR = 99138506,
    // The door at the head of the stair down to the Pit of Fangs opens when the Blood Sacrificed bar is full.
    GO_PIT_OF_FANGS_DOOR = 99138507
};

enum VenomousAbyssBloodAltar
{
    WORLD_STATE_BLOOD_SACRIFICED = 31579, // UiWidget 8093 "Blood Sacrificed", 0-100
    SPELL_SACRIFICE              = 1296697, // the channel a player starts by clicking the altar
    SPELL_SACRIFICE_WIDGET       = 1296708, // shows UiWidget 8093
    SPELL_WAYSTONE               = 1228297  // "you will now revive at the most recently discovered Waystone"
};

// InstanceScript actions sent to the encounter adds the instance places.
enum TheVenomousAbyssActions : int32
{
    ACTION_ENCOUNTER_START = 1,
    ACTION_EMPOWER         = 2,
    ACTION_STAGE_TWO       = 3, // The Coiled Altar: Malacrass wakes when Zul'jan falls; Ula'tek: Gore Rattle sinks
    ACTION_INTERMISSION    = 4, // The Coiled Altar: Zul'jan joins Malacrass's Soulbinding; Ula'tek: the Intermission's Spectral Coils
    ACTION_STAGE_THREE     = 5, // The Coiled Altar: both bosses rise again
    ACTION_RUPTURE         = 6  // The Coiled Altar: a Coalesced Venom bursts (Venom Rupture)
};

// A boss creature, its slot and the encounter it belongs to: an encounter with several creatures completes when all die.
struct VenomousAbyssBoss
{
    uint32 Entry;
    uint32 Slot;
    uint32 BossId;
};

constexpr VenomousAbyssBoss VenomousAbyssBosses[] =
{
    { BOSS_NEKZALI,            DATA_CREATURE_NEKZALI,           DATA_NEKZALI            },
    { BOSS_BLOOD_OF_ULATEK,    DATA_CREATURE_BLOOD_OF_ULATEK,   DATA_ENTOMBED_SENTINELS },
    { BOSS_BREATH_OF_ULATEK,   DATA_CREATURE_BREATH_OF_ULATEK,  DATA_ENTOMBED_SENTINELS },
    { BOSS_FIRST_MATE_NAMA,    DATA_CREATURE_NAMA,              DATA_LOST_EXPLORERS     },
    { BOSS_SCROLLSAGE_IKU,     DATA_CREATURE_IKU,               DATA_LOST_EXPLORERS     },
    { BOSS_TRADER_GEBBO,       DATA_CREATURE_GEBBO,             DATA_LOST_EXPLORERS     },
    { BOSS_VASHNIK,            DATA_CREATURE_VASHNIK,           DATA_VASHNIK            },
    { BOSS_SSZORAK,            DATA_CREATURE_SSZORAK,           DATA_SSZORAK            },
    { BOSS_ITHRAZ,             DATA_CREATURE_ITHRAZ,            DATA_TWIN_FANGS         },
    { BOSS_VEXHUL,             DATA_CREATURE_VEXHUL,            DATA_TWIN_FANGS         },
    { BOSS_ZULJAN,             DATA_CREATURE_ZULJAN,            DATA_COILED_ALTAR       },
    { BOSS_HEX_LORD_MALACRASS, DATA_CREATURE_MALACRASS,         DATA_COILED_ALTAR       },
    { BOSS_ULATEK,             DATA_CREATURE_ULATEK,            DATA_ULATEK             },
    { BOSS_GORE_RATTLE,        DATA_CREATURE_GORE_RATTLE,       DATA_ULATEK             }
};


// conversation_template ids (first ConversationLine in the comment) the raid finder wing's speech plays.
enum TheVenomousAbyssConversations : uint32
{
    CONVERSATION_ENTRY          = 921911, // 93994 Orweyna, Zul'jarra
    CONVERSATION_SOULCOIL_WELL  = 921912, // 94001
    CONVERSATION_NEKZALI_WAIT_1 = 921913, // 92663
    CONVERSATION_NEKZALI_WAIT_2 = 921914, // 92665
    CONVERSATION_NEKZALI_WAIT_3 = 921915, // 92666
    CONVERSATION_NEKZALI_PULL   = 921916, // 92673
    CONVERSATION_NEKZALI_COILS  = 921917, // 91742
    CONVERSATION_NEKZALI_AMANI  = 921918, // 93213 Furious, Enraged and Restless Amani
    CONVERSATION_NEKZALI_JAWAE  = 921919, // 92940
    CONVERSATION_JAWAE_ANSWER   = 921920, // 97721
    CONVERSATION_NEKZALI_STAGE_TWO = 921921, // 92968
    CONVERSATION_ZULJARRA_KILL  = 921922, // 94003
    CONVERSATION_PIT_OF_FANGS   = 921923  // 97054 Orweyna, Zul'jarra
};

// Starts a conversation sourced at `source` and logs it with the line chain it opens.
inline bool PlayVenomousAbyssConversation(Unit* source, uint32 conversationId, uint32 firstLineId)
{
    Conversation* conversation = Conversation::CreateConversation(conversationId, source, source->GetPosition(), ObjectGuid::Empty);
    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: conversation {} (line {}) {} at {} ({}) t={}", conversationId, firstLineId,
        conversation ? "plays" : "FAILED", source->GetName(), source->GetEntry(), GameTime::GetGameTimeMS());
    return conversation != nullptr;
}

template <class AI, class T>
inline AI* GetTheVenomousAbyssAI(T* obj)
{
    return GetInstanceAI<AI>(obj, VAScriptName);
}

#define RegisterTheVenomousAbyssCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetTheVenomousAbyssAI)

#endif
