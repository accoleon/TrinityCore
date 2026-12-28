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

#ifndef DEF_DEN_OF_NALORAKK_H_
#define DEF_DEN_OF_NALORAKK_H_

#include "CreatureAIImpl.h"
#include <initializer_list>

#define DNScriptName "instance_den_of_nalorakk"
#define DataHeader "DenOfNalorakk"

uint32 const EncounterCount = 3;

enum DenOfNalorakkDataTypes
{
    // Encounters
    DATA_THE_HOARDMONGER     = 0,
    DATA_SENTINEL_OF_WINTER  = 1,
    DATA_NALORAKK            = 2,

    // Traversal (instance_den_of_nalorakk.cpp)
    DATA_OFFERING            = 10, // SetData: an offering creature (spawn id) was gathered
    DATA_OFFERINGS_COUNT,          // GetData: offerings gathered so far (0..6)
    DATA_DREAM_ARRIVAL,            // SetData: a player woke in the dream at the wing pyre
    DATA_HUB_RETURN,               // SetData: a player woke back at the hub pyre
    DATA_CAVE_DOOR_OPEN,           // GetData: the Cave Door was opened by the return from the dream
    DATA_ZULJARRA_HUB_INTRO,       // Get/SetData: Zul'jarra's lines at the hub pyre played
    DATA_NALORAKK_TRIAL,           // Get/SetData: NalorakkTrialState
    DATA_CAVE_DOOR,                // ObjectData: Cave Door 570512
    DATA_ZULJARRA_ARENA,           // ObjectData: Zul'jarra in Nalorakk's arena
    DATA_NANEA_WING,               // ObjectData: Loa Speaker Nanea at the wing pyre
    DATA_NANEA_ARENA,              // ObjectData: Loa Speaker Nanea in Nalorakk's arena
    DATA_PYRE_CLICKED,             // SetData: a player clicked the hub Ethereal Pyre
    DATA_URNS_DONE,                // Get/SetData: the six Food Offering urns are eaten and The Hoardmonger is awake (persistent)
    DATA_URNS_ARM,                 // SetData: spawn the six Food Offering urns (offerings 6/6, urns not done)
    DATA_URN_PLACED,               // SetGuidData: a player placed an offering in the urn (guid)
    DATA_URN_EATEN,                // SetGuidData: an Avatar of Starvation finished eating at the urn (guid)
    DATA_URN_MEAL,                 // SetGuidData: an Avatar of Starvation begins to eat at the urn (guid)
    DATA_OFFERINGS_HELD,           // GetData: offerings gathered and not placed in an urn yet
    DATA_FISH_BITES_IN             // GetData of a Salmon Pool: ms until the fish of the player that fishes there bites
};

enum NalorakkTrialState : uint32
{
    TRIAL_NOT_STARTED        = 0,
    TRIAL_INTRO              = 1, // conversation 85315 playing, Nanea not yet hostile
    TRIAL_NANEA_FIGHT        = 2, // Nanea hostile
    TRIAL_PASSED             = 3  // Nanea killed: Nalorakk attackable
};

enum DenOfNalorakkCreatureIds
{
    // Bosses
    BOSS_THE_HOARDMONGER     = 241812,
    BOSS_SENTINEL_OF_WINTER  = 244100,
    BOSS_NALORAKK            = 246404,

    NPC_LOA_SPEAKER_NANEA    = 244889,
    NPC_ZULJARRA_DN          = 246409,
    NPC_MAGMA_TOTEM          = 248666, // a Ruthless Totemcaller's
    NPC_BERRY_BUSH_A         = 244941,
    NPC_BERRY_BUSH_B         = 245750,
    NPC_BARREL_OF_APPLES     = 245716,
    NPC_SALMON_POOL_A        = 245638,
    NPC_SALMON_POOL_B        = 245698,
    NPC_FOOD_OFFERING        = 245821, // the urns before The Hoardmonger
    NPC_AVATAR_OF_STARVATION = 241805
};

enum DenOfNalorakkGameObjectIds
{
    GO_VINE_DOOR             = 581781,
    GO_WATER_DOOR            = 531150,
    GO_CAVE_DOOR             = 570512,
    GO_HUB_PYRE              = 616377,
    GO_WING_PYRE             = 613266,
    GO_SNOW_PYRE             = 616428,
    GO_CHEST_OF_PROVEN_VALOR = 584540,
    // Barrel of Apples (goober, lock 4281 -> Gather Apples 1239300), one entry per spawn
    GO_BARREL_OF_APPLES_1    = 613253,
    GO_BARREL_OF_APPLES_2    = 613254,
    GO_BARREL_OF_APPLES_3    = 613256,
    GO_BARREL_OF_APPLES_4    = 613262
};

enum DenOfNalorakkMisc
{
    WORLD_STATE_OFFERINGS_ACQUIRED = 28803, // UiWidgetStringSource "Offerings Acquired: %28803w/6"
    WORLD_STATE_HOARDMONGER_ENGAGED = 28802, // hides the Offerings Acquired widget (WorldStateExpression 47663: 28802 == 0 && 29058 != 0)
    WORLD_STATE_OFFERINGS_SHOWN     = 29058,
    WORLD_STATE_HOARDMONGER_AWAKE   = 921911, // server-only map world state: the urns are eaten and The Hoardmonger is attackable (bot gate)
    OFFERINGS_REQUIRED             = 6,

    SPAWNGROUP_URNS                = 12193, // the six Food Offering urns (manual spawn group)
    SPELL_FOOD_OFFERING_WAITING    = 1239489, // Food Offering: the urn's waiting look (visual 163363)
    SPELL_PLACING_OFFERING         = 1239490, // Placing Offering: the urn's spellclick cast (2 s)
    SPELL_SLEEP_ZZZ_HOARDMONGER    = 1236823, // [DNT] Cosmetic - Sleep Zzz (template aura of The Hoardmonger)
    ACTION_HOARDMONGER_WAKE        = 3,

    // Conversation templates (private ids: retail's conversation ids are not known); the first line of each is the
    // ConversationLine head from docs/reference/den-of-nalorakk.md.
    CONVERSATION_ZULJARRA_HUB_PYRE = 921901, // 85403 -> 85404
    CONVERSATION_NANEA_DREAM       = 921902, // 85500 -> 85501 -> 85502
    CONVERSATION_NANEA_OFFERING_1  = 921903, // 89337 (300984)
    CONVERSATION_NANEA_OFFERING_2  = 921904, // 89333 (300982)
    CONVERSATION_NANEA_OFFERING_3  = 921905, // 89336 (300983)
    CONVERSATION_NANEA_HOARDMONGER = 921906, // 85219 -> 85220
    CONVERSATION_NANEA_HOARD_DEAD  = 921907, // 85222
    CONVERSATION_NANEA_SENTINEL    = 921908, // 85313 -> 85314
    CONVERSATION_NALORAKK_ARENA    = 921909, // 85315 -> 85316 -> 85317
    CONVERSATION_NANEA_DEFEATED    = 921910, // 85318 -> 85320

    ACTION_NANEA_START_TRIAL       = 1,
    ACTION_NALORAKK_TRIAL_PASSED   = 2,

    // What Loa Speaker Nanea's script answers in her trial
    DATA_NANEA_BEATEN_IN_MS        = 1,      // to her defeat at the damage she takes, once that is near; 0 before
    DATA_NANEA_TOTEMS_IN_MS        = 2,      // to her next Volatile Totems

    NPC_VOLATILE_TOTEM             = 272074,
    VOLATILE_TOTEMS_PER_CAST       = 3,
    SPELL_VOLATILE_FLAMES_PERIODIC = 1309932, // the totem's 2.5 s periodic aura with no trigger spell in its data

    DISPLAY_LOA_SPEAKER_NANEA      = 138584,

    // The Harsh Winds gauntlet in Enduring Winter (docs/reference/den-of-nalorakk-harsh-winds.md)
    NPC_THE_WINTER_SQUALL          = 250478,
    AREA_ENDURING_WINTER           = 16390,
    SPELL_HARSH_WINDS              = 1252825,
    SPELL_SHELTERED                = 1233904,
    SPELL_HARSH_WINTER             = 1309947, // on The Winter Squall while it fights: areatrigger 44242, the ring round it
    SPELL_HARSH_WINTER_DAMAGE      = 1309964, // The Winter Squall's Harsh Winter on the players inside its ring: periodic Frost every 2 s
    CONVERSATION_NANEA_WINDS       = 921924, // 85555
    AREATRIGGER_WIND_VISUAL        = 99158601, // custom areatrigger_create_properties: SpellForVisuals Wind Visual 1233875
    SAY_HARSH_WINDS_FORM           = 0       // creature_text group of The Winter Squall: the raid boss emote
};

// An Avatar of Starvation's meal at an urn, and from the last meal on: The Hoardmonger wakes, gets up and roars, and is attackable
// at the end of the roar.
constexpr Milliseconds UrnMealTime = 3s;
constexpr Milliseconds HoardmongerWakeTime = 5s;
constexpr Milliseconds HoardmongerRiseTime = 1500ms;
constexpr Milliseconds HoardmongerRoarTime = 2s;
constexpr Milliseconds HoardmongerAttackableAfterMeals = HoardmongerWakeTime + HoardmongerRiseTime + HoardmongerRoarTime;

class Player;
class Unit;
class Conversation;
struct Position;

// A conversation whose line actors are given in ActorIndex order: a unit is a world-object actor, a null unit takes
// Loa Speaker Nanea's talking head (her dream lines are heard anywhere in the dream).
Conversation* StartDenOfNalorakkConversation(uint32 conversationId, Unit* creator, Position const& pos, std::initializer_list<Unit*> actors);

// The Ethereal Pyre's meditation: sleep, fade to black and wake at the destination.
void DenOfNalorakkMeditate(Player* player, uint32 pyreEntry);

template <class AI, class T>
inline AI* GetDenOfNalorakkAI(T* obj)
{
    return GetInstanceAI<AI>(obj, DNScriptName);
}

#define RegisterDenOfNalorakkCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetDenOfNalorakkAI)

#endif
