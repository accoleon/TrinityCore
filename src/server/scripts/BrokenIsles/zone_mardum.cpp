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
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "Conversation.h"
#include "ConversationAI.h"
#include "CreatureAIImpl.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "EventMap.h"
#include "EventProcessor.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiersImpl.h"
#include "MapUtils.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "PlayerChoice.h"
#include "QuestDef.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "WaypointDefines.h"
#include <array>

// Greeting AIs for the shared (non-private) spawns, defined in the stefalwow port block below.
namespace Scripts::BrokenIsles::Mardum
{
    CreatureAI* CreateSevisBrightflameAshtongueGatewayAI(Creature* creature);
    CreatureAI* CreateSevisBrightflameCoilskarGatewayAI(Creature* creature);
    CreatureAI* CreateCyanaNightglaiveCaptiveAI(Creature* creature);
    CreatureAI* CreateIzalWhitemoonCaptiveAI(Creature* creature);
    CreatureAI* CreateBelathDawnbladeCaptiveAI(Creature* creature);
    CreatureAI* CreateMannethrelDarkstarCaptiveAI(Creature* creature);
}

enum MardumSpellData
{
    SPELL_START_DEMON_HUNTER_PLAY_SCENE = 193525
};

enum MardumQuestData
{
    QUEST_DEMON_HUNTER_INTRO_TRACKER    = 40076
};

enum MardumConversationData
{
    CONVO_DEMONHUNTER_INTRO_START       = 705
};

enum MardumSoundData
{
    SOUND_METAL_WEAPON_UNSHEATH = 700,
    SOUND_SPELL_DOUBLE_JUMP     = 53780,
};

class scene_demonhunter_intro : public SceneScript
{
public:
    scene_demonhunter_intro() : SceneScript("scene_demonhunter_intro") { }

    void OnSceneStart(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
    {
        Conversation::CreateConversation(CONVO_DEMONHUNTER_INTRO_START, player, *player, player->GetGUID(), nullptr);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
    {
        PhasingHandler::OnConditionChange(player);
    }
};

// 196030 - Start: Quest Invis
class spell_demon_hunter_intro_aura : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(nullptr, SPELL_START_DEMON_HUNTER_PLAY_SCENE, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_demon_hunter_intro_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum TheInvasionBeginsQuestData
{
    QUEST_THE_INVASION_BEGINS                   = 40077,

    CONVO_THE_INVASION_BEGINS                   = 922,

    NPC_KAYN_SUNFURY_INVASION_BEGINS            = 93011,
    NPC_JAYCE_DARKWEAVER_INVASION_BEGINS        = 98228,
    NPC_ALLARI_THE_SOULEATER_INVASION_BEGINS    = 98227,
    NPC_CYANA_NIGHTGLAIVE_INVASION_BEGINS       = 98290,
    NPC_KORVAS_BLOODTHORN_INVASION_BEGINS       = 98292,
    NPC_SEVIS_BRIGHTFLAME_INVASION_BEGINS       = 99918,
    NPC_WRATH_WARRIOR_INVASION_BEGINS           = 94580,

    SPELL_THE_INVASION_BEGINS                   = 187382,
    SPELL_TRACK_TARGET_IN_CHANNEL               = 175799,
    SPELL_DEMON_HUNTER_GLIDE_STATE              = 199303
};

enum TheInvasionsBeginsWaypointData
{
    // Kayn
    PATH_KAYN_ATTACK_DEMON                      = 9301100,
    PATH_KAYN_AFTER_DEMON                       = 9301101,

    // Path before Jump
    PATH_JAYCE_INVASION_BEGINS                  = 9822800,
    PATH_ALLARI_INVASION_BEGINS                 = 9822700,
    PATH_CYANA_INVASION_BEGINS                  = 9829000,
    PATH_KORVAS_INVASION_BEGINS                 = 9829200,
    PATH_SEVIS_INVASION_BEGINS                  = 9991800,

    // Path after Jump
    PATH_JAYCE_JUMP_INVASION_BEGINS             = 9822801,
    PATH_ALLARI_JUMP_INVASION_BEGINS            = 9822701,
    PATH_CYANA_JUMP_INVASION_BEGINS             = 9829001,
    PATH_KORVAS_JUMP_INVASION_BEGINS            = 9829201,
    PATH_SEVIS_JUMP_INVASION_BEGINS             = 9991801,

    POINT_ILLIDARI_LAND_POS                     = 1,
    POINT_KAYN_TRIGGER_DOUBLE_JUMP              = 2,
    POINT_KAYN_MOVE_TO_DEMON                    = 3,
};

enum TheInvasionBeginsAnimKitsData
{
    ANIM_DH_WINGS                               = 58110,
    ANIM_DH_RUN                                 = 9767,
    ANIM_DH_RUN_ALLARI                          = 9180,
};

enum TheInvasionBeginsVisualData
{
    SPELL_VISUAL_KIT_KAYN_GLIDE                 = 59738,
    SPELL_VISUAL_KIT_KAYN_WINGS                 = 59406,
    SPELL_VISUAL_KIT_KAYN_DOUBLE_JUMP           = 58110,
    SPELL_VISUAL_KIT_KORVAS_JUMP                = 63071,
    SPELL_VISUAL_KIT_WRATH_WARRIOR_DIE          = 58476,
};

Position const WrathWarriorSpawnPosition        = { 1081.9166f, 3183.8716f, 26.335993f };
Position const KaynJumpPos                      = { 1172.17f, 3202.55f, 54.3479f };
Position const KaynDoubleJumpPosition           = { 1094.2384f, 3186.058f, 28.81562f };
Position const JayceJumpPos                     = { 1119.24f, 3203.42f, 38.1061f };
Position const AllariJumpPos                    = { 1120.08f, 3197.2f, 36.8502f };
Position const KorvasJumpPos                    = { 1117.89f, 3196.24f, 36.2158f };
Position const SevisJumpPos                     = { 1120.74f, 3199.47f, 37.5157f };
Position const CyanaJumpPos                     = { 1120.34f, 3194.28f, 36.4321f };

// 93011 - Kayn Sunfury
struct npc_kayn_sunfury_invasion_begins : public ScriptedAI
{
    npc_kayn_sunfury_invasion_begins(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_THE_INVASION_BEGINS)
        {
            PhasingHandler::OnConditionChange(player);
            player->CastSpell(WrathWarriorSpawnPosition, SPELL_THE_INVASION_BEGINS, false);
            Conversation::CreateConversation(CONVO_THE_INVASION_BEGINS, player, *player, player->GetGUID(), nullptr, false);
        }
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_KAYN_ATTACK_DEMON)
        {
            Creature* wrathWarrior = me->FindNearestCreatureWithOptions(100.0f, { .CreatureId = NPC_WRATH_WARRIOR_INVASION_BEGINS, .IgnorePhases = true, .OwnerGuid = me->GetOwnerGUID() });
            if (!wrathWarrior)
                return;

            me->SetFacingToObject(wrathWarrior);

            wrathWarrior->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_WRATH_WARRIOR_DIE, 0, 0);
            wrathWarrior->KillSelf();

            _scheduler.Schedule(600ms, [this](TaskContext const& /*context*/)
            {
                me->GetMotionMaster()->MovePath(PATH_KAYN_AFTER_DEMON, false);
            });
        }
        else if (pathId == PATH_KAYN_AFTER_DEMON)
            me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_KAYN_TRIGGER_DOUBLE_JUMP)
        {
            TempSummon* summon = me->ToTempSummon();
            if (!summon)
                return;
            WorldObject* summoner = summon->GetSummoner();
            if (!summoner)
                return;
            Player* summonerPlayer = summoner->ToPlayer();
            if (!summonerPlayer)
                return;

            me->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_KAYN_WINGS, 4, 3000);
            me->PlayObjectSound(SOUND_SPELL_DOUBLE_JUMP, me->GetGUID(), summonerPlayer);
            me->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_KAYN_DOUBLE_JUMP, 0, 0);
            me->GetMotionMaster()->MoveJump(POINT_KAYN_MOVE_TO_DEMON, KaynDoubleJumpPosition, 24.0f, {}, 1.5f);
        }
        else if (pointId == POINT_KAYN_MOVE_TO_DEMON)
        {
            me->SetAIAnimKitId(ANIM_DH_RUN);
            me->GetMotionMaster()->MovePath(PATH_KAYN_ATTACK_DEMON, false);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 98228 - Jayce Darkweaver
struct npc_jayce_darkweaver_invasion_begins : public ScriptedAI
{
    npc_jayce_darkweaver_invasion_begins(Creature* creature) : ScriptedAI(creature) { }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_JAYCE_INVASION_BEGINS)
        {
            me->CastSpell(nullptr, SPELL_DEMON_HUNTER_GLIDE_STATE, true);
            me->GetMotionMaster()->MoveJump(POINT_ILLIDARI_LAND_POS, JayceJumpPos, 12.0f, {}, 5.0f);
        }
        else if (pathId == PATH_JAYCE_JUMP_INVASION_BEGINS)
            me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_ILLIDARI_LAND_POS)
        {
            me->RemoveAurasDueToSpell(SPELL_DEMON_HUNTER_GLIDE_STATE);
            me->GetMotionMaster()->MovePath(PATH_JAYCE_JUMP_INVASION_BEGINS, false);
        }
    }
};

// 98227 - Allari the Souleater
struct npc_allari_the_souleater_invasion_begins : public ScriptedAI
{
    npc_allari_the_souleater_invasion_begins(Creature* creature) : ScriptedAI(creature) { }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_ALLARI_INVASION_BEGINS)
        {
            me->CastSpell(nullptr, SPELL_DEMON_HUNTER_GLIDE_STATE, true);
            me->GetMotionMaster()->MoveJump(POINT_ILLIDARI_LAND_POS, AllariJumpPos, 12.0f, {}, 5.0f);
        }
        else if (pathId == PATH_ALLARI_JUMP_INVASION_BEGINS)
            me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_ILLIDARI_LAND_POS)
        {
            me->RemoveAurasDueToSpell(SPELL_DEMON_HUNTER_GLIDE_STATE);
            me->GetMotionMaster()->MovePath(PATH_ALLARI_JUMP_INVASION_BEGINS, false);
        }
    }
};

// 98292 - Korvas Bloodthorn
struct npc_korvas_bloodthorn_invasion_begins : public ScriptedAI
{
    npc_korvas_bloodthorn_invasion_begins(Creature* creature) : ScriptedAI(creature) { }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_KORVAS_INVASION_BEGINS)
        {
            me->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_KORVAS_JUMP, 4, 2000);
            me->GetMotionMaster()->MoveJump(POINT_ILLIDARI_LAND_POS, KorvasJumpPos, 24.0f, {}, 5.0f);
        }
        else if (pathId == PATH_KORVAS_JUMP_INVASION_BEGINS)
            me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_ILLIDARI_LAND_POS)
        {
            me->RemoveAurasDueToSpell(SPELL_DEMON_HUNTER_GLIDE_STATE);
            me->GetMotionMaster()->MovePath(PATH_KORVAS_JUMP_INVASION_BEGINS, false);
        }
    }
};

// 99918 - Sevis Brightflame
struct npc_sevis_brightflame_invasion_begins : public ScriptedAI
{
    npc_sevis_brightflame_invasion_begins(Creature* creature) : ScriptedAI(creature) { }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_SEVIS_INVASION_BEGINS)
        {
            me->CastSpell(nullptr, SPELL_DEMON_HUNTER_GLIDE_STATE, true);
            me->GetMotionMaster()->MoveJump(POINT_ILLIDARI_LAND_POS, SevisJumpPos, 12.0f, {}, 5.0f);
        }
        else if (pathId == PATH_SEVIS_JUMP_INVASION_BEGINS)
            me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_ILLIDARI_LAND_POS)
        {
            me->RemoveAurasDueToSpell(SPELL_DEMON_HUNTER_GLIDE_STATE);
            me->GetMotionMaster()->MovePath(PATH_SEVIS_JUMP_INVASION_BEGINS, false);
        }
    }
};

// 98290 - Cyana Nightglaive
struct npc_cyana_nightglaive_invasion_begins : public ScriptedAI
{
    npc_cyana_nightglaive_invasion_begins(Creature* creature) : ScriptedAI(creature) { }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_CYANA_INVASION_BEGINS)
        {
            me->CastSpell(nullptr, SPELL_DEMON_HUNTER_GLIDE_STATE, true);
            me->GetMotionMaster()->MoveJump(POINT_ILLIDARI_LAND_POS, CyanaJumpPos, 12.0f, {}, 5.0f);
        }
        else if (pathId == PATH_CYANA_JUMP_INVASION_BEGINS)
            me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_ILLIDARI_LAND_POS)
        {
            me->RemoveAurasDueToSpell(SPELL_DEMON_HUNTER_GLIDE_STATE);
            me->GetMotionMaster()->MovePath(PATH_CYANA_JUMP_INVASION_BEGINS, false);
        }
    }
};

// 922 - The Invasion Begins
class conversation_the_invasion_begins : public ConversationAI
{
public:
    conversation_the_invasion_begins(Conversation* conversation) : ConversationAI(conversation) { }

    enum TheInvasionBeginsConversationData
    {
        CONVO_LINE_TRIGGER_FACING       = 2529,
        CONVO_LINE_START_PATH           = 2288,

        CONVO_ACTOR_IDX_KAYN            = 1,
        CONVO_ACTOR_IDX_KORVAS          = 2,
    };

    enum TheInvasionBeginsEventData
    {
        EVENT_ILLIDARI_FACE_PLAYERS     = 1,
        EVENT_ILLIDARI_START_PATH
    };

    void OnCreate(Unit* creator) override
    {
        Creature* kaynObject = GetClosestCreatureWithOptions(creator, 10.0f, { .CreatureId = NPC_KAYN_SUNFURY_INVASION_BEGINS, .IgnorePhases = true });
        Creature* jayceObject = GetClosestCreatureWithOptions(creator, 10.0f, { .CreatureId = NPC_JAYCE_DARKWEAVER_INVASION_BEGINS, .IgnorePhases = true });
        Creature* allariaObject = GetClosestCreatureWithOptions(creator, 10.0f, { .CreatureId = NPC_ALLARI_THE_SOULEATER_INVASION_BEGINS, .IgnorePhases = true });
        Creature* cyanaObject = GetClosestCreatureWithOptions(creator, 10.0f, { .CreatureId = NPC_CYANA_NIGHTGLAIVE_INVASION_BEGINS, .IgnorePhases = true });
        Creature* korvasObject = GetClosestCreatureWithOptions(creator, 10.0f, { .CreatureId = NPC_KORVAS_BLOODTHORN_INVASION_BEGINS, .IgnorePhases = true });
        Creature* sevisObject = GetClosestCreatureWithOptions(creator, 10.0f, { .CreatureId = NPC_SEVIS_BRIGHTFLAME_INVASION_BEGINS, .IgnorePhases = true });
        if (!kaynObject || !jayceObject || !allariaObject || !cyanaObject || !korvasObject || !sevisObject)
            return;

        TempSummon* kaynClone = kaynObject->SummonPersonalClone(kaynObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        TempSummon* jayceClone = jayceObject->SummonPersonalClone(jayceObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        TempSummon* allariaClone = allariaObject->SummonPersonalClone(allariaObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        TempSummon* cyanaClone = cyanaObject->SummonPersonalClone(cyanaObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        TempSummon* korvasClone = korvasObject->SummonPersonalClone(korvasObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        TempSummon* sevisClone = sevisObject->SummonPersonalClone(sevisObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        if (!kaynClone || !jayceClone || !allariaClone || !cyanaClone || !korvasClone || !sevisClone)
            return;

        _jayceGUID = jayceClone->GetGUID();
        _allariGUID = allariaClone->GetGUID();
        _cyanaGUID = cyanaClone->GetGUID();
        _sevisGUID = sevisClone->GetGUID();
        allariaClone->SetAIAnimKitId(ANIM_DH_RUN_ALLARI);
        kaynClone->RemoveNpcFlag(NPCFlags(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER));

        conversation->AddActor(CONVO_THE_INVASION_BEGINS, CONVO_ACTOR_IDX_KAYN, kaynClone->GetGUID());
        conversation->AddActor(CONVO_THE_INVASION_BEGINS, CONVO_ACTOR_IDX_KORVAS, korvasClone->GetGUID());
        conversation->Start();
    }

    void OnStart() override
    {
        LocaleConstant privateOwnerLocale = conversation->GetPrivateObjectOwnerLocale();

        if (Milliseconds const* illidariFacingLineStarted = conversation->GetLineStartTime(privateOwnerLocale, CONVO_LINE_TRIGGER_FACING))
            _events.ScheduleEvent(EVENT_ILLIDARI_FACE_PLAYERS, *illidariFacingLineStarted);

        if (Milliseconds const* illidariStartPathLineStarted = conversation->GetLineStartTime(privateOwnerLocale, CONVO_LINE_START_PATH))
            _events.ScheduleEvent(EVENT_ILLIDARI_START_PATH, *illidariStartPathLineStarted);
    }

    void StartCloneChannel(ObjectGuid guid)
    {
        Unit* privateObjectOwner = ObjectAccessor::GetUnit(*conversation, conversation->GetPrivateObjectOwner());
        if (!privateObjectOwner)
            return;

        Creature* clone = ObjectAccessor::GetCreature(*conversation, guid);
        if (!clone)
            return;

        clone->CastSpell(privateObjectOwner, SPELL_TRACK_TARGET_IN_CHANNEL, false);
    }

    void StartCloneMovement(ObjectGuid cloneGUID, uint32 pathId, uint32 animKit)
    {
        Creature* clone = ObjectAccessor::GetCreature(*conversation, cloneGUID);
        if (!clone)
            return;

        clone->InterruptNonMeleeSpells(true);
        clone->GetMotionMaster()->MovePath(pathId, false);
        if (animKit)
            clone->SetAIAnimKitId(animKit);
    }

    void OnUpdate(uint32 diff) override
    {
        _events.Update(diff);

        switch (_events.ExecuteEvent())
        {
            case EVENT_ILLIDARI_FACE_PLAYERS:
            {
                StartCloneChannel(conversation->GetActorUnit(CONVO_ACTOR_IDX_KAYN)->GetGUID());
                StartCloneChannel(conversation->GetActorUnit(CONVO_ACTOR_IDX_KORVAS)->GetGUID());
                StartCloneChannel(_jayceGUID);
                StartCloneChannel(_allariGUID);
                StartCloneChannel(_cyanaGUID);
                StartCloneChannel(_sevisGUID);
                break;
            }
            case EVENT_ILLIDARI_START_PATH:
            {
                Creature* kaynClone = conversation->GetActorCreature(CONVO_ACTOR_IDX_KAYN);
                if (!kaynClone)
                    break;

                Unit* privateObjectOwner = ObjectAccessor::GetUnit(*conversation, conversation->GetPrivateObjectOwner());
                if (!privateObjectOwner)
                    return;

                Player* player = privateObjectOwner->ToPlayer();
                if (!player)
                    return;

                kaynClone->PlayObjectSound(SOUND_METAL_WEAPON_UNSHEATH, kaynClone->GetGUID(), player);
                kaynClone->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_KAYN_GLIDE, 4, 3000);
                kaynClone->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_KAYN_WINGS, 4, 4000);
                kaynClone->GetMotionMaster()->MoveJump(POINT_KAYN_TRIGGER_DOUBLE_JUMP, KaynJumpPos, 23.0f, 1.5f);
                kaynClone->SetSheath(SHEATH_STATE_MELEE);
                kaynClone->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);

                StartCloneMovement(conversation->GetActorUnit(CONVO_ACTOR_IDX_KORVAS)->GetGUID(), PATH_KORVAS_INVASION_BEGINS, ANIM_DH_RUN);
                StartCloneMovement(_jayceGUID, PATH_JAYCE_INVASION_BEGINS, 0);
                StartCloneMovement(_allariGUID, PATH_ALLARI_INVASION_BEGINS, ANIM_DH_RUN_ALLARI);
                StartCloneMovement(_cyanaGUID, PATH_CYANA_INVASION_BEGINS, 0);
                StartCloneMovement(_sevisGUID, PATH_SEVIS_INVASION_BEGINS, ANIM_DH_RUN);
                break;
            }
            default:
                break;
        }
    }

private:
    ObjectGuid _jayceGUID;
    ObjectGuid _allariGUID;
    ObjectGuid _cyanaGUID;
    ObjectGuid _sevisGUID;
    EventMap _events;
};

// 98459 - Kayn Sunfury
// 98458 - Jayce Darkweaver
// 98456 - Allari the Souleater
// 98460 - Korvas Bloodthorn
// 99919 - Sevis Brightflame
// 98457 - Cyana Nightglaive
struct npc_illidari_fighting_invasion_begins : public ScriptedAI
{
    npc_illidari_fighting_invasion_begins(Creature* creature) : ScriptedAI(creature) { }

    enum IllidariFightingSpells
    {
        SPELL_ILLIDARI_CHAOS_STRIKE = 197639,
        SPELL_ILLIDARI_FEL_RUSH = 200879,
    };

    enum IllidariFightingEvents
    {
        EVENT_CHAOS_STRIKE = 1,
        EVENT_FEL_RUSH
    };

    Unit* GetNextTarget()
    {
        std::list<Unit*> targetList;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(me, me, 100.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(me, targetList, checker);
        Cell::VisitAllObjects(me, searcher, 100.0f);
        targetList.remove_if([](Unit* possibleTarget)
        {
            return possibleTarget->isAttackingPlayer();
        });
        return Trinity::Containers::SelectRandomContainerElement(targetList);
    }

    void ScheduleTargetSelection()
    {
        _oocScheduler.Schedule(200ms, [this](TaskContext& context)
        {
            Unit* target = GetNextTarget();
            if (!target)
            {
                context.Repeat(500ms);
                return;
            }
            AttackStart(target);
        });
    }

    void JustAppeared() override
    {
        ScheduleTargetSelection();
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CHAOS_STRIKE, 5s);
        _events.ScheduleEvent(EVENT_FEL_RUSH, 7s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // manualling calling it to not move to home position but move to next target instead
        _EnterEvadeMode(why);
        Reset();
        ScheduleTargetSelection();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            _oocScheduler.Update(diff);
            return;
        }

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_CHAOS_STRIKE:
                DoCastVictim(SPELL_ILLIDARI_CHAOS_STRIKE);
                _events.ScheduleEvent(EVENT_CHAOS_STRIKE, 5s);
                break;
            case EVENT_FEL_RUSH:
                DoCastVictim(SPELL_ILLIDARI_FEL_RUSH);
                _events.ScheduleEvent(EVENT_FEL_RUSH, 7s);
                break;
            default:
                break;
        }
    }

private:
    EventMap _events;
    TaskScheduler _oocScheduler;
};

enum ETIAshtongueIntroData
{
    QUEST_ENTER_THE_ILLIDARI_ASHTONGUE      = 40378,

    NPC_KAYN_SUNFURY_ASHTONGUE              = 98229,
    NPC_KORVAS_BLOODTHORN_ASHTONGUE         = 98354,
    NPC_SEVIS_BRIGHTFLAME_ASHTONGUE         = 99916,
    NPC_ALLARI_SOULEATER_ASHTONGUE          = 94410,

    DISPLAY_ID_SEVIS_MOUNT                  = 64385,

    SAY_KAYN_ACTIVATE_GATEWAY               = 0,
    SAY_KAYN_CUT_A_HOLE                     = 1,
    SAY_KORVAS_SLAY_MORE_DEMONS             = 0,
    SAY_SEVIS_SAY_FIND_ALLARI               = 1,

    SPELL_VISUAL_KIT_SEVIS_MOUNT            = 36264,

    SPELL_CAST_MOUNT_DH_FELSABER            = 200175,
    SPELL_ASHTONGUE_FELLSABER_KILL_CREDIT   = 200254,

    PATH_KAYN_SUNFURY_NEAR_TELEPORT         = 9822900,
    PATH_KORVAS_BLOODTHORN_NEAR_TELEPORT    = 9835400,
    PATH_SEVIS_BRIGHTFLAME_GATEWAY          = 9991600,
};

// 98229 - Kayn Sunfury
struct npc_kayn_sunfury_ashtongue_intro : public ScriptedAI
{
    npc_kayn_sunfury_ashtongue_intro(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_ENTER_THE_ILLIDARI_ASHTONGUE)
        {
            PhasingHandler::OnConditionChange(player);
            Creature* kaynObject = GetClosestCreatureWithOptions(player, 10.0f, { .CreatureId = NPC_KAYN_SUNFURY_ASHTONGUE, .IgnorePhases = true });
            Creature* korvasObject = GetClosestCreatureWithOptions(player, 10.0f, { .CreatureId = NPC_KORVAS_BLOODTHORN_ASHTONGUE, .IgnorePhases = true });
            if (!kaynObject || !korvasObject)
                return;

            TempSummon* kaynClone = kaynObject->SummonPersonalClone(kaynObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player);
            TempSummon* korvasClone = korvasObject->SummonPersonalClone(korvasObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player);
            if (!kaynClone || !korvasClone)
                return;

            korvasClone->SetEmoteState(EMOTE_STATE_READY1H);
            kaynClone->RemoveNpcFlag(NPCFlags(UNIT_NPC_FLAG_QUESTGIVER));
        }
    }
};

// 98229 - Kayn Sunfury
struct npc_kayn_sunfury_ashtongue_intro_private : public ScriptedAI
{
    npc_kayn_sunfury_ashtongue_intro_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        Creature* korvasObject = GetClosestCreatureWithOptions(me, 10.0f, { .CreatureId = NPC_KORVAS_BLOODTHORN_ASHTONGUE, .IgnorePhases = true, .PrivateObjectOwnerGuid = me->GetPrivateObjectOwner()});
        if (!korvasObject)
            return;

        ObjectGuid korvasGuid = korvasObject->GetGUID();

        _scheduler.Schedule(1s, [this, korvasGuid](TaskContext& task)
        {
            Unit* privateObjectOwner = ObjectAccessor::GetUnit(*me, me->GetPrivateObjectOwner());
            if (!privateObjectOwner)
                return;

            Unit* korvas = ObjectAccessor::GetUnit(*me, korvasGuid);
            if (!korvas)
                return;

            Talk(SAY_KAYN_ACTIVATE_GATEWAY, me);
            me->CastSpell(privateObjectOwner, SPELL_TRACK_TARGET_IN_CHANNEL, false);
            korvas->CastSpell(privateObjectOwner, SPELL_TRACK_TARGET_IN_CHANNEL, false);

            task.Schedule(6s, [this, korvasGuid](TaskContext& task)
            {
                Talk(SAY_KAYN_CUT_A_HOLE, me);

                task.Schedule(6s, [this, korvasGuid](TaskContext& task)
                {
                    Creature* korvas = ObjectAccessor::GetCreature(*me, korvasGuid);
                    if (!korvas)
                        return;

                    if (!korvas->IsAIEnabled())
                        return;

                    korvas->AI()->Talk(SAY_KORVAS_SLAY_MORE_DEMONS, me);
                    me->InterruptNonMeleeSpells(true);
                    me->GetMotionMaster()->MovePath(PATH_KAYN_SUNFURY_NEAR_TELEPORT, false);
                    me->SetAIAnimKitId(ANIM_DH_RUN);
                    me->DespawnOrUnsummon(10s);

                    task.Schedule(2s, [this, korvasGuid](TaskContext const& /*task*/)
                    {
                        Creature* korvas = ObjectAccessor::GetCreature(*me, korvasGuid);
                        if (!korvas)
                            return;

                        korvas->InterruptNonMeleeSpells(true);
                        korvas->GetMotionMaster()->MovePath(PATH_KORVAS_BLOODTHORN_NEAR_TELEPORT, false);
                        korvas->SetAIAnimKitId(ANIM_DH_RUN);
                        korvas->DespawnOrUnsummon(12s);
                    });
                });
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

CreatureAI* KaynSunfuryNearLegionBannerAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_kayn_sunfury_ashtongue_intro_private(creature);
    return new npc_kayn_sunfury_ashtongue_intro(creature);
}

// 1053 - Enter the Illidari: Ashtongue
class scene_enter_the_illidari_ashtongue : public SceneScript
{
public:
    scene_enter_the_illidari_ashtongue() : SceneScript("scene_enter_the_illidari_ashtongue") { }

    void OnSceneStart(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
    {
        Creature* sevisObject = GetClosestCreatureWithOptions(player, 30.0f, { .CreatureId = NPC_SEVIS_BRIGHTFLAME_ASHTONGUE, .IgnorePhases = true });
        if (!sevisObject)
            return;

        TempSummon* sevisClone = sevisObject->SummonPersonalClone(sevisObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player);
        if (!sevisClone)
            return;

        sevisClone->CastSpell(player, SPELL_TRACK_TARGET_IN_CHANNEL, false);
        sevisClone->DespawnOrUnsummon(15s);
    }

    void OnSceneTriggerEvent(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/, std::string const& triggerName) override
    {
        if (triggerName == "SEEFELSABERCREDIT")
            player->CastSpell(player, SPELL_ASHTONGUE_FELLSABER_KILL_CREDIT, true);
        else if (triggerName == "UPDATEPHASE")
            PhasingHandler::OnConditionChange(player);
    }
};

// 99916 - Sevis Brightflame (Ashtongue Gateway)
struct npc_sevis_brightflame_ashtongue_gateway_private : public ScriptedAI
{
    npc_sevis_brightflame_ashtongue_gateway_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        _scheduler.Schedule(1s, [this](TaskContext& task)
        {
            Talk(SAY_SEVIS_SAY_FIND_ALLARI, me);

            task.Schedule(2s, [this](TaskContext& task)
            {
                me->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_SEVIS_MOUNT, 0, 0);
                me->SetMountDisplayId(DISPLAY_ID_SEVIS_MOUNT);

                task.Schedule(3s, [this](TaskContext const& /*task*/)
                {
                    me->InterruptNonMeleeSpells(true);
                    me->GetMotionMaster()->MovePath(PATH_SEVIS_BRIGHTFLAME_GATEWAY, false);
                });
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

CreatureAI* SevisBrightflameAshtongueGatewayAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_sevis_brightflame_ashtongue_gateway_private(creature);
    return Scripts::BrokenIsles::Mardum::CreateSevisBrightflameAshtongueGatewayAI(creature);
}

// 200255 - Accepting Felsaber Gift
class spell_accepting_felsaber_gift : public SpellScript
{
    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(nullptr, SPELL_CAST_MOUNT_DH_FELSABER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_accepting_felsaber_gift::HandleHitTarget, EFFECT_3, SPELL_EFFECT_DUMMY);
    }
};

// 32 - Mardum - Trigger KillCredit for Quest "Enter the Illidari: Ashtongue"
struct at_enter_the_illidari_ashtongue_allari_killcredit : AreaTriggerAI
{
    at_enter_the_illidari_ashtongue_allari_killcredit(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_ENTER_THE_ILLIDARI_ASHTONGUE) != QUEST_STATUS_INCOMPLETE)
            return;

        player->KilledMonsterCredit(NPC_ALLARI_SOULEATER_ASHTONGUE);
    }
};

enum ETICoilskarIntroData
{
    NPC_SEVIS_BRIGHTFLAME_COILSKAR      = 99917,
    SAY_SEVIS_SAY_MEET_AT_LAST_GATEWAY  = 2,

    PATH_SEVIS_BRIGHTFLAME_COILSKAR     = 9991700
};

// 1077 - Enter the Illidari: Coilskar
class scene_enter_the_illidari_coilskar : public SceneScript
{
public:
    scene_enter_the_illidari_coilskar() : SceneScript("scene_enter_the_illidari_coilskar") { }

    void OnSceneStart(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
    {
        PhasingHandler::OnConditionChange(player);
        Creature* sevisObject = GetClosestCreatureWithOptions(player, 30.0f, { .CreatureId = NPC_SEVIS_BRIGHTFLAME_COILSKAR, .IgnorePhases = true });
        if (!sevisObject)
            return;

        sevisObject->SummonPersonalClone(sevisObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player);
    }
};

// 99917 - Sevis Brightflame (Coilskar Gateway)
struct npc_sevis_brightflame_coilskar_gateway_private : public ScriptedAI
{
    npc_sevis_brightflame_coilskar_gateway_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        TempSummon* summon = me->ToTempSummon();
        if (!summon)
            return;

        Unit* summoner = summon->GetSummonerUnit();
        if (!summoner)
            return;

        me->SetFacingToObject(summoner);
        me->DespawnOrUnsummon(14s);

        _scheduler.Schedule(1s, [this](TaskContext& task)
        {
            Talk(SAY_SEVIS_SAY_MEET_AT_LAST_GATEWAY, me);

            task.Schedule(2s, [this](TaskContext& task)
            {
                me->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_SEVIS_MOUNT, 0, 0);
                me->SetMountDisplayId(DISPLAY_ID_SEVIS_MOUNT);

                task.Schedule(3s, [this](TaskContext const& /*task*/)
                {
                    me->GetMotionMaster()->MovePath(PATH_SEVIS_BRIGHTFLAME_COILSKAR, false);
                });
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

CreatureAI* SevisBrightflameCoilskarGatewayAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_sevis_brightflame_coilskar_gateway_private(creature);
    return Scripts::BrokenIsles::Mardum::CreateSevisBrightflameCoilskarGatewayAI(creature);
}

enum EyeOnThePrizeData
{
    NPC_COLOSSAL_INFERNAL_BALEFUL               = 96159,

    QUEST_EYE_ON_THE_PRIZE                      = 39049,

    DISPLAYID_BALEFUL_EYE                       = 38795,

    // Inquisitor Baleful text
    SAY_BALEFUL_AGGRO                           = 0,
    SAY_BALEFUL_AEGIS                           = 1,
    SAY_BALEFUL_DEATH                           = 2,

    // Inquisitor Baleful events
    EVENT_BALEFUL_MIND_SPIKE                    = 1,
    EVENT_BALEFUL_BEAMING_GAZE,
    EVENT_BALEFUL_INCITE_MADNESS,
    EVENT_BALEFUL_COLOSS_INFERNAL_SMASH,

    // Inquisitor Baleful points
    POINT_BALEFUL_AEGIS_UP                      = 1,
    POINT_BALEFUL_AEGIS_DOWN,

    // Inquisitor Baleful actions
    ACTION_BALEFUL_AEGIS_DOWN                   = 1,

    // Inquisitor Baleful spells
    SPELL_BALEFUL_MIND_SPIKE                    = 194519,
    SPELL_BALEFUL_BEAMING_GAZE                  = 195058,
    SPELL_BALEFUL_INCITE_MADNESS                = 194529,
    SPELL_BALEFUL_LEGION_AEGIS                  = 192665,
    SPELL_BALEFUL_DIE_KNOCKBACK                 = 190742,
    SPELL_BALEFUL_TAKING_POWER                  = 203925,
    SPELL_BALEFUL_KILL_CREDIT                   = 188559,

    // Baleful Infernal Coloss
    SPELL_BALEFUL_COLOSS_INFERNAL_SMASH         = 192709,
    SPELL_BALEFUL_COLOSS_INFERNAL_SMASH_CAST    = 183938,

    // Baleful Beaming Eye
    SPELL_BALEFUL_BEAMING_EYE_SUMMON            = 195061,
    SPELL_BALEFUL_BEAMING_EYE_CREATE_AT         = 195051
};

class BalefulColossSmashEvent : public BasicEvent
{
public:
    BalefulColossSmashEvent(Creature* owner) : BasicEvent(), _owner(owner) { }

    bool Execute(uint64, uint32) override
    {
        Unit* target = _owner->AI()->SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true);
        _owner->CastSpell(target, SPELL_BALEFUL_COLOSS_INFERNAL_SMASH, false);
        return true;
    }

private:
    Creature* _owner;
};

Position const BalefulAegisPos = { 592.4335f, 2433.1067f, -62.91178f };

// 93105 - Inquisitor Baleful
struct npc_inquisitor_baleful_molten_shore : public ScriptedAI
{
    npc_inquisitor_baleful_molten_shore(Creature* creature) : ScriptedAI(creature), _castedLegionAegis(false) { }

    void JustAppeared() override
    {
        // Blizz use a personal spawn for every DH on Quest: 39049 which leads to issues
        TempSummon* balefulColoss = me->SummonCreature(NPC_COLOSSAL_INFERNAL_BALEFUL, 523.4045f, 2428.4113f, -117.0033f, 0.10887321f, TEMPSUMMON_MANUAL_DESPAWN, 0s);
        if (!balefulColoss)
            return;

        _balefulColossGUID = balefulColoss->GetGUID();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(SAY_BALEFUL_AGGRO);
        _events.ScheduleEvent(EVENT_BALEFUL_MIND_SPIKE, 3s);
        _events.ScheduleEvent(EVENT_BALEFUL_BEAMING_GAZE, 7s);
        _events.ScheduleEvent(EVENT_BALEFUL_INCITE_MADNESS, 11s);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_BALEFUL_AEGIS_DOWN)
            me->GetMotionMaster()->MovePoint(POINT_BALEFUL_AEGIS_DOWN, me->GetHomePosition());
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (pointId == POINT_BALEFUL_AEGIS_UP)
            me->SetFacingTo(0.19842f);
        else if (pointId == POINT_BALEFUL_AEGIS_DOWN)
            me->SetReactState(REACT_AGGRESSIVE);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_castedLegionAegis && me->HealthBelowPctDamaged(60, damage))
        {
            if (Creature* balefulColoss = ObjectAccessor::GetCreature(*me, _balefulColossGUID))
            {
                balefulColoss->m_Events.AddEventAtOffset(new BalefulColossSmashEvent(balefulColoss), 1s);
                balefulColoss->m_Events.AddEventAtOffset(new BalefulColossSmashEvent(balefulColoss), 4s);
                balefulColoss->m_Events.AddEventAtOffset(new BalefulColossSmashEvent(balefulColoss), 8s);
                balefulColoss->m_Events.AddEventAtOffset(new BalefulColossSmashEvent(balefulColoss), 13s);
            }

            DoCast(SPELL_BALEFUL_LEGION_AEGIS);
            me->SetReactState(REACT_PASSIVE);
            Talk(SAY_BALEFUL_AEGIS);
            me->GetMotionMaster()->MovePoint(POINT_BALEFUL_AEGIS_UP, BalefulAegisPos);
            _castedLegionAegis = true;
        }
    }

    void Reset() override
    {
        _castedLegionAegis = false;
        _events.Reset();
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCast(SPELL_BALEFUL_DIE_KNOCKBACK);
        Talk(SAY_BALEFUL_DEATH);

        if (Creature* balefulColoss = ObjectAccessor::GetCreature(*me, _balefulColossGUID))
            balefulColoss->KillSelf();

        for (ObjectGuid tapperGUID : me->GetTapList())
        {
            if (Player* tapper = ObjectAccessor::GetPlayer(*me, tapperGUID))
            {
                tapper->CastSpell(tapper, SPELL_BALEFUL_KILL_CREDIT, false);
                tapper->CastSpell(tapper, SPELL_BALEFUL_TAKING_POWER, false);
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BALEFUL_MIND_SPIKE:
                    DoCastVictim(SPELL_BALEFUL_MIND_SPIKE);
                    _events.ScheduleEvent(EVENT_BALEFUL_MIND_SPIKE, 7s);
                    break;
                case EVENT_BALEFUL_BEAMING_GAZE:
                    DoCastVictim(SPELL_BALEFUL_BEAMING_GAZE);
                    _events.ScheduleEvent(EVENT_BALEFUL_BEAMING_GAZE, 11s);
                    break;
                case EVENT_BALEFUL_INCITE_MADNESS:
                    DoCastVictim(SPELL_BALEFUL_INCITE_MADNESS);
                    _events.ScheduleEvent(EVENT_BALEFUL_INCITE_MADNESS, 30s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _castedLegionAegis;
    ObjectGuid _balefulColossGUID;
};

// 99160 - Beaming Eye
struct npc_baleful_beaming_eye : public ScriptedAI
{
    npc_baleful_beaming_eye(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetDisplayId(DISPLAYID_BALEFUL_EYE, true);
        DoCastSelf(SPELL_BALEFUL_BEAMING_EYE_CREATE_AT);
        // ToDo: rotation isn't changing orientation, turnspeed should be random
        me->GetMotionMaster()->MoveRotate(0, RAND(ROTATE_DIRECTION_LEFT, ROTATE_DIRECTION_RIGHT), 10s);
    }
};

// 192665 - Legion Aegis
class spell_mardum_baleful_legion_aegis : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
        {
            if (UnitAI* ai = GetTarget()->GetAI())
                ai->DoAction(ACTION_BALEFUL_AEGIS_DOWN);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_mardum_baleful_legion_aegis::HandleRemove, EFFECT_0, SPELL_AURA_SCHOOL_IMMUNITY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 192709 - Infernal Smash
class spell_mardum_coloss_infernal_smash_selector : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BALEFUL_COLOSS_INFERNAL_SMASH_CAST });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_BALEFUL_COLOSS_INFERNAL_SMASH_CAST, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mardum_coloss_infernal_smash_selector::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 195058 - Beaming Gaze (selector)
class spell_mardum_baleful_beaming_gaze_selector : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BALEFUL_BEAMING_EYE_SUMMON });
    }

    void SummonBeamingEye(Unit* origin, float angle)
    {
        Position dest = origin->GetPosition();
        origin->MovePositionToFirstCollision(dest, 6.5f, angle);
        dest.m_positionZ += 0.35f;
        origin->CastSpell(dest, SPELL_BALEFUL_BEAMING_EYE_SUMMON, true);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* hitUnit = GetHitUnit();
        SummonBeamingEye(hitUnit, float(M_PI));
        SummonBeamingEye(hitUnit, float(-M_PI) / 4.0f);
        SummonBeamingEye(hitUnit, float(M_PI) / 4.0f);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mardum_baleful_beaming_gaze_selector::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

enum SetThemFreeData
{
    NPC_CYANA_NIGHTGLAIVE_FREED     = 94377,
    NPC_IZAL_WHITEMOON_FREED        = 93117,
    NPC_BELATH_DAWNBLADE_FREED      = 94400,
    NPC_MANNETHREL_DARKSTAR_FREED   = 93230,

    SAY_CYANA_NIGHTGLAIVE_FREED     = 1,
    SAY_IZAL_WHITEMOON_FREED        = 1,
    SAY_BELATH_DAWNBLADE_FREED      = 1,
    SAY_MANNETHRE_DARKSTAR_FREED    = 1,

    PATH_CYANA_NIGHTGLAIVE_FREED    = 9437700,
    PATH_IZAL_WHITEMOON_FREED       = 9311700,
    PATH_BELATH_DAWNBLADE_FREED     = 9440000,
    PATH_MANNETHREL_DARKSTAR_FREED  = 9323000,

    ANIM_DH_WALK_DAZED              = 1078
};

// 94377 - Cyana Nightglaive
struct npc_cyana_nightglaive_freed_private : public ScriptedAI
{
    npc_cyana_nightglaive_freed_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->DespawnOrUnsummon(19s);

        _scheduler.Schedule(2s + 500ms, [this](TaskContext& task)
        {
            Talk(SAY_CYANA_NIGHTGLAIVE_FREED, me);

            task.Schedule(3s, [this](TaskContext const& /*task*/)
            {
                me->GetMotionMaster()->MovePath(PATH_CYANA_NIGHTGLAIVE_FREED, false);
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

CreatureAI* CyanaNightglaiveFreedAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_cyana_nightglaive_freed_private(creature);
    return Scripts::BrokenIsles::Mardum::CreateCyanaNightglaiveCaptiveAI(creature);
}

// 93117 - Izal Whitemoon
struct npc_izal_whitemoon_freed_private : public ScriptedAI
{
    npc_izal_whitemoon_freed_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->DespawnOrUnsummon(18s);

        _scheduler.Schedule(2s, [this](TaskContext& task)
        {
            Talk(SAY_IZAL_WHITEMOON_FREED, me);

            task.Schedule(3s, [this](TaskContext const& /*task*/)
            {
                me->GetMotionMaster()->MovePath(PATH_CYANA_NIGHTGLAIVE_FREED, false);
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

CreatureAI* IzalWhitemoonFreedAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_izal_whitemoon_freed_private(creature);
    return Scripts::BrokenIsles::Mardum::CreateIzalWhitemoonCaptiveAI(creature);
}

// 94400 - Belath Dawnblade
struct npc_belath_dawnblade_freed_private : public ScriptedAI
{
    npc_belath_dawnblade_freed_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->DespawnOrUnsummon(5min); // wtf blizz

        _scheduler.Schedule(3s, [this](TaskContext& task)
        {
            Talk(SAY_BELATH_DAWNBLADE_FREED, me);

            task.Schedule(6s, [this](TaskContext const& /*task*/)
            {
                me->GetMotionMaster()->MovePath(PATH_BELATH_DAWNBLADE_FREED, false);
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

CreatureAI* BelathDawnbladeFreedAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_belath_dawnblade_freed_private(creature);
    return Scripts::BrokenIsles::Mardum::CreateBelathDawnbladeCaptiveAI(creature);
}

// 93230 - Mannethrel Darkstar
struct npc_mannethrel_darkstar_freed_private : public ScriptedAI
{
    npc_mannethrel_darkstar_freed_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->DespawnOrUnsummon(28s);

        _scheduler.Schedule(2s, [this](TaskContext& task)
        {
            Talk(SAY_BELATH_DAWNBLADE_FREED, me);

            task.Schedule(6s, [this](TaskContext const& /*task*/)
            {
                me->SetAIAnimKitId(ANIM_DH_WALK_DAZED);
                me->GetMotionMaster()->MovePath(PATH_MANNETHREL_DARKSTAR_FREED, false);
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

CreatureAI* MannethrelDarkstarFreedAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_mannethrel_darkstar_freed_private(creature);
    return Scripts::BrokenIsles::Mardum::CreateMannethrelDarkstarCaptiveAI(creature);
}

// 204711 - Set Them Free: Cyana Nightglaive Freed Kill Credit
// 204714 - Set Them Free: Izal Whitemoon Freed Kill Credit
// 204712 - Set Them Free: Belath Dawnblade Freed Kill Credit
// 204715 - Set Them Free: Mannethrel Darkstar Freed Kill Credit
template<uint32 CreatureId>
class spell_freed_killcredit_set_them_free : public SpellScript
{
    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetCaster()->ToPlayer())
        {
            Creature* staticObject = GetClosestCreatureWithOptions(player, 10.0f, { .CreatureId = CreatureId, .IgnorePhases = true });
            if (!staticObject)
                return;

            staticObject->SummonPersonalClone(staticObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_freed_killcredit_set_them_free::HandleHitTarget, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

enum ETIShivarraData
{
    NPC_SEVIS_BRIGHTFLAME_SHIVARRA          = 99915,

    GOSSIP_MENU_SACRIFICE_PLAYER            = 19132,
    GOSSIP_MENU_SACRIFICE_SEVIS             = 19133,

    GOSSIP_OPTION_SACRIFICE_PLAYER          = 0,
    GOSSIP_OPTION_SACRIFICE_SEVIS           = 0,

    SAY_SEVIS_PLAYER_SACRIFICE              = 1,
    SAY_SEVIS_GET_SACRIFICED                = 2,

    ANIM_KIT_SWING_WEAPON                   = 8973,
    ANIM_KIT_KNEEL                          = 2312,
    ANIM_KIT_SALUTE                         = 3342,
    ANIM_KIT_ONESHOT_GET_HIT                = 881,

    SPELL_VISUAL_SACRIFICE_PLAYER           = 55406,

    PATH_SEVIS_GATEWAY_SHIVARRA             = 9991500,

    POINT_SEVIS_GATEWAY_SHIVARRA            = 1,

    SPELL_SACRIFICE_SEVIS                   = 196731,
    SPELL_SEVIS_SACRIFICE_ME                = 196735,
    SPELL_SEVIS_CHAOS_STRIKE                = 204317,
    SPELL_SEVIS_SOUL_MISSILE_02             = 191664,
    SPELL_SEVIS_KILLED_ME_AURA              = 203292,
    SPELL_TRIGGER_SHIVARRA_CONV_WHEN_DEAD   = 196866,

    ACTION_SACRIFICE_PLAYER                 = 1,
    ACTION_SACRIFICE_SEVIS,

    QUEST_SEVIS_SACRIFICE_TRACKER           = 40087,
};

Position const SevisBrightflameShivarraGatewayPosition = { 1587.9618f, 2543.091f, 62.18399f, 3.49967908f };

// 99915 - Sevis Brightflame (Shivarra Gateway)
struct npc_sevis_brightflame_shivarra_gateway : public ScriptedAI
{
    npc_sevis_brightflame_shivarra_gateway(Creature* creature) : ScriptedAI(creature), _soulMissileCounter(0) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player)
            return;

        if (!me->IsWithinDist(player, 10.f))
            return;

        if (player->GetQuestStatus(38765) != QUEST_STATUS_INCOMPLETE)
            return;

        // greet each player once per spawn
        if (_greetedPlayers.insert(player->GetGUID()).second)
            Talk(0, player);
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        if (menuId == GOSSIP_MENU_SACRIFICE_PLAYER && gossipListId == GOSSIP_OPTION_SACRIFICE_PLAYER)
        {
            CloseGossipMenuFor(player);
            player->CastSpell(nullptr, SPELL_SEVIS_SACRIFICE_ME, false);
            return true;
        }
        else if (menuId == GOSSIP_MENU_SACRIFICE_SEVIS && gossipListId == GOSSIP_OPTION_SACRIFICE_SEVIS)
        {
            CloseGossipMenuFor(player);
            player->CastSpell(me, SPELL_SACRIFICE_SEVIS, false);
            return true;
        }
        return false;
    }

    void DoAction(int32 param) override
    {
        switch (param)
        {
            case ACTION_SACRIFICE_PLAYER:
                SacrificePlayer();
                break;
            case ACTION_SACRIFICE_SEVIS:
                SacrificeSelf();
                break;
            default:
                break;
        }
    }

    void SacrificeSelf()
    {
        me->PlayOneShotAnimKitId(ANIM_KIT_ONESHOT_GET_HIT);
        Talk(SAY_SEVIS_GET_SACRIFICED, me);

        _scheduler.Schedule(1s, [this](TaskContext& task)
        {
            me->KillSelf();

            _soulMissileCounter = 0;
            task.Schedule(2s, [this](TaskContext& task)
            {
                DoCast(SPELL_SEVIS_SOUL_MISSILE_02);
                _soulMissileCounter++;

                if (_soulMissileCounter < 3)
                    task.Repeat(2s);
            });
        });
    }

    void SacrificePlayer()
    {
        me->DespawnOrUnsummon(22s);
        Talk(SAY_SEVIS_PLAYER_SACRIFICE, me);

        _scheduler.Schedule(1s, [this](TaskContext& task)
        {
            TempSummon* summon = me->ToTempSummon();
            if (!summon)
                return;

            Unit* summoner = summon->GetSummonerUnit();
            if (!summoner)
                return;

            me->GetMotionMaster()->MoveCloserAndStop(POINT_SEVIS_GATEWAY_SHIVARRA, summoner, 2.0f);

            task.Schedule(2s, [this, summonerGuid = summoner->GetGUID()](TaskContext& task)
            {
                me->SendPlaySpellVisualKit(SPELL_VISUAL_SACRIFICE_PLAYER, 4, 1000);
                me->SetAIAnimKitId(ANIM_KIT_SWING_WEAPON);
                DoCast(SPELL_SEVIS_CHAOS_STRIKE);

                // stefalwow: the sacrifice-the-player path kills the player (retail behaviour)
                if (Unit* summoner = ObjectAccessor::GetUnit(*me, summonerGuid))
                {
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_sevis_brightflame_shivarra_gateway: sacrifice-the-player kills {}", summoner->GetName());
                    summoner->KillSelf(false);
                }

                task.Schedule(2s, [this](TaskContext& task)
                {
                    me->SetAIAnimKitId(ANIM_KIT_KNEEL);

                    task.Schedule(5s, [this](TaskContext& task)
                    {
                        me->SetAIAnimKitId(ANIM_KIT_SALUTE);

                        task.Schedule(3s, [this](TaskContext& task)
                        {
                            me->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_SEVIS_MOUNT, 0, 0);
                            me->SetMountDisplayId(DISPLAY_ID_SEVIS_MOUNT);

                            task.Schedule(2s, [this](TaskContext const& /*task*/)
                            {
                                me->GetMotionMaster()->MovePath(PATH_SEVIS_GATEWAY_SHIVARRA, false);
                            });
                        });
                    });
                });
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    uint8 _soulMissileCounter;
    GuidUnorderedSet _greetedPlayers;
};

// EventID 47550
class event_sevis_sacrifice_player : public EventScript
{
public:
    event_sevis_sacrifice_player() : EventScript("event_sevis_sacrifice_player") { }

    void OnTrigger(WorldObject* /*object*/, WorldObject* invoker, uint32 /*eventId*/) override
    {
        if (Creature* creature = invoker->SummonCreature(NPC_SEVIS_BRIGHTFLAME_SHIVARRA, SevisBrightflameShivarraGatewayPosition, TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, invoker->GetGUID()))
        {
            if (Player* player = invoker->ToPlayer())
            {
                player->KilledMonsterCredit(NPC_SEVIS_BRIGHTFLAME_SHIVARRA);
                player->CastSpell(nullptr, SPELL_SEVIS_KILLED_ME_AURA, false);
            }
            creature->AI()->DoAction(ACTION_SACRIFICE_PLAYER);
        }
    }
};

// EventID 47549
class event_sevis_sacrifice_self : public EventScript
{
public:
    event_sevis_sacrifice_self() : EventScript("event_sevis_sacrifice_self") { }

    void OnTrigger(WorldObject* /*object*/, WorldObject* invoker, uint32 /*eventId*/) override
    {
        if (Creature* creature = invoker->SummonCreature(NPC_SEVIS_BRIGHTFLAME_SHIVARRA, SevisBrightflameShivarraGatewayPosition, TEMPSUMMON_TIMED_DESPAWN, 60s, 0, 0, invoker->GetGUID()))
        {
            if (Player* player = invoker->ToPlayer())
                player->KilledMonsterCredit(NPC_SEVIS_BRIGHTFLAME_SHIVARRA);
            creature->AI()->DoAction(ACTION_SACRIFICE_SEVIS);
        }
    }
};

// XX - Mardum - Trigger Conversation for Quest "Enter the Illidari: Shivarra"
struct at_enter_the_illidari_shivarra_conversation : AreaTriggerAI
{
    at_enter_the_illidari_shivarra_conversation(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || !player->HasAura(SPELL_SEVIS_KILLED_ME_AURA))
            return;

        player->CastSpell(nullptr, SPELL_TRIGGER_SHIVARRA_CONV_WHEN_DEAD, true);
    }
};

// 38765 - Enter the Illidari: Shivarra
class quest_enter_the_illidari_shivarra : public QuestScript
{
public:
    quest_enter_the_illidari_shivarra() : QuestScript("quest_enter_the_illidari_shivarra") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus == QUEST_STATUS_NONE)
        {
            player->RemoveActiveQuest(QUEST_SEVIS_SACRIFICE_TRACKER, false);
            player->RemoveRewardedQuest(QUEST_SEVIS_SACRIFICE_TRACKER);
        }
    }
};

enum GiveMeSightBeyondSightData
{
    QUEST_GIVE_ME_SIGHT_BEYOND_SIGHT    = 39262,

    KILLCREDIT_FACE_THE_CAVE            = 96437,
    KILLCREDIT_SPEAK_WITH_JAYCE         = 96436,

    GOSSIP_MENU_USE_SPECTRAL_SIGHT      = 19175,
    GOSSIP_OPTION_USE_SPECTRAL_SIGHT    = 0,

    SAY_JAYCE_USE_SPECTRAL_SIGHT        = 0,

    SPELL_DH_SPECTRAL_SIGHT             = 188501,
    SPELL_GIVE_ME_SIGHT_PERIODIC_AURA   = 191095,
    SPELL_GIVE_ME_SIGHT_PERIODIC_DUMMY  = 191097
};

Position const RockslideCavePosition = { 1237.1528f, 1642.6180f, 103.1518f, 5.8055872f };

// 191097 - Give Me Sight Beyond Sight: Periodic Trigger Dummy
class spell_give_me_sight_beyond_sight_periodic : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !player->HasAura(SPELL_DH_SPECTRAL_SIGHT))
            return;

        float angleToWall = player->GetAbsoluteAngle(RockslideCavePosition);
        float playerOrientation = player->GetOrientation();
        if (playerOrientation >= Position::NormalizeOrientation(angleToWall - float(M_PI) / 4) && playerOrientation <= Position::NormalizeOrientation(angleToWall + float(M_PI) / 4))
        {
            player->KilledMonsterCredit(KILLCREDIT_FACE_THE_CAVE);
            player->RemoveAurasDueToSpell(SPELL_GIVE_ME_SIGHT_PERIODIC_AURA);
            player->RemoveAurasDueToSpell(SPELL_GIVE_ME_SIGHT_PERIODIC_DUMMY);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_give_me_sight_beyond_sight_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

enum HiddenNoMoreData
{
    QUEST_HIDDEN_NO_MORE                = 39495,

    NPC_JAYCE_CRYPTIC_HOLLOW            = 96436,
    NPC_SHIVARRA_CRYPTIC_HOLLOW         = 96504,
    NPC_ROCKSLIDE_KILLCREDIT            = 98755,

    SAY_JAYCE_ATTACK_ILLIDARI           = 1,

    ACTION_HIDDEN_NO_MORE_EYEBEAM       = 1,
    ACTION_HIDDEN_NO_MORE_MOVE          = 2,

    SPELL_VISUAL_KIT_SHIVARRA_TELEPORT  = 43182,
    SPELL_VISUAL_KIT_SHIVARRA_TELEPORT2 = 43576,
    SPELL_VISUAL_KIT_SHIVARRA_TELEPORT3 = 45431,

    SPELL_ABANDON_HIDDEN_NO_MORE        = 194376,
    SPELL_COSMETIC_EYE_BEAM_01_FEMALE   = 200754,
    SPELL_COSMETIC_EYE_BEAM_01_MALE     = 194326
};

enum HiddenNoMorePaths
{
    POINT_JAYCE_DARKWEAVER_PREPARE_JUMP     = 1,
    POINT_JAYCE_DARKWEAVER_JUMP_TO_CAVE     = 2,

    PATH_JAYCE_DARKWEAVER_RUN_INTO_CAVE     = 9643600,

    PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_01     = 10178700,
    PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_02     = 10178701,
    PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_03     = 10178800,
    PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_04     = 10178900,
    PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_05     = 10179000,
    PATH_CRYPTIC_HOLLOW_COILSKAR_01         = 9650200,
    PATH_CRYPTIC_HOLLOW_COILSKAR_02         = 9650201,
    PATH_CRYPTIC_HOLLOW_COILSKAR_03         = 9650300,
    PATH_CRYPTIC_HOLLOW_ASHTONGUE_01        = 9650000,
    PATH_CRYPTIC_HOLLOW_ASHTONGUE_02        = 9650001,
    PATH_CRYPTIC_HOLLOW_ASHTONGUE_03        = 9650100
};

// 39495 - Hidden No More
class quest_hidden_no_more : public QuestScript
{
public:
    quest_hidden_no_more() : QuestScript("quest_hidden_no_more") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus == QUEST_STATUS_NONE)
        {
            player->CastSpell(nullptr, SPELL_ABANDON_HIDDEN_NO_MORE, true);
        }
    }
};

// 96436 - Jayce Darkweaver
struct npc_jayce_darkweaver_cryptic_hollow : public ScriptedAI
{
    npc_jayce_darkweaver_cryptic_hollow(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_HIDDEN_NO_MORE)
            me->SummonPersonalClone(me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player);
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        if (menuId == GOSSIP_MENU_USE_SPECTRAL_SIGHT && gossipListId == GOSSIP_OPTION_USE_SPECTRAL_SIGHT)
        {
            Talk(SAY_JAYCE_USE_SPECTRAL_SIGHT, player);
            player->KilledMonsterCredit(KILLCREDIT_SPEAK_WITH_JAYCE);
            player->CastSpell(player, SPELL_GIVE_ME_SIGHT_PERIODIC_AURA);
            player->CastSpell(player, SPELL_GIVE_ME_SIGHT_PERIODIC_DUMMY);
            CloseGossipMenuFor(player);
        }
        return true;
    }
};

struct HiddenNoMorePathDelay
{
    uint32 PathId;
    Milliseconds ActionDelay;
    Milliseconds MoveDelay;
};

std::unordered_map<std::string_view, HiddenNoMorePathDelay> HiddenNoMorePathMap = {
    { "CrypticHollowDh01",          { PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_01, 554ms, 2990ms } },
    { "CrypticHollowDh02",          { PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_02, 270ms, 1690ms } },
    { "CrypticHollowDh03",          { PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_03, 554ms, 1690ms } },
    { "CrypticHollowDh04",          { PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_04, 554ms, 2990ms } },
    { "CrypticHollowDh05",          { PATH_CRYPTIC_HOLLOW_DEMON_HUNTER_05, 402ms, 2990ms } },
    { "CrypticHollowCoilskar01",    { PATH_CRYPTIC_HOLLOW_COILSKAR_01, 0ms, 1521ms } },
    { "CrypticHollowCoilskar02",    { PATH_CRYPTIC_HOLLOW_COILSKAR_02, 0ms, 2024ms } },
    { "CrypticHollowCoilskar03",    { PATH_CRYPTIC_HOLLOW_COILSKAR_03, 0ms, 1521ms } },
    { "CrypticHollowAshtongue01",   { PATH_CRYPTIC_HOLLOW_ASHTONGUE_01, 0ms, 1521ms } },
    { "CrypticHollowAshtongue02",   { PATH_CRYPTIC_HOLLOW_ASHTONGUE_02, 0ms, 1521ms } },
    { "CrypticHollowAshtongue03",   { PATH_CRYPTIC_HOLLOW_ASHTONGUE_03, 0ms, 1521ms } },
};

constexpr Position JaycePrepareJump = { 1263.948f, 1632.9402f, 102.08563f };
constexpr Position JayceJumpPosition = { 1245.257f, 1639.049f, 101.223f };

// 96436 - Jayce Darkweaver
struct npc_jayce_darkweaver_cryptic_hollow_private : public ScriptedAI
{
    npc_jayce_darkweaver_cryptic_hollow_private(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        Player* player = me->GetDemonCreatorPlayer();
        if (!player)
            return;

        me->RemoveNpcFlag(NPCFlags(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER));
        me->CastSpell(nullptr, SPELL_COSMETIC_EYE_BEAM_01_MALE, false);

        Creature* shivarraObject = me->FindNearestCreatureWithOptions(25.0f, { .CreatureId = NPC_SHIVARRA_CRYPTIC_HOLLOW, .IgnorePhases = true });
        if (!shivarraObject)
            return;

        Creature* shivarraClone = shivarraObject->SummonPersonalClone(shivarraObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player);
        if (!shivarraClone)
            return;

        _scheduler.Schedule(4s, [this, shivarraGuid = shivarraClone->GetGUID()](TaskContext& task)
        {
            Creature* shivarraClone = ObjectAccessor::GetCreature(*me, shivarraGuid);
            if (!shivarraClone)
                return;

            shivarraClone->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_SHIVARRA_TELEPORT, 4, 2000);
            shivarraClone->SetEmoteState(EMOTE_STATE_READY_SPELL_OMNI);
            task.Schedule(3s, [this, shivarraGuid](TaskContext const& /*task*/)
            {
                Creature* shivarraClone = ObjectAccessor::GetCreature(*me, shivarraGuid);
                if (!shivarraClone)
                    return;

                shivarraClone->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST_OMNI);
                shivarraClone->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_SHIVARRA_TELEPORT2, 4, 1000);
                shivarraClone->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_SHIVARRA_TELEPORT3, 4, 2000);
                shivarraClone->DespawnOrUnsummon(1s);
            });
        });

        for (std::pair<std::string_view const, HiddenNoMorePathDelay>& npcPair : HiddenNoMorePathMap)
        {
            Creature* originalObject = me->FindNearestCreatureWithOptions(25.0f, { .StringId = npcPair.first, .IgnorePhases = true });
            if (!originalObject)
                continue;

            Creature* clone = originalObject->SummonPersonalClone(originalObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, me->GetDemonCreatorPlayer());
            if (!clone)
                continue;

            _cloneGuids.push_back(clone->GetGUID());
            clone->AI()->DoAction(ACTION_HIDDEN_NO_MORE_EYEBEAM);
        }
    }

    void OnChannelFinished(SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_COSMETIC_EYE_BEAM_01_MALE)
            return;

        Player* player = me->GetDemonCreatorPlayer();

        player->KilledMonsterCredit(NPC_ROCKSLIDE_KILLCREDIT);
        Talk(SAY_JAYCE_ATTACK_ILLIDARI);
        _scheduler.Schedule(1s, [this](TaskContext const& /*task*/)
        {
            me->GetMotionMaster()->MovePoint(POINT_JAYCE_DARKWEAVER_PREPARE_JUMP, JaycePrepareJump);
            for (ObjectGuid const& guid : _cloneGuids)
            {
                Creature* clone = ObjectAccessor::GetCreature(*me, guid);
                if (!clone)
                    continue;

                clone->AI()->DoAction(ACTION_HIDDEN_NO_MORE_MOVE);
            }
        });
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
            return;

        if (pointId == POINT_JAYCE_DARKWEAVER_PREPARE_JUMP)
            me->GetMotionMaster()->MoveJump(POINT_JAYCE_DARKWEAVER_JUMP_TO_CAVE, JayceJumpPosition, 20.0f, 4.0f);
        else if (pointId == POINT_JAYCE_DARKWEAVER_JUMP_TO_CAVE)
        {
            me->GetMotionMaster()->MovePath(PATH_JAYCE_DARKWEAVER_RUN_INTO_CAVE, false);
            me->DespawnOrUnsummon(5s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    std::vector<ObjectGuid> _cloneGuids;
};

CreatureAI* JayceDarkweaverCrypticHollowAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_jayce_darkweaver_cryptic_hollow_private(creature);
    return new npc_jayce_darkweaver_cryptic_hollow(creature);
}

struct npc_basic_hidden_no_more_private : public ScriptedAI
{
    npc_basic_hidden_no_more_private(Creature* creature) : ScriptedAI(creature) { }

    HiddenNoMorePathDelay const* GetPathDelay()
    {
        if (HiddenNoMorePathDelay const* pathDelay = Trinity::Containers::MapGetValuePtr(HiddenNoMorePathMap, me->GetStringId(StringIdType::Spawn)))
            return pathDelay;
        return nullptr;
    }

    void DoAction(int32 param) override
    {
        HiddenNoMorePathDelay const* pathDelay = GetPathDelay();
        if (!pathDelay)
            return;

        switch (param)
        {
            case ACTION_HIDDEN_NO_MORE_MOVE:
            {
                _scheduler.Schedule(pathDelay->MoveDelay, [this, pathDelay](TaskContext const& /*task*/)
                {
                    me->GetMotionMaster()->MovePath(pathDelay->PathId, false);
                    me->DespawnOrUnsummon(6s);
                });
                break;
            }
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

protected:
    TaskScheduler _scheduler;
};

CreatureAI* BasicHiddenNoMoreAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_basic_hidden_no_more_private(creature);
    return nullptr; // defer to normal AI selection
}

// 101787 - Demon Hunter
// 101788 - Demon Hunter
// 101789 - Demon Hunter
// 101790 - Demon Hunter
struct npc_demon_hunter_hidden_no_more_private : public npc_basic_hidden_no_more_private
{
    npc_demon_hunter_hidden_no_more_private(Creature* creature) : npc_basic_hidden_no_more_private(creature) { }

    void DoAction(int32 param) override
    {
        HiddenNoMorePathDelay const* pathDelay = GetPathDelay();
        if (!pathDelay)
            return;

        switch (param)
        {
            case ACTION_HIDDEN_NO_MORE_EYEBEAM:
            {
                _scheduler.Schedule(pathDelay->ActionDelay, [this](TaskContext const& /*task*/)
                {
                    me->CastSpell(me, (me->GetGender() == GENDER_FEMALE ? SPELL_COSMETIC_EYE_BEAM_01_FEMALE : SPELL_COSMETIC_EYE_BEAM_01_MALE), false);
                });
                break;
            }
            case ACTION_HIDDEN_NO_MORE_MOVE:
            {
                me->SetAIAnimKitId(ANIM_DH_RUN);
                _scheduler.Schedule(pathDelay->MoveDelay, [this, pathDelay](TaskContext const& /*task*/)
                {
                    me->GetMotionMaster()->MovePath(pathDelay->PathId, false);
                    me->DespawnOrUnsummon(6s);
                });
                break;
            }
            default:
                break;
        }
    }
};

CreatureAI* DemonHunterHiddenNoMoreAISelector(Creature* creature)
{
    if (creature->IsPrivateObject())
        return new npc_demon_hunter_hidden_no_more_private(creature);
    return nullptr; // defer to normal AI selection
}

enum FelLordCazaData
{
    // Text
    SAY_FEL_LORD_CAZA_AGGRO                 = 0,
    SAY_FEL_LORD_CAZA_THROW_AXE             = 1,
    SAY_FEL_LORD_CAZA_DEATH                 = 2,

    // Spells
    SPELL_FEL_LORD_CAZA_SWEEPING_SLASH      = 197002,
    SPELL_FEL_LORD_CAZA_FEL_INFUSION        = 197180,
    SPELL_FEL_LORD_CAZA_VIOLENT_FEL_ENERGY  = 196989,
    SPELL_FEL_LORD_CAZA_THROW_AXE_JUMP      = 196875,
    SPELL_FEL_LORD_CAZA_THROW_AXE_MISSILE   = 196876,
    SPELL_FEL_LORD_CAZA_THROW_AXE_KNOCKBACK = 196955,
    SPELL_FEL_LORD_CAZA_DIES                = 210101,
    SPELL_FEL_LORD_CAZA_KILL_CREDIT         = 210104,
    SPELL_FEL_LORD_CAZA_TAKING_POWER        = 210105,
    SPELL_AREATRIGGER_DUMMY_FEL_LORD_CAZA   = 197471, // Serverside

    // Events
    EVENT_CAZA_SWEEPING_SLASH               = 1,
    EVENT_CAZA_FEL_INFUSION,
    EVENT_CAZA_THROW_AXE_JUMP,

    NPC_FEL_LORD_CAZA                       = 96441,

    DATA_CAZA_AXE_TARGET_GUID               = 0,

    ACTION_CAZA_AXE_RETRIEVED               = 0,
};

// 96441 - Fel Lord Caza
struct npc_fel_lord_caza_cryptic_hollow : public ScriptedAI
{
    npc_fel_lord_caza_cryptic_hollow(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* who) override
    {
        Talk(SAY_FEL_LORD_CAZA_AGGRO);
        _events.ScheduleEvent(EVENT_CAZA_SWEEPING_SLASH, 6s);
        _events.ScheduleEvent(EVENT_CAZA_FEL_INFUSION, 11s);
        _events.ScheduleEvent(EVENT_CAZA_THROW_AXE_JUMP, 23s);

        if (Player* player = who->ToPlayer())
            if (player->IsActiveQuest(39495)) // Hidden No More
                player->CastSpell(player, 191668); // Summon Coilskar guardian
    }

    void Reset() override
    {
        _events.Reset();
        _axeTarget = ObjectGuid::Empty;
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_FEL_LORD_CAZA_DEATH);
        DoCastSelf(SPELL_FEL_LORD_CAZA_DIES);

        for (ObjectGuid tapperGUID : me->GetTapList())
        {
            if (Player* tapper = ObjectAccessor::GetPlayer(*me, tapperGUID))
                tapper->CastSpell(tapper, SPELL_FEL_LORD_CAZA_KILL_CREDIT, false);
        }
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_FEL_LORD_CAZA_THROW_AXE_MISSILE)
            me->SetReactState(REACT_AGGRESSIVE);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_AREATRIGGER_DUMMY_FEL_LORD_CAZA && target->GetTypeId() == TYPEID_PLAYER && !me->IsInCombat())
            me->AI()->AttackStart(target->ToUnit());
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CAZA_SWEEPING_SLASH:
                    DoCastVictim(SPELL_FEL_LORD_CAZA_SWEEPING_SLASH);
                    break;
                case EVENT_CAZA_FEL_INFUSION:
                    DoCast(SPELL_FEL_LORD_CAZA_FEL_INFUSION);
                    break;
                case EVENT_CAZA_THROW_AXE_JUMP:
                    Talk(SAY_FEL_LORD_CAZA_THROW_AXE);
                    me->SetReactState(REACT_PASSIVE);
                    DoCast(SPELL_FEL_LORD_CAZA_THROW_AXE_JUMP);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    void DoAction(int32 param) override
    {
        if (param != ACTION_CAZA_AXE_RETRIEVED)
            return;

        _events.ScheduleEvent(EVENT_CAZA_FEL_INFUSION, 400ms);
        _events.ScheduleEvent(EVENT_CAZA_SWEEPING_SLASH, 8500ms);
        _events.ScheduleEvent(EVENT_CAZA_THROW_AXE_JUMP, 12000ms);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != DATA_CAZA_AXE_TARGET_GUID)
            return;

        _axeTarget = guid;
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        if (id != DATA_CAZA_AXE_TARGET_GUID)
            return ObjectGuid::Empty;

        return _axeTarget;
    }

private:
    EventMap _events;
    ObjectGuid _axeTarget;
};

// ID - 169
struct at_fel_lord_caza_intro : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->IsGameMaster())
            return;

        Creature* caza = player->FindNearestCreature(NPC_FEL_LORD_CAZA, 100.0f);
        if (!caza || caza->isDead())
            return;

        // This should have a cooldown of 2 minutes
        caza->CastSpell(player, SPELL_AREATRIGGER_DUMMY_FEL_LORD_CAZA, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// 197180 - Fel Infusion
// ID - 5315
struct at_fel_lord_caza_fel_infusion : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        caster->CastSpell(unit, SPELL_FEL_LORD_CAZA_VIOLENT_FEL_ENERGY, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// 196959 - Throw Axe
// ID - 5295
struct at_fel_lord_caza_throw_axe_knockback : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(at->GetSpellId(), DIFFICULTY_NONE);
        if (!spellInfo)
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        Unit* axeTarget = ObjectAccessor::GetUnit(*at, caster->GetAI()->GetGUID(DATA_CAZA_AXE_TARGET_GUID));
        if (!axeTarget)
            return;

        Position destPos = at->GetFirstCollisionPosition(spellInfo->GetMaxRange(false, caster), at->GetRelativeAngle(axeTarget));
        PathGenerator path(at);

        path.CalculatePath(destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), false);

        at->InitSplines(path.GetPath());
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_FEL_LORD_CAZA_THROW_AXE_KNOCKBACK, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// 196889 - Throw Axe
class spell_fel_lord_caza_throwing_axe_selector : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject* target) -> bool
        {
            return GetCaster()->GetDistance(target) <= 25.0f;
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit()->GetPosition(), SPELL_FEL_LORD_CAZA_THROW_AXE_MISSILE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        GetCaster()->SetFacingToObject(GetHitUnit());
        GetCaster()->GetAI()->SetGUID(GetHitUnit()->GetGUID(), DATA_CAZA_AXE_TARGET_GUID);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_fel_lord_caza_throwing_axe_selector::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_fel_lord_caza_throwing_axe_selector::HandleHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 210103 - (Serverside/Non-DB2) Hidden No More: Fel Lord Caza Dies 02
class spell_fel_lord_caza_dies_02 : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FEL_LORD_CAZA_TAKING_POWER });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* target = GetHitUnit();
        target->CastSpell(target, SPELL_FEL_LORD_CAZA_TAKING_POWER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_fel_lord_caza_dies_02::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 196892 - Disarmed
class spell_fel_lord_caza_disarmed : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->GetAI()->DoAction(ACTION_CAZA_AXE_RETRIEVED);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_fel_lord_caza_disarmed::AfterRemove, EFFECT_0, SPELL_AURA_MOD_MELEE_HASTE_NO_REGEN, AURA_EFFECT_HANDLE_REAL);
    }
};

enum BeforeWereOverrunData
{
    // Spells
    SPELL_BELIASH_SHADOW_BLAZE          = 195401,
    SPELL_BELIASH_SHADOW_BOLT_VOLLEY    = 196403,
    SPELL_BELIASH_SHADOW_RETREAT        = 196625,

    // Events
    EVENT_BELIASH_SHADOW_BLAZE          = 1,
    EVENT_BELIASH_SHADOW_BOLT_VOLLEY,
    EVENT_BELIASH_SHADOW_RETREAT,

    NPC_BELIASH_KILL_CREDIT             = 106003
};

// 93221 - Doom Commander Beliash
struct npc_doom_commander_beliash : public ScriptedAI
{
    npc_doom_commander_beliash(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BELIASH_SHADOW_BOLT_VOLLEY, 8s);
        _events.ScheduleEvent(EVENT_BELIASH_SHADOW_BLAZE, 10s);
        _events.ScheduleEvent(EVENT_BELIASH_SHADOW_RETREAT, 12s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // 'Beliash slain & power taken': every player that tapped him gets the credit
        for (ObjectGuid tapperGUID : me->GetTapList())
            if (Player* tapper = ObjectAccessor::GetPlayer(*me, tapperGUID))
                tapper->KilledMonsterCredit(NPC_BELIASH_KILL_CREDIT);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BELIASH_SHADOW_BLAZE:
                    DoCastVictim(SPELL_BELIASH_SHADOW_BLAZE);
                    _events.Repeat(10s);
                    break;
                case EVENT_BELIASH_SHADOW_BOLT_VOLLEY:
                    DoCastSelf(SPELL_BELIASH_SHADOW_BOLT_VOLLEY);
                    _events.Repeat(8s);
                    break;
                case EVENT_BELIASH_SHADOW_RETREAT:
                    DoCastSelf(SPELL_BELIASH_SHADOW_RETREAT);
                    _events.Repeat(12s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

enum FelSecretsData
{
    PLAYERCHOICE_RESPONSE_FEL_SECRETS_HAVOC     = 478,
    PLAYERCHOICE_RESPONSE_FEL_SECRETS_VENGEANCE = 479,

    SPELL_FEL_SECRETS_HAVOC_CHOSEN              = 194939, // kill credit 99071 + completes tracking quest 39517
    SPELL_FEL_SECRETS_VENGEANCE_CHOSEN          = 194940  // kill credit 99071 + completes tracking quest 39518
};

// 231 - Fel Secrets (quest 40051, sent by spell 194938 from the Tome of Fel Secrets)
class playerchoice_fel_secrets : public PlayerChoiceScript
{
public:
    playerchoice_fel_secrets() : PlayerChoiceScript("playerchoice_fel_secrets") { }

    void OnResponse(WorldObject* /*object*/, Player* player, PlayerChoice const* /*choice*/, PlayerChoiceResponse const* response, uint16 /*clientIdentifier*/) override
    {
        uint32 chosenSpell = 0;
        ChrSpecialization spec = ChrSpecialization::None;
        switch (response->ResponseId)
        {
            case PLAYERCHOICE_RESPONSE_FEL_SECRETS_HAVOC:
                chosenSpell = SPELL_FEL_SECRETS_HAVOC_CHOSEN;
                spec = ChrSpecialization::DemonHunterHavoc;
                break;
            case PLAYERCHOICE_RESPONSE_FEL_SECRETS_VENGEANCE:
                chosenSpell = SPELL_FEL_SECRETS_VENGEANCE_CHOSEN;
                spec = ChrSpecialization::DemonHunterVengeance;
                break;
            default:
                return;
        }

        player->CastSpell(player, chosenSpell, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        if (ChrSpecializationEntry const* specEntry = sChrSpecializationStore.LookupEntry(AsUnderlyingType(spec)))
            player->ActivateTalentGroup(specEntry);
    }
};

enum TheKeystoneData
{
    QUEST_THE_KEYSTONE                  = 38728,

    NPC_KORVAS_BLOODTHORN_FEL_HAMMER    = 98712,
    NPC_JACE_DARKWEAVER_FEL_HAMMER      = 97959,
    NPC_KAYN_SUNFURY_FEL_HAMMER         = 97244,
    NPC_ALLARI_THE_SOULEATER_FEL_HAMMER = 97962,
    NPC_BROOD_QUEEN_TYRANNA_FEL_HAMMER  = 93802,

    SAY_CYANA_SECURE_EXIT_PORTAL        = 0,
    SAY_CYANA_KAYN_LAUNCHED_ATTACK      = 1
};

// 97297 - Cyana Nightglaive (Fel Hammer)
// On accepting "The Keystone" she talks, then the Fel Hammer Illidari engage Brood Queen Tyranna.
struct npc_cyana_nightglaive_fel_hammer : public ScriptedAI
{
    npc_cyana_nightglaive_fel_hammer(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_THE_KEYSTONE)
            return;

        Talk(SAY_CYANA_SECURE_EXIT_PORTAL, player);
        TC_LOG_DEBUG("scripts.ai.mardum", "npc_cyana_nightglaive_fel_hammer: {} accepted quest {}, text {}", player->GetName(), QUEST_THE_KEYSTONE, SAY_CYANA_SECURE_EXIT_PORTAL);

        ObjectGuid playerGuid = player->GetGUID();
        _scheduler.Schedule(5s, [this, playerGuid](TaskContext const& /*task*/)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
            {
                Talk(SAY_CYANA_KAYN_LAUNCHED_ATTACK, player);
                TC_LOG_DEBUG("scripts.ai.mardum", "npc_cyana_nightglaive_fel_hammer: text {} to {}", SAY_CYANA_KAYN_LAUNCHED_ATTACK, player->GetName());
            }
        });
        // Item 883: the Fel Hammer Illidari engage Tyranna on her aggro (npc_brood_queen_tyranna), not here.
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};


// ============================================================================================================
// Mardum (map 1481) assault, Foul Creche, Fel Hammer and keystone scripts - targeted port of stefalwow 561180f3bb
// (src/server/scripts/Custom/World/BrokenIsles/Mardum). Kept from ours instead: npc_doom_commander_beliash
// (tap-list credit), npc_cyana_nightglaive_fel_hammer, playerchoice_fel_secrets. Every "Port fix:" comment marks
// a change from the stefalwow source.
// ============================================================================================================
namespace Scripts::BrokenIsles::Mardum
{


    namespace Creatures
    {
        inline constexpr uint32 KaynSunfury = 98229;
        inline constexpr uint32 SevisBrightflameAshtongue = 99916;
        inline constexpr uint32 FelSpreader = 97142;
        inline constexpr uint32 FirstFelSpreader = 97154;
        inline constexpr uint32 LegionCommunicator1 = 102223;
        inline constexpr uint32 LegionCommunicator2 = 102224;
        inline constexpr uint32 CyanaNightglaive    = 94377;
        inline constexpr uint32 BelathDawnblade     = 94400;
        inline constexpr uint32 SevisBrightflameCoilskar = 99917;
        inline constexpr uint32 MannethrelDarkstar  = 93230;
        inline constexpr uint32 IzalWhitemoon       = 93117;
        inline constexpr uint32 AshtongueMystic     = 99914;
        inline constexpr uint32 ELMGeneralPurposeBunny = 24021;
        inline constexpr uint32 JaceDarkweaver      = 93759;
        inline constexpr uint32 CoilskarSeaCaller   = 96884;
        inline constexpr uint32 ShivarraDestroyer   = 96888;
        inline constexpr uint32 DoomCommanderBeliash = 93221;
        inline constexpr uint32 QueenTyranna        = 95048; // RP version beside Beliash; 93802 is the boss at the Seat of Command
        inline constexpr uint32 BeliashKillCredit   = 106003;
        inline constexpr uint32 LegionDevastator    = 100161;
        inline constexpr uint32 LegionCommandCenter = 98191;
        inline constexpr uint32 FelCannon           = 99003; // summoned by spell 194781 (triggered by 194783)
        // "Stop the Bombardment" (38727) - Illidari Banner sabotage
        inline constexpr uint32 AshtongueStalker       = 96562; // trigger, Banner Doom Fortress
        inline constexpr uint32 PriestessOfDementia    = 96564; // trigger, Banner Forge of Corruption
        inline constexpr uint32 CoilskarHarpooner      = 96561; // trigger, Banner Soul Engine
        inline constexpr uint32 DevastatorDoomFortress      = 96732;
        inline constexpr uint32 DevastatorForgeOfCorruption = 96731;
        inline constexpr uint32 DevastatorSoulEngine        = 93762;
        inline constexpr uint32 BannerKillCreditDoomFortress      = 96734;
        inline constexpr uint32 BannerKillCreditForgeOfCorruption = 96733;
        inline constexpr uint32 BannerKillCreditSoulEngine        = 96692;
        // "Their Numbers Are Legion" (38819)
        inline constexpr uint32 DoomFortressStabilizer     = 101947;
        inline constexpr uint32 FirstStabilizerKillCredit  = 97409;
        inline constexpr uint32 SpireOfWoeFire             = 101318;
        inline constexpr uint32 SpireOfWoeFire2            = 101321;
        inline constexpr uint32 SpireOfWoeBunny            = 101320;
        inline constexpr uint32 OverseerBrutarg            = 97057;
        inline constexpr uint32 CountNefarious             = 97058;
        inline constexpr uint32 WellOfSouls                = 102916;
        inline constexpr uint32 GeneralVolroth             = 97370;
        inline constexpr uint32 CoilskarMyrmidon           = 96502; // Volroth captive
        inline constexpr uint32 CoilskarSeaCallerCaptive   = 96503; // Volroth captive
        inline constexpr uint32 SummonedAshtongueStalker   = 96877; // player companion summoned by 191662
        inline constexpr uint32 WoundedDemonHunter         = 100549;
        inline constexpr uint32 WoundedDemonHunter2        = 100545;
        inline constexpr uint32 CreditWoundedDemonHunter   = 97395;
        inline constexpr uint32 KorvasBloodthorn           = 98711;
        inline constexpr uint32 Prolifica                  = 98986;
        inline constexpr uint32 FelGeyser                  = 100257;
        inline constexpr uint32 LadyStheno                 = 97676;
        inline constexpr uint32 VileSoulmaster             = 102724;
        inline constexpr uint32 VileSoulmaster2            = 97014;
        inline constexpr uint32 BurningSoulstalker         = 96278;
        // "On Felbat Wings" (39663) - Illidari Foothold versions
        inline constexpr uint32 KaynFoothold   = 93127;
        inline constexpr uint32 CyanaFoothold  = 96420;
        inline constexpr uint32 KorvasFoothold = 99045;
        inline constexpr uint32 AllariFoothold = 96655;
        // "The Keystone" (38728) - Fel Hammer versions
        inline constexpr uint32 CyanaFelHammer   = 97297;
        inline constexpr uint32 KorvasFelHammer  = 98712;
        inline constexpr uint32 JaceFelHammer    = 97959;
        inline constexpr uint32 KaynFelHammer    = 97244;
        inline constexpr uint32 AllariFelHammer  = 97962;
        inline constexpr uint32 BroodQueenTyranna = 93802; // boss on the Fel Hammer; QueenTyranna (95048) is the Beliash RP version
        inline constexpr uint32 SkitteringBroodling = 100333;
        inline constexpr uint32 TyrannasSpawn       = 100334;
        inline constexpr uint32 KeystoneKillCredit  = 101760;
        inline constexpr uint32 KaynKeystone        = 97303;
        inline constexpr uint32 KeystoneFelBeamBunny    = 23837;  // ELM General Purpose Bunny (phase 0 pair beside the keystone)
        inline constexpr uint32 KeystoneActivatedCredit = 100651;
    }

    namespace Factions
    {
        inline constexpr uint32 Illidari = 2843; // friendly faction for freed Illidari
    }

    namespace Maps
    {
        inline constexpr uint32 Mardum = 1481;
    }

    namespace Areas
    {
        inline constexpr uint32 DespairRidge = 7741;
        inline constexpr uint32 MoltenShore  = 7740;
    }

    namespace GameObjects
    {
        inline constexpr uint32 LegionCommunicator1 = 244439;
        inline constexpr uint32 LegionCommunicator2 = 244440;
        inline constexpr uint32 BannerDoomFortress      = 243968;
        inline constexpr uint32 BannerForgeOfCorruption = 243967;
        inline constexpr uint32 BannerSoulEngine        = 243965;
        inline constexpr uint32 SpireStabilizer         = 245995;
        inline constexpr uint32 CylinderCollision       = 246280;
        inline constexpr uint32 SecretTome              = 245169;
        inline constexpr uint32 SargeriteKeystone       = 245728;
        inline constexpr uint32 FelPortal               = 244466;
    }

    namespace Positions
    {
        inline constexpr Position SargeriteKeystone = { 1629.44f, 1414.21f, 210.363f, 0.f };
    }

    namespace Scenes
    {
        inline constexpr uint32 TheInvasionBeginsBannerPlanted = 1116;
    }

    namespace Quests
    {
        inline constexpr uint32 TheInvasionBegins         = 40077;
        inline constexpr uint32 EnterTheIllidariAshtongue = 40378;
        inline constexpr uint32 EnterTheIllidariCoilskar  = 40379;
        inline constexpr uint32 EnterTheIllidariShivarra  = 38765;
        inline constexpr uint32 AssaultOnMardum           = 39279;
        inline constexpr uint32 SetThemFree               = 38759;
        inline constexpr uint32 EyeOnThePrize             = 39049;
        inline constexpr uint32 MeetingWithTheQueen       = 39050;
        inline constexpr uint32 BeforeWereOverun          = 38766;
        inline constexpr uint32 SevisSacrificeTracker     = 40087;
        inline constexpr uint32 StopTheBombardment        = 38727;
        inline constexpr uint32 TheirNumbersAreLegion     = 38819;
        inline constexpr uint32 IntoTheFoulCreche         = 38725;
        inline constexpr uint32 TheImpMothersTome         = 40222;
        inline constexpr uint32 OnFelbatWings             = 39663;
        inline constexpr uint32 TheKeystone               = 38728;
        inline constexpr uint32 ReturnToTheBlackTemple    = 38729;
    }

    namespace Objectives
    {
        inline constexpr uint32 FelSpreaderDestroyed      = 279930; // quest 39279
        inline constexpr uint32 LegionCommunicator1       = 281333; // quest 39279
        inline constexpr uint32 LegionCommunicator2       = 281334; // quest 39279
        inline constexpr uint32 SoulSacrificed            = 280770; // quest 40379
        inline constexpr uint32 CoilskarForces            = 280771; // quest 40379
        inline constexpr uint32 FirstStabilizerDestroyed  = 280006; // quest 38819
        inline constexpr uint32 KeystoneMakeYourWayDownstairs = 278675; // quest 38728 - the Tyranna (93802) kill objective; gates the downstairs credit
        inline constexpr uint32 KeystoneFindTheWayDownstairs  = 281206; // quest 38728 - 101760 'Find the way downstairs'
    }

    namespace Spells
    {
        inline constexpr uint32 DestroyingFelSpreader  = 191827;
        inline constexpr uint32 FelSpreaderExplosion   = 199617;
        inline constexpr uint32 AshtongueMysticSacrifice = 196724;
        inline constexpr uint32 PermanentFeignDeath    = 159474;
        inline constexpr uint32 ShivarraSoulMissiles02 = 191664;
        inline constexpr uint32 FelChannelling         = 188485;
        inline constexpr uint32 SummonCoilskarSeaCaller  = 191668;
        inline constexpr uint32 SeaCallerLightningBolt   = 197745;
        inline constexpr uint32 SeaCallerHealingWave     = 197744;
        inline constexpr uint32 ShadowBlaze              = 195401;
        inline constexpr uint32 ShadowBoltVolley         = 196403;
        inline constexpr uint32 ShadowRetreat            = 196625;
        inline constexpr uint32 BroodQueenTyrannaTeleport = 188658;
        inline constexpr uint32 TheKeystoneQuestCompletion = 193387; // 'The Keystone: Quest Completion - Play Metamorphosis Scene'
        inline constexpr uint32 KeystoneFelBeam            = 189952;
        inline constexpr uint32 BackToBlackTemple          = 192140;
        inline constexpr uint32 TeleportVaultOfWardens     = 205395;
        inline constexpr uint32 FelBombardment         = 194689;
        inline constexpr uint32 CommandCenterFelBeam   = 194783; // instant self-cast, triggers 194781 (Fel Cannon summon)
        inline constexpr uint32 CommandCenterFelBeamChannel = 194810; // 5s channel on the summoned Fel Cannon
        inline constexpr uint32 FelBeamDamage            = 194811; // self-cast by units inside areatrigger 5127
        inline constexpr uint32 AcidSpit               = 198163;
        inline constexpr uint32 StopBombardmentDevastator = 191454;
        inline constexpr uint32 StopBombardmentKnockback  = 198908;
        inline constexpr uint32 DestroyingStabilizer      = 201112;
        inline constexpr uint32 StabilizerFelExplosion    = 202948;
        inline constexpr uint32 SpireOfWoeFelBeam         = 199707;
        inline constexpr uint32 BrutargCharge                  = 198497;
        inline constexpr uint32 BrutargEquipSword              = 198573;
        inline constexpr uint32 BrutargMeatGrinder             = 198518;
        inline constexpr uint32 BrutargDizzy                   = 198524;
        inline constexpr uint32 SummonShivarraDestroyer        = 191671;
        inline constexpr uint32 SummonMatronMotherMalevolence  = 203369;
        inline constexpr uint32 WoundedDemonHunterRescue       = 192262;
        inline constexpr uint32 NefariousVampiricCleave        = 198894;
        inline constexpr uint32 NefariousCarrionStorm          = 198947;
        inline constexpr uint32 NefariousCarrionStormVisual    = 199032;
        inline constexpr uint32 NefariousCarrionStormAura      = 199035; // applied by AT 10195
        inline constexpr uint32 NefariousFelShield             = 191170; // 199103;
        inline constexpr uint32 WellOfSoulsOpening             = 198185;
        inline constexpr uint32 NefariousTorrentOfSouls        = 192714;
        inline constexpr uint32 NefariousTorrentOfSoulsBeam    = 192715;
        inline constexpr uint32 IllidariReinforcements         = 191466; // periodic dummy, summons one of the 3 Illidari helpers in combat
        inline constexpr uint32 SummonAshtongueStalker         = 191662;
        inline constexpr uint32 VolrothBurnWithin              = 197749;
        inline constexpr uint32 VolrothFelBreath               = 197750;
        inline constexpr uint32 ProlificaFelGeyser             = 197217;
        inline constexpr uint32 ProlificaGaseousBreath         = 197240;
        inline constexpr uint32 CoilskarThrowSpear             = 198723;
        inline constexpr uint32 SthenoAqueousShield            = 201268;
        inline constexpr uint32 FelSecretsHavocChosen          = 194939;
        inline constexpr uint32 FelSecretsVengeanceChosen      = 194940;
        inline constexpr uint32 QueensBite                     = 197486;
        inline constexpr uint32 BroodSwarm                     = 197627;
        inline constexpr uint32 IntoTheShadows                 = 197414;
    }

    namespace Conversations
    {
        inline constexpr uint32 FelSpreaderDestroyed       = 581;
        inline constexpr uint32 LegionCommunicatorReport1  = 558;
        inline constexpr uint32 LegionCommunicatorReport2  = 583;
        inline constexpr uint32 DoomCommanderBeliash       = 531;
        inline constexpr uint32 FelBombardments            = 747;
        inline constexpr uint32 IllidariFoothold           = 569;
        inline constexpr uint32 KingVorasDeath             = 567;
        inline constexpr uint32 DoomFortressStabilizer     = 573;
        inline constexpr uint32 CountNefarious             = 576;
        inline constexpr uint32 ProlificaDeath             = 585;
    }

    namespace PlayerChoices
    {
        // PlayerChoice 231 - Fel Secrets (quest 40051) - ResponseIds
        inline constexpr uint32 FelSecretsHavocResponse     = 478;
        inline constexpr uint32 FelSecretsVengeanceResponse = 479;
    }

    namespace Movies
    {
        // Movie.db2 IDs played by SPELL_EFFECT_PLAY_MOVIE
        inline constexpr uint32 BackToBlackTemple = 471; // triggered by spell 192140
    }

    namespace CreatureText
    {
        // Kayn Sunfury (98229) - creature_text GroupIDs (Mardum_CreatureText.sql)
        inline constexpr uint8 KaynFindKeystone    = 2; // 'Cyana, Jace, Allari... find the keystone.'
        inline constexpr uint8 KaynActivateGateway = 3; // 'Now, let's see about activating that gateway.'

        // Sevis Brightflame (99916) - creature_text GroupID
        inline constexpr uint8 SevisAshtongueGreeting = 0;

        // Cyana Nightglaive (94377) - creature_text GroupID
        inline constexpr uint8 CyanaCaptiveGreeting = 0;

        // Belath Dawnblade (94400) - creature_text GroupID
        inline constexpr uint8 BelathCaptiveGreeting = 0;

        // Mannethrel Darkstar (93230) - creature_text GroupID
        inline constexpr uint8 MannethrelCaptiveGreeting = 0;

        // Izal Whitemoon (93117) - creature_text GroupID
        inline constexpr uint8 IzalCaptiveGreeting = 0;

        // Sevis Brightflame (99917) - creature_text GroupIDs
        inline constexpr uint8 SevisCoilskarGreeting = 0;
        inline constexpr uint8 SevisCoilskarFollowUp = 1;

        // Jace Darkweaver (93759) - creature_text GroupIDs (Mardum_CreatureText.sql)
        inline constexpr uint8 JaceEyeOnThePrizeGreeting    = 0; // 'I sense greater power within you...'
        inline constexpr uint8 JaceMeetingWithTheQueenAccept = 1; // 'Use the crucible to complete the ritual.'
        inline constexpr uint8 JaceBeforeWereOverunAccept = 2; // 'Beliash is protected by...'
        inline constexpr uint8 JaceBeforeWereOverunAccept2 = 3; // 'Good luck, $n. I'll see you up in the volcano.'

        // Coilskar Sea-Caller (96884) - creature_text GroupIDs
        inline constexpr uint8 SeaCallerGreeting = 0; // 'Lady S'theno requested I join you.'

        // Doom Commander Beliash (93221) - creature_text GroupID
        inline constexpr uint8 BeliashAggro = 0; // 'They will die.'
        inline constexpr uint8 BeliashAggro2 = 1; // 'You wont survive'

        // Brood Queen Tyranna (95048) - creature_text GroupID
        inline constexpr uint8 QueenTyrannaAggro = 0;

        // King Voras (97059) - creature_text GroupIDs
        inline constexpr uint8 VorasAggro      = 0; // 'Want your little, broken draenei back?'
        inline constexpr uint8 VorasLowHealth  = 1; // 'My queen's brood will hatch soon.'
        inline constexpr uint8 VorasDeathEmote = 2; // 'Nearby [Spider Eggs] will hatch soon if not destroyed!'
        inline constexpr uint8 VorasDeath      = 3; // 'They've slain me, my queen...'

        // Overseer Brutarg (97057) - creature_text GroupIDs
        inline constexpr uint8 BrutargAggro      = 0;
        inline constexpr uint8 BrutargEquipSword = 1;
        inline constexpr uint8 BrutargDeath      = 2;

        // Wounded Demon Hunter (100549) - creature_text GroupID
        inline constexpr uint8 WoundedDemonHunterAwakened = 0;

        // Count Nefarious (97058) - creature_text GroupIDs
        inline constexpr uint8 NefariousAggro              = 0;
        inline constexpr uint8 NefariousCarrionAfterCast   = 1;
        inline constexpr uint8 NefariousCarrionBeforeCast  = 2;

        // General Volroth (97370) - creature_text GroupIDs
        inline constexpr uint8 VolrothAggro      = 0;
        inline constexpr uint8 VolrothBurnWithin = 1;
        inline constexpr uint8 VolrothDeath      = 2;
        inline constexpr uint8 VolrothCaptiveReleased = 0; // PLACEHOLDER: captive creature_text GroupID

        // Kor'vas Bloodthorn (98711) - creature_text GroupIDs
        inline constexpr uint8 KorvasImpMothersTomeAccept  = 0;
        inline constexpr uint8 KorvasImpMothersTomeAccept2 = 1;

        // Prolifica (98986) - creature_text GroupIDs
        inline constexpr uint8 ProlificaAggro     = 0;
        inline constexpr uint8 ProlificaLowHealth = 1;
        inline constexpr uint8 ProlificaDeath     = 2;

        // Lady S'theno (97676) - creature_text GroupIDs
        inline constexpr uint8 SthenoGreeting = 0;

        // Cyana Nightglaive (97297) - creature_text GroupIDs (Fel Hammer)
        inline constexpr uint8 CyanaFelHammerAccept  = 0; // 'I'll secure the exit portal...'
        inline constexpr uint8 CyanaFelHammerAccept2 = 1; // 'Hurry. Kayn has already launched the attack on Tyranna.'

        // Brood Queen Tyranna (93802) - creature_text GroupIDs (Fel Hammer)
        inline constexpr uint8 TyrannaGreeting       = 0; // '$n! You and your demon hunters are nothing.'
        inline constexpr uint8 TyrannaGreeting2      = 1; // 'The keystone was entrusted to me by Sargeras himself...'
        inline constexpr uint8 TyrannaQueensBite     = 2; // 'None can resist my kiss.'
        inline constexpr uint8 TyrannaBroodSwarm     = 3; // 'Come forth, my children...'
        inline constexpr uint8 TyrannaIntoTheShadows = 4; // '%s disappears Into the Shadows!'
        inline constexpr uint8 TyrannaDeath          = 5; // 'My Lord Sargeras, no!!!'
    }

    namespace Events
    {
        // Coilskar Sea-Caller (96884) - EventMap IDs
        inline constexpr int8 SeaCallerGreeting      = 1;
        inline constexpr int8 SeaCallerSpellRotation = 2;

        // Doom Commander Beliash (93221) - EventMap IDs
        inline constexpr int8 BeliashShadowBlaze      = 1;
        inline constexpr int8 BeliashShadowBoltVolley = 2;
        inline constexpr int8 BeliashShadowRetreat    = 3;

        // Legion Devastator (100161) - EventMap IDs
        inline constexpr int8 DevastatorBombardment             = 1;
        inline constexpr int8 DevastatorBombardmentConversation = 2;

        // Legion Command Center (98191) - EventMap IDs
        inline constexpr int8 CommandCenterBombardment     = 1;
        inline constexpr int8 CommandCenterFelBeam         = 2;
        inline constexpr int8 CommandCenterFelBeamChannel  = 3;

        // King Voras (97059) - EventMap IDs
        inline constexpr int8 VorasAcidSpit = 1;

        // Overseer Brutarg (97057) - EventMap IDs
        inline constexpr int8 BrutargMeatGrinder = 1;

        // Count Nefarious (97058) - EventMap IDs
        inline constexpr int8 NefariousVampiricCleave = 1;
        inline constexpr int8 NefariousCarrionStorm   = 2;
        inline constexpr int8 NefariousFelShield      = 3;
        inline constexpr int8 NefariousConversation   = 4;

        // General Volroth (97370) - EventMap IDs
        inline constexpr int8 VolrothBurnWithin = 1;
        inline constexpr int8 VolrothFelBreath  = 2;

        // Prolifica (98986) - EventMap IDs
        inline constexpr int8 ProlificaFelGeyser     = 1;
        inline constexpr int8 ProlificaGaseousBreath = 2;

        // Lady S'theno (97676) - EventMap IDs
        inline constexpr int8 SthenoAqueousShield = 1;
        inline constexpr int8 SthenoHealingWave   = 2;

        // Brood Queen Tyranna (93802) - EventMap IDs
        inline constexpr int8 TyrannaQueensBite = 1;
        inline constexpr int8 TyrannaBroodSwarm = 2;
    }

    namespace Movement
    {
        inline constexpr uint32 ReachedDevastator = 1;
        inline constexpr uint32 CaptivesDespawn = 2;
    }

    namespace Misc
    {
        inline constexpr float SearchRange         = 50.0f;
        inline constexpr float FelGeyserSearchRange = 30.0f;
        inline constexpr uint32 SthenoAttackerCount    = 5;
        inline constexpr float  SthenoAttackerSpawnRange = 5.0f;
        inline constexpr float TalkDistance        = 5.0f;
        inline constexpr float DevastatorStandoff  = 5.0f;
        inline constexpr uint32 BannerTriggered    = 1; // SetData id: banner used -> trigger npc
        inline constexpr uint32 WellOfSoulsOpened  = 1; // SetData id: well of souls opened -> count nefarious
        inline constexpr float CaptiveGreetingRange = 10.0f;
        inline constexpr float JaceGreetingRange    = 10.0f;
        inline constexpr float BeliashConversationRange = 100.0f;
        inline constexpr float BombardmentRange         = 450.0f;
        inline constexpr float FelCannonSearchRange      = 550.0f; // 194783 picks a player within 400y + slack
        inline constexpr float LegionCCFlightSpeed       = 7.0f;
        // sniff: the Command Center orbits a perfect circle, all 16 spline nodes at
        // exactly r=400 around this center, flat Z, clockwise
        inline constexpr float LegionCCOrbitCenterX      = 1075.2f;
        inline constexpr float LegionCCOrbitCenterY      = 2646.54f;
        inline constexpr float LegionCCOrbitCenterZ      = 243.1888f;
        inline constexpr float LegionCCOrbitRadius       = 400.0f;
        inline constexpr uint8 LegionCCOrbitSteps        = 16;
        inline constexpr uint32 MysticGossipMenu         = 19015;
        inline constexpr uint32 MysticVisualKit          = 25111;
        inline constexpr uint32 MysticAnimKit            = 9256;
        inline constexpr uint32 SoulMissileTargetSpawnId = 6000619;
        inline constexpr uint32 SoulMissileTargetEntry   = 24021;
        inline constexpr uint32 FelSaberMountDisplay       = 64385;
        inline constexpr uint32 FelbatWingsPathId        = 9312700;
        inline constexpr float  FelbatWingsFollowDist    = 2.0f;
        inline constexpr float  FelHammerSearchRange     = 150.0f; // Cyana -> Tyranna is ~103y on the Fel Hammer deck
        inline constexpr float  TyrannaBiteTargetRange   = 50.0f;
        inline constexpr float  KeystoneKillCreditRange  = 10.0f;
        inline constexpr float  KeystoneBunnySearchRange = 30.0f;
        inline constexpr uint32 KeystoneReturnBindArea   = 7873;
    }


    // 99916 - Sevis Brightflame (Ashtongue Gateway, shared/non-private spawn)
    struct npc_sevis_brightflame_ashtongue_gateway : public ScriptedAI
    {
        npc_sevis_brightflame_ashtongue_gateway(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player)
                return;

            if (!me->IsWithinDist(player, Misc::TalkDistance))
                return;

            if (player->GetQuestStatus(Quests::EnterTheIllidariAshtongue) != QUEST_STATUS_INCOMPLETE)
                return;

            // greet each player only once
            if (_greetedPlayers.insert(player->GetGUID()).second)
                Talk(CreatureText::SevisAshtongueGreeting, player);
        }

    private:
        GuidUnorderedSet _greetedPlayers;
    };

    // Factory used by SevisBrightflameAshtongueGatewayAISelector in zone_mardum.cpp
    // for the shared (non-private) spawn. Returns CreatureAI* so the concrete type
    // stays private to this translation unit.
    CreatureAI* CreateSevisBrightflameAshtongueGatewayAI(Creature* creature)
    {
        return new npc_sevis_brightflame_ashtongue_gateway(creature);
    }

    // 94377 - Cyana Nightglaive (captive, shared/non-private spawn)
    struct npc_cyana_nightglaive_captive : public ScriptedAI
    {
        npc_cyana_nightglaive_captive(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player)
                return;

            if (!me->IsWithinDist(player, Misc::CaptiveGreetingRange))
                return;

            if (player->GetQuestStatus(Quests::SetThemFree) != QUEST_STATUS_INCOMPLETE)
                return;

            // greet each player only once
            if (_greetedPlayers.insert(player->GetGUID()).second)
                Talk(CreatureText::CyanaCaptiveGreeting, player);
        }

    private:
        GuidUnorderedSet _greetedPlayers;
    };

    // Factory used by CyanaNightglaiveFreedAISelector in zone_mardum.cpp
    // for the shared (non-private) spawn. Returns CreatureAI* so the concrete type
    // stays private to this translation unit.
    CreatureAI* CreateCyanaNightglaiveCaptiveAI(Creature* creature)
    {
        return new npc_cyana_nightglaive_captive(creature);
    }

    // 94400 - Belath Dawnblade (captive, shared/non-private spawn)
    struct npc_belath_dawnblade_captive : public ScriptedAI
    {
        npc_belath_dawnblade_captive(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player)
                return;

            if (!me->IsWithinDist(player, Misc::CaptiveGreetingRange))
                return;

            if (player->GetQuestStatus(Quests::SetThemFree) != QUEST_STATUS_INCOMPLETE)
                return;

            // greet each player only once
            if (_greetedPlayers.insert(player->GetGUID()).second)
                Talk(CreatureText::BelathCaptiveGreeting, player);
        }

    private:
        GuidUnorderedSet _greetedPlayers;
    };

    // Factory used by BelathDawnbladeFreedAISelector in zone_mardum.cpp
    // for the shared (non-private) spawn. Returns CreatureAI* so the concrete type
    // stays private to this translation unit.
    CreatureAI* CreateBelathDawnbladeCaptiveAI(Creature* creature)
    {
        return new npc_belath_dawnblade_captive(creature);
    }

    // 93230 - Mannethrel Darkstar (captive, shared/non-private spawn)
    struct npc_mannethrel_darkstar_captive : public ScriptedAI
    {
        npc_mannethrel_darkstar_captive(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player)
                return;

            if (!me->IsWithinDist(player, Misc::CaptiveGreetingRange))
                return;

            if (player->GetQuestStatus(Quests::SetThemFree) != QUEST_STATUS_INCOMPLETE)
                return;

            // greet each player only once
            if (_greetedPlayers.insert(player->GetGUID()).second)
                Talk(CreatureText::MannethrelCaptiveGreeting, player);
        }

    private:
        GuidUnorderedSet _greetedPlayers;
    };

    // Factory used by MannethrelDarkstarFreedAISelector in zone_mardum.cpp
    // for the shared (non-private) spawn. Returns CreatureAI* so the concrete type
    // stays private to this translation unit.
    CreatureAI* CreateMannethrelDarkstarCaptiveAI(Creature* creature)
    {
        return new npc_mannethrel_darkstar_captive(creature);
    }

    // 93117 - Izal Whitemoon (captive, shared/non-private spawn)
    struct npc_izal_whitemoon_captive : public ScriptedAI
    {
        npc_izal_whitemoon_captive(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player)
                return;

            if (!me->IsWithinDist(player, Misc::CaptiveGreetingRange))
                return;

            if (player->GetQuestStatus(Quests::SetThemFree) != QUEST_STATUS_INCOMPLETE)
                return;

            // greet each player only once
            if (_greetedPlayers.insert(player->GetGUID()).second)
                Talk(CreatureText::IzalCaptiveGreeting, player);
        }

    private:
        GuidUnorderedSet _greetedPlayers;
    };

    // Factory used by IzalWhitemoonFreedAISelector in zone_mardum.cpp
    // for the shared (non-private) spawn. Returns CreatureAI* so the concrete type
    // stays private to this translation unit.
    CreatureAI* CreateIzalWhitemoonCaptiveAI(Creature* creature)
    {
        return new npc_izal_whitemoon_captive(creature);
    }

    // 99917 - Sevis Brightflame (Coilskar Gateway, shared/non-private spawn)
    struct npc_sevis_brightflame_coilskar_gateway : public ScriptedAI
    {
        npc_sevis_brightflame_coilskar_gateway(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player)
                return;

            if (!me->IsWithinDist(player, Misc::CaptiveGreetingRange))
                return;

            if (player->GetQuestStatus(Quests::EnterTheIllidariCoilskar) != QUEST_STATUS_INCOMPLETE)
                return;

            if (player->IsQuestObjectiveComplete(Quests::EnterTheIllidariCoilskar, Objectives::SoulSacrificed))
                return;

            // greet each player only once
            if (!_greetedPlayers.insert(player->GetGUID()).second)
                return;

            Talk(CreatureText::SevisCoilskarGreeting, player);

            ObjectGuid playerGuid = player->GetGUID();
            _scheduler.Schedule(5s, [this, playerGuid](TaskContext const& /*context*/)
            {
                if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                    Talk(CreatureText::SevisCoilskarFollowUp, player);
            });
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        TaskScheduler _scheduler;
        GuidUnorderedSet _greetedPlayers;
    };

    // Factory used by SevisBrightflameCoilskarGatewayAISelector in zone_mardum.cpp
    // for the shared (non-private) spawn. Returns CreatureAI* so the concrete type
    // stays private to this translation unit.
    CreatureAI* CreateSevisBrightflameCoilskarGatewayAI(Creature* creature)
    {
        return new npc_sevis_brightflame_coilskar_gateway(creature);
    }

    // 97142 - Fel Spreader
    // npc_spellclick_spells makes the clicker cast 191827 (2s cast) on the spreader.
    // SpellHit fires exactly when that cast lands; the scheduler task is a fallback
    // in case the spell never produces a unit-target hit on the creature.
    struct npc_fel_spreader : public ScriptedAI
    {
        npc_fel_spreader(Creature* creature) : ScriptedAI(creature) { }

        void OnSpellClick(Unit* clicker, bool spellClickHandled) override
        {
            Player* player = clicker ? clicker->ToPlayer() : nullptr;
            if (!spellClickHandled || !player)
                return;

            ObjectGuid clickerGuid = player->GetGUID();
            _scheduler.Schedule(2200ms, [this, clickerGuid](TaskContext const& /*context*/)
            {
                if (Player* player = ObjectAccessor::GetPlayer(*me, clickerGuid))
                    FinishInteraction(player);
            });
        }

        void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id != Spells::DestroyingFelSpreader)
                return;

            if (Unit* unitCaster = caster ? caster->ToUnit() : nullptr)
                FinishInteraction(unitCaster);
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        void FinishInteraction(Unit* clicker)
        {
            Player* player = clicker->ToPlayer();
            if (!player)
                return;

            if (!_processedClickers.insert(player->GetGUID()).second)
                return;

            // Triggered: the player may still be finishing the 191827 cast slot.
            player->CastSpell(me, Spells::FelSpreaderExplosion, CastSpellExtraArgs(TRIGGERED_FULL_MASK));

            // Read the objective before awarding the credits that complete it.
            // FirstFelSpreader credit completes objective 279930, which gates the
            // conversation so it only triggers on the first spreader.
            bool firstSpreader = !player->IsQuestObjectiveComplete(Quests::AssaultOnMardum, Objectives::FelSpreaderDestroyed);
            player->KilledMonsterCredit(Creatures::FelSpreader, me->GetGUID());

            if (firstSpreader)
            {
                player->KilledMonsterCredit(Creatures::FirstFelSpreader, me->GetGUID());
                Conversation::CreateConversation(Conversations::FelSpreaderDestroyed, player, *player, player->GetGUID());
            }

            me->PlayOneShotAnimKitId(3035);

            // Port fix: the spreader stays for everyone (stefalwow despawned it for 5 min map-wide);
            // the clicker set only debounces the SpellHit + fallback pair of one click.
            me->m_Events.AddEventAtOffset([this, playerGuid = player->GetGUID()]() { _processedClickers.erase(playerGuid); }, 10s);
        }

        TaskScheduler _scheduler;
        GuidUnorderedSet _processedClickers;
    };

    // 99914 - Ashtongue Mystic (sacrifice scene)
    // Replaces the SAI scripts which do not support private objects properly
    struct npc_ashtongue_mystic : public ScriptedAI
    {
        npc_ashtongue_mystic(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
        {
            if (menuId != Misc::MysticGossipMenu || gossipListId != 0)
                return false;

            player->CastSpell(me, Spells::AshtongueMysticSacrifice);
            CloseGossipMenuFor(player);
            return true;
        }

        void IsSummonedBy(WorldObject* /*summoner*/) override
        {
            PhasingHandler::ResetPhaseShift(me);

            me->SendPlaySpellVisualKit(Misc::MysticVisualKit, 0, 0);
            me->SetAIAnimKitId(Misc::MysticAnimKit);

            _scheduler.Schedule(1s, [this](TaskContext const& /*context*/)
            {
                me->CastSpell(me, Spells::PermanentFeignDeath, CastSpellExtraArgs(TRIGGERED_FULL_MASK));

                // 191664's implicit-target condition only resolves on entry 24021
                if (Creature* bunny = me->FindNearestCreatureWithOptions(50.f, { .CreatureId = Creatures::ELMGeneralPurposeBunny, .IgnorePhases = true }))
                {
                    // The bunny needs to be private object with the same owner as caster
                    // Otherwise cast produces NOTHING
                    bunny->SetPrivateObjectOwner(me->GetPrivateObjectOwner());
                    PhasingHandler::ResetPhaseShift(bunny);
                    _bunnyGuid = bunny->GetGUID();
                }
            });
            _scheduler.Schedule(2s, [this](TaskContext const& /*context*/) { CastSoulMissiles(); });
            _scheduler.Schedule(4s, [this](TaskContext const& /*context*/) { CastSoulMissiles(); });
            _scheduler.Schedule(5s, [this](TaskContext const& /*context*/) { CastSoulMissiles(); });
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        void CastSoulMissiles()
        {
            Creature* bunny = ObjectAccessor::GetCreature(*me, _bunnyGuid);
            me->CastSpell(bunny ? bunny : me, Spells::ShivarraSoulMissiles02, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        }

        TaskScheduler _scheduler;
        ObjectGuid _bunnyGuid = ObjectGuid::Empty;
    };

    // 93759 - Jace Darkweaver <Illidari>
    struct npc_jace_darkweaver : public ScriptedAI
    {
        npc_jace_darkweaver(Creature* creature) : ScriptedAI(creature)
        {
            me->CastSpell(me, Spells::FelChannelling, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player)
                return;

            if (!me->IsWithinDist(player, Misc::JaceGreetingRange))
                return;

            if (player->GetQuestStatus(Quests::EyeOnThePrize) != QUEST_STATUS_COMPLETE)
                return;

            // greet each player only once
            if (_greetedPlayers.insert(player->GetGUID()).second)
                Talk(CreatureText::JaceEyeOnThePrizeGreeting, player);
        }

        void OnQuestAccept(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() == Quests::MeetingWithTheQueen)
            {
                Talk(CreatureText::JaceMeetingWithTheQueenAccept, player);
            }

            if (quest->GetQuestId() == Quests::BeforeWereOverun)
            {
                Talk(CreatureText::JaceBeforeWereOverunAccept, player);

                _scheduler.Schedule(5s, [this, playerGuid = player->GetGUID()](TaskContext const& /*context*/)
                    {
                        if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                            Talk(CreatureText::JaceBeforeWereOverunAccept2, player);
                    });
            }
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        GuidUnorderedSet _greetedPlayers;
        TaskScheduler _scheduler;
    };

    // 96884 - Coilskar Sea-Caller (summoned by spell 191668, the player is the summoner)
    struct npc_coilskar_sea_caller : public ScriptedAI
    {
        npc_coilskar_sea_caller(Creature* creature) : ScriptedAI(creature)
        {
            _events.ScheduleEvent(Events::SeaCallerGreeting, 500ms);
            _events.ScheduleEvent(Events::SeaCallerSpellRotation, 5s);
        }

        void JustExitedCombat() override
        {
            me->DespawnOrUnsummon(2s);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::SeaCallerGreeting:
                        if (me->IsSummon())
                            if (Unit* summoner = me->ToTempSummon()->GetSummonerUnit())
                                if (Player* player = summoner->ToPlayer())
                                    Talk(CreatureText::SeaCallerGreeting, player);
                        break; // not rescheduled - fires once
                    case Events::SeaCallerSpellRotation:
                        if (!me->HasUnitState(UNIT_STATE_CASTING))
                            DoHealOrBolt();
                        _events.Repeat(5s);
                        break;
                    default:
                        break;
                }
            }

            if (!UpdateVictim())
                return;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            me->DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;

        void DoHealOrBolt()
        {
            Unit* owner = me->GetCharmerOrOwnerPlayerOrPlayerItself();
            bool selfNeedsHeal  = me->HealthBelowPct(50);
            bool ownerNeedsHeal = owner && owner->HealthBelowPct(50);

            // heal whoever is lower if both are hurt
            if (selfNeedsHeal && (!ownerNeedsHeal || me->GetHealthPct() <= owner->GetHealthPct()))
                me->CastSpell(me, Spells::SeaCallerHealingWave);
            else if (ownerNeedsHeal)
                me->CastSpell(owner, Spells::SeaCallerHealingWave);
            else if (Unit* victim = me->GetVictim())
                me->CastSpell(victim, Spells::SeaCallerLightningBolt);
        }
    };

    // 100161 - Legion Devastator
    struct npc_legion_devastator : public ScriptedAI
    {
        npc_legion_devastator(Creature* creature) : ScriptedAI(creature)
        {
            // MoveInLineOfSight is gated by m_SightDistance (MonsterSight, 50y default) -
            // raise it so the 200y bombardment trigger can actually fire.
            me->m_SightDistance = Misc::BombardmentRange;
            me->setActive(true);
            me->SetFarVisible(true);
        }

        void Reset() override
        {
            _events.Reset();
            _bombardmentActive = false;
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (Player* player = who->ToPlayer())
                if (player->GetQuestStatus(Quests::EnterTheIllidariShivarra) == QUEST_STATUS_COMPLETE)
                    if (me->IsWithinDist(player, Misc::BombardmentRange, true, false))
                    {
                        if (!_bombardmentActive)
                        {
                            _bombardmentActive = true;
                            _bombardingPlayer = player->GetGUID();
                            _events.ScheduleEvent(Events::DevastatorBombardment, 0s);
                        }
                        if (_conversedPlayers.insert(player->GetGUID()).second)
                            _events.ScheduleEvent(Events::DevastatorBombardmentConversation, 5s);
                    }

            ScriptedAI::MoveInLineOfSight(who);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::DevastatorBombardment:
                    {
                        Player* player = ObjectAccessor::GetPlayer(*me, _bombardingPlayer);
                        if (player && me->IsWithinDist(player, Misc::BombardmentRange, true, false))
                        {
                            me->CastSpell(nullptr, Spells::FelBombardment);
                            _events.Repeat(3s);
                        }
                        else
                            _bombardmentActive = false;
                        break;
                    }
                    case Events::DevastatorBombardmentConversation:
                        if (Player* player = ObjectAccessor::GetPlayer(*me, _bombardingPlayer))
                            Conversation::CreateConversation(Conversations::FelBombardments, player, player->GetPosition(), { player->GetGUID() });
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        EventMap _events;
        ObjectGuid _bombardingPlayer;
        GuidUnorderedSet _conversedPlayers;
        bool _bombardmentActive = false;
    };

    // 98191 - Legion Command Center
    struct npc_legion_command_center : public ScriptedAI
    {
        npc_legion_command_center(Creature* creature) : ScriptedAI(creature)
        {
            me->setActive(true);
        }

        void JustAppeared() override
        {
            // sniff: flies a cyclic circle, 16 nodes at r=400 around (1075.2, 2646.54),
            // flat Z=243.1888, FlightSpeed 7 (Flying|CatmullRom|Cyclic spline).
            // GenericMovementGenerator never expires cyclic splines (isCyclic guard),
            // so this loops permanently
            me->GetMotionMaster()->MoveCirclePath(Misc::LegionCCOrbitCenterX, Misc::LegionCCOrbitCenterY,
                Misc::LegionCCOrbitCenterZ, Misc::LegionCCOrbitRadius, true /* clockwise */,
                Misc::LegionCCOrbitSteps, {}, Misc::LegionCCFlightSpeed);
        }

        void Reset() override
        {
            _events.Reset();
            _seenCannons.clear();
            _events.ScheduleEvent(Events::CommandCenterBombardment, 5s, 12s);
            _events.ScheduleEvent(Events::CommandCenterFelBeam, 60s, 240s);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::CommandCenterBombardment:
                        me->CastSpell(nullptr, Spells::FelBombardment, CastSpellExtraArgs(CommandCenterCastFlags));
                        _events.Repeat(11s, 15s); // sniff: cast-to-cast ~10.9-15.9s, median ~13.4s
                        break;
                    case Events::CommandCenterFelBeam:
                        // 194783 force-casts 194781 on an enemy player within 400y;
                        // the player summons a Fel Cannon (99003) at their own position
                        me->CastSpell(nullptr, Spells::CommandCenterFelBeam, CastSpellExtraArgs(CommandCenterCastFlags));
                        _events.ScheduleEvent(Events::CommandCenterFelBeamChannel, 200ms);
                        _events.Repeat(120s, 480s); // sniff: beam events ~78-524s apart
                        break;
                    case Events::CommandCenterFelBeamChannel:
                    {
                        // channel the beam on a Fel Cannon; on sniff the CC hits
                        // the just-summoned one, or any pre-existing cannon
                        std::list<Creature*> cannons;
                        me->GetCreatureListWithEntryInGrid(cannons, Creatures::FelCannon, Misc::FelCannonSearchRange);
                        Creature* target = nullptr;
                        for (Creature* cannon : cannons)
                        {
                            if (!_seenCannons.insert(cannon->GetGUID()).second)
                                continue;
                            target = cannon;
                            break;
                        }
                        if (!target)
                            target = me->FindNearestCreature(Creatures::FelCannon, Misc::FelCannonSearchRange);
                        if (target)
                            me->CastSpell(target, Spells::CommandCenterFelBeamChannel, CastSpellExtraArgs(CommandCenterCastFlags));
                        break;
                    }
                    default:
                        break;
                }
            }
        }

    private:
        // Triggered flags (without IGNORE_CAST_TIME) so Spell::CheckMovement returns OK:
        // the unit must keep orbiting through casts instead of StopMoving() killing
        // the cyclic spline (sniff: it never stalls - uniform FLIGHT_SPLINE_SYNC deltas)
        static constexpr TriggerCastFlags CommandCenterCastFlags =
            TriggerCastFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS |
                TRIGGERED_IGNORE_CAST_ITEM | TRIGGERED_IGNORE_CASTER_MOUNTED_OR_ON_VEHICLE);

        EventMap _events;
        GuidUnorderedSet _seenCannons;
    };

    // 97059 - King Voras
    struct npc_king_voras : public ScriptedAI
    {
        npc_king_voras(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            _lowHealthTalked = false;
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(CreatureText::VorasAggro, who);
            _events.ScheduleEvent(Events::VorasAcidSpit, 4s, 5s);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
        {
            if (!_lowHealthTalked && me->HealthBelowPct(50))
            {
                _lowHealthTalked = true;
                Talk(CreatureText::VorasLowHealth);
            }
        }

        void JustDied(Unit* killer) override
        {
            Talk(CreatureText::VorasDeathEmote);
            Talk(CreatureText::VorasDeath);

            // covers kills by pets/summons/controlled units, not just the player directly
            if (killer)
                if (Player* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
                    player->m_Events.AddEventAtOffset([player]()
                        {
                            Conversation::CreateConversation(Conversations::KingVorasDeath, player, player->GetPosition(), { player->GetGUID() });
                        }, 5s);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::VorasAcidSpit:
                        DoCastVictim(Spells::AcidSpit);
                        _events.Repeat(4s, 5s);
                        break;
                    default:
                        break;
                }
            }

            if (!UpdateVictim())
                return;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            me->DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        bool _lowHealthTalked = false;
    };

    // 96562 Ashtongue Stalker / 96564 Priestess of Dementia / 96561 Coilskar Harpooner
    // "Stop the Bombardment" (38727) - sabotage trigger npcs, activated by
    // SetData from go_mardum_illidari_banner
    struct npc_illidari_banner_trigger : public ScriptedAI
    {
        npc_illidari_banner_trigger(Creature* creature) : ScriptedAI(creature)
        {
            DetermineTargets();
        }

        void Reset() override
        {
            _scheduler.CancelAll();
        }

        void JustEngagedWith(Unit* /*who*/) override
        {
            if (me->GetEntry() != Creatures::CoilskarHarpooner)
                return;

            _scheduler.Schedule(5s, [this](TaskContext context)
            {
                DoCastVictim(Spells::CoilskarThrowSpear);
                context.Repeat();
            });
        }

        void SetData(uint32 id, uint32 value) override
        {
            // Port fix: only a personal clone (summoned per banner user by go_mardum_illidari_banner) runs the
            // sabotage, once; the shared trigger spawn never changes state.
            if (_activated || id != Misc::BannerTriggered || value != 1 || !me->IsPrivateObject())
                return;

            Creature* devastator = me->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = _devastatorEntry, .IgnorePhases = true });
            if (!devastator)
                return;

            _activated = true;
            _devastatorGuid = devastator->GetGUID();
            TC_LOG_DEBUG("scripts.ai.mardum", "npc_illidari_banner_trigger: personal {} for {} sabotages devastator {}",
                me->GetEntry(), me->GetPrivateObjectOwner().ToString(), _devastatorEntry);

            _scheduler.Schedule(3s, [this](TaskContext const& /*context*/)
            {
                if (Creature* devastator = ObjectAccessor::GetCreature(*me, _devastatorGuid))
                    me->GetMotionMaster()->MoveCloserAndStop(Movement::ReachedDevastator, devastator, Misc::DevastatorStandoff);
            });
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type != POINT_MOTION_TYPE || id != Movement::ReachedDevastator)
                return;

            Creature* devastator = ObjectAccessor::GetCreature(*me, _devastatorGuid);
            if (!devastator)
                return;

            // Port fix: the shared devastator only plays the sabotage visual (no knockback of other players, no
            // DisappearAndDie for everyone); the credit goes to the banner's user.
            devastator->CastSpell(devastator, Spells::StopBombardmentDevastator, true);

            _scheduler.Schedule(3s, [this](TaskContext const& /*context*/)
            {
                if (Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()))
                {
                    player->KilledMonsterCredit(_devastatorEntry);
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_illidari_banner_trigger: {} credited devastator {}", player->GetName(), _devastatorEntry);
                }
                me->DespawnOrUnsummon(2s);
            });
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        bool _activated = false;
        uint32 _devastatorEntry = 0;
        ObjectGuid _devastatorGuid;
        TaskScheduler _scheduler;

        void DetermineTargets()
        {
            switch (me->GetEntry())
            {
            case Creatures::AshtongueStalker:
                _devastatorEntry = Creatures::DevastatorDoomFortress;
                break;
            case Creatures::PriestessOfDementia:
                _devastatorEntry = Creatures::DevastatorForgeOfCorruption;
                break;
            case Creatures::CoilskarHarpooner:
                _devastatorEntry = Creatures::DevastatorSoulEngine;
                break;
            default:
                break;
            }
        }
    };

    // 101947 - Doom Fortress Stabilizer ("Their Numbers Are Legion" 38819)
    // npc_spellclick: player casts 201112 Destroying Stabilizer on it
    struct npc_doom_fortress_stabilizer : public ScriptedAI
    {
        npc_doom_fortress_stabilizer(Creature* creature) : ScriptedAI(creature) { }

        void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id != Spells::DestroyingStabilizer)
                return;

            caster->CastSpell(me, Spells::StabilizerFelExplosion, true);
            me->DespawnOrUnsummon(1s);

            Player* player = caster->ToPlayer();
            if (!player)
                return;

            player->KilledMonsterCredit(Creatures::DoomFortressStabilizer);

            if (!player->IsQuestObjectiveComplete(Quests::TheirNumbersAreLegion, Objectives::FirstStabilizerDestroyed))
            {
                player->KilledMonsterCredit(Creatures::FirstStabilizerKillCredit);
                Conversation::CreateConversation(Conversations::DoomFortressStabilizer, player, *player, player->GetGUID());
            }
        }
    };

    // 97057 - Overseer Brutarg
    struct npc_overseer_brutarg : public ScriptedAI
    {
        npc_overseer_brutarg(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            _equippedSword = false;
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(CreatureText::BrutargAggro, who);

            // who may be a companion/minion that pulled aggro first - resolve the owning player
            if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
            {
                if (!player->HasAura(Spells::SummonCoilskarSeaCaller))
                    player->CastSpell(player, Spells::SummonCoilskarSeaCaller, true);
                if (!player->HasAura(Spells::SummonShivarraDestroyer))
                    player->CastSpell(player, Spells::SummonShivarraDestroyer, true);
                if (!player->HasAura(Spells::SummonMatronMotherMalevolence))
                    player->CastSpell(player, Spells::SummonMatronMotherMalevolence, true);
            }

            me->CastSpell(who, Spells::BrutargCharge);

            _events.ScheduleEvent(Events::BrutargMeatGrinder, 10s, 15s);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
        {
            if (!_equippedSword && me->HealthBelowPct(50))
            {
                _equippedSword = true;
                Talk(CreatureText::BrutargEquipSword, me->GetVictim());
                me->CastSpell(me, Spells::BrutargEquipSword, true);
            }
        }

        void JustDied(Unit* killer) override
        {
            Talk(CreatureText::BrutargDeath, killer);

            // dismiss the player's Shivarra Destroyer companion once Brutarg falls
            if (Player* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
            {
                std::list<TempSummon*> minions;
                player->GetAllMinionsByEntry(minions, Creatures::ShivarraDestroyer);
                for (TempSummon* minion : minions)
                    minion->UnSummon();
            }
        }

        void OnChannelFinished(SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id == Spells::BrutargMeatGrinder)
                DoCastSelf(Spells::BrutargDizzy);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::BrutargMeatGrinder:
                        DoCastSelf(Spells::BrutargMeatGrinder);
                        _events.Repeat(10s, 15s);
                        break;
                    default:
                        break;
                }
            }

            if (!UpdateVictim())
                return;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            me->DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        bool _equippedSword = false;
    };

    // 97058 - Count Nefarious
    struct npc_count_nefarious : public ScriptedAI
    {
        npc_count_nefarious(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            _scheduler.CancelAll();
            me->RemoveUnitFlag(UNIT_FLAG_PET_IN_COMBAT);
            _felShieldActive = false;
            _aggroPlayerGuid = ObjectGuid::Empty;
        }

        void JustEngagedWith(Unit* who) override
        {
            ObjectGuid engagerGuid;
            if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
                engagerGuid = player->GetGUID();

            _scheduler.Schedule(500ms, [this, engagerGuid](TaskContext const& /*context*/)
                {
                    Player* player = ObjectAccessor::GetPlayer(*me, engagerGuid);
                    if (!player)
                        return;

                    _aggroPlayerGuid = engagerGuid;

                    std::list<TempSummon*> minions;
                    player->GetAllMinionsByEntry(minions, Creatures::SummonedAshtongueStalker);
                    if (minions.empty())
                        player->CastSpell(player, Spells::SummonAshtongueStalker, true);
                });

            Talk(CreatureText::NefariousAggro);

            _events.ScheduleEvent(Events::NefariousConversation, 5s);
            _events.ScheduleEvent(Events::NefariousVampiricCleave, 3s, 5s);
            _events.ScheduleEvent(Events::NefariousCarrionStorm, 10s, 15s);
        }

        void JustDied(Unit* killer) override
        {
            if (Player* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
            {
                std::list<TempSummon*> minions;
                player->GetAllMinionsByEntry(minions, Creatures::SummonedAshtongueStalker);
                for (TempSummon* minion : minions)
                    minion->UnSummon();
            }
        }

        void SetData(uint32 id, uint32 /*value*/) override
        {
            if (id == Misc::WellOfSoulsOpened)
            {
                me->InterruptNonMeleeSpells(false);
                DoCastSelf(Spells::NefariousTorrentOfSouls);
            }
        }

        void OnAuraApplied(AuraApplication const* aurApp) override
        {
            if (aurApp->GetBase()->GetId() == Spells::NefariousCarrionStorm)
                me->AddAura(Spells::NefariousCarrionStormVisual, me);
        }

        void OnAuraRemoved(AuraApplication const* aurApp) override
        {
            if (aurApp->GetBase()->GetId() == Spells::NefariousTorrentOfSouls)
                me->RemoveAurasDueToSpell(Spells::NefariousTorrentOfSoulsBeam);
            else if (aurApp->GetBase()->GetId() == Spells::NefariousCarrionStorm)
                me->RemoveAurasDueToSpell(Spells::NefariousCarrionStormVisual);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
        {
            if (!_felShieldActive && me->HealthBelowPct(30))
            {
                _felShieldActive = true;
                _events.ScheduleEvent(Events::NefariousFelShield, 0s);
            }
        }

        void OnSpellCast(SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id == Spells::NefariousCarrionStorm)
                Talk(CreatureText::NefariousCarrionAfterCast);
            else if (spellInfo->Id == Spells::NefariousTorrentOfSouls)
                me->AddAura(Spells::NefariousTorrentOfSoulsBeam, me);
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);

            if (!UpdateVictim())
                return;

            _events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::NefariousConversation:
                        if (Player* player = ObjectAccessor::GetPlayer(*me, _aggroPlayerGuid))
                            Conversation::CreateConversation(Conversations::CountNefarious, player, *player, player->GetGUID());
                        break;
                    case Events::NefariousVampiricCleave:
                        DoCastVictim(Spells::NefariousVampiricCleave);
                        _events.Repeat(12s, 15s);
                        break;
                    case Events::NefariousCarrionStorm:
                        if (DoCastSelf(Spells::NefariousCarrionStorm) == SPELL_CAST_OK)
                            Talk(CreatureText::NefariousCarrionBeforeCast);
                        _events.Repeat(18s, 22s);
                        break;
                    case Events::NefariousFelShield:
                        me->CastSpell(me, Spells::NefariousFelShield);
                        _events.Repeat(22s, 25s);
                        break;
                    default:
                        break;
                }
            }

            me->DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        TaskScheduler _scheduler;
        ObjectGuid _aggroPlayerGuid;
        bool _felShieldActive = false;
    };

    // 100549 - Wounded Demon Hunter
    // 100545 - Wounded Demon Hunter
    // 100543 - Wounded Demon Hunter
    // npc_spellclick_spells makes the clicker cast 192262 on it; the spell lands and wakes it.
    struct npc_wounded_demon_hunter : public ScriptedAI
    {
        npc_wounded_demon_hunter(Creature* creature) : ScriptedAI(creature)
        {
            me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            me->SetStandState(UNIT_STAND_STATE_DEAD);
        }

        void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id != Spells::WoundedDemonHunterRescue || _awakened)
                return;

            _awakened = true;

            if (caster->IsPlayer())
                caster->ToPlayer()->KilledMonsterCredit(Creatures::CreditWoundedDemonHunter);

            me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            me->SetStandState(UNIT_STAND_STATE_STAND);
            me->SetFaction(Factions::Illidari);
            Talk(CreatureText::WoundedDemonHunterAwakened);
            me->DespawnOrUnsummon(60min);
        }

    private:
        bool _awakened = false;
    };

    /*######
    ## 102916 - Well of Souls ("Their Numbers Are Legion" 38819)
    ## Summoned by the Cylinder Collision gameobjects around Count Nefarious.
    ## npc_spellclick_spells makes the clicker cast 198185 Opening on it;
    ## when the spell lands it notifies Count Nefarious via SetData.
    ######*/
    struct npc_well_of_souls : public ScriptedAI
    {
        npc_well_of_souls(Creature* creature) : ScriptedAI(creature)
        {
            me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        }

        void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id != Spells::WellOfSoulsOpening)
                return;

            if (Creature* nefarious = me->FindNearestCreature(Creatures::CountNefarious, Misc::SearchRange))
                nefarious->AI()->SetData(Misc::WellOfSoulsOpened, 1);
        }
    };

    /*######
    ## 97370 - General Volroth (Molten Shore rare)
    ## Summons captive Coilskar guards in the constructor. On death one
    ## captive says a line, then they run off and despawn - the delayed
    ## work is scheduled on the captives' own event processors because
    ## this AI stops ticking once the boss is dead.
    ######*/
    struct VolrothCaptiveSpawn
    {
        uint32 Entry;
        Position Pos;
    };

    static VolrothCaptiveSpawn const VolrothCaptiveSpawns[] =
    {
        { Creatures::CoilskarSeaCallerCaptive, {1904.889f, 1444.656f, 108.0866f, 1.915215f } },
        { Creatures::CoilskarHarpooner, { 1901.706f, 1444.352f, 108.0862f, 2.292977f } },
        { Creatures::CoilskarMyrmidon,  { 1903.295f, 1449.102f, 108.0872f, 2.523181f } },
        { Creatures::CoilskarMyrmidon,  { 1905.094f, 1454.895f, 108.8267f, 3.366357f } },
        { Creatures::CoilskarHarpooner, { 1899.933f, 1451.458f, 108.0863f, 2.292977f } },
        // { PLACEHOLDER captive entry, { x, y, z, o } },
    };

    static Position const VolrothCaptiveExitPos = { 1762.78f, 1515.98f, 64.753f };

    struct npc_general_volroth : public ScriptedAI
    {
        npc_general_volroth(Creature* creature) : ScriptedAI(creature)
        {
            SpawnCaptives();
        }

        void Reset() override
        {
            _events.Reset();
            _scheduler.CancelAll();
            _engagerGuid = ObjectGuid::Empty;
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(CreatureText::VolrothAggro);

            // who may be a companion/minion that pulled aggro first - resolve the owning player
            if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
                _engagerGuid = player->GetGUID();

            _scheduler.Schedule(4s, [this](TaskContext const& /*context*/)
            {
                Player* player = ObjectAccessor::GetPlayer(*me, _engagerGuid);
                if (!player)
                    return;

                std::list<TempSummon*> minions;
                player->GetAllMinionsByEntry(minions, Creatures::CoilskarSeaCaller);
                if (minions.empty())
                    player->CastSpell(player, Spells::SummonCoilskarSeaCaller, true);
            });

            CombatCaptives();

            _events.ScheduleEvent(Events::VolrothBurnWithin, 10s);
            _events.ScheduleEvent(Events::VolrothFelBreath, 5s);
        }

        void JustDied(Unit* killer) override
        {
            Talk(CreatureText::VolrothDeath);

            // the killing blow may come from a captive or the player's own minion -
            // fall back through the threat list and the stored engager
            Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;

            if (!player)
                for (ThreatReference const* ref : me->GetThreatManager().GetUnsortedThreatList())
                    if ((player = ref->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself()))
                        break;

            if (!player)
                player = ObjectAccessor::GetPlayer(*me, _engagerGuid);

            if (player)
            {
                std::list<TempSummon*> minions;
                player->GetAllMinionsByEntry(minions, Creatures::CoilskarSeaCaller);
                for (TempSummon* minion : minions)
                    minion->UnSummon();
            }

            ReleaseCaptives();
        }

        void OnSpellCast(SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id == Spells::VolrothBurnWithin)
                Talk(CreatureText::VolrothBurnWithin);
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);

            if (!UpdateVictim())
                return;

            _events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::VolrothBurnWithin:
                        DoCastVictim(Spells::VolrothBurnWithin);
                        _events.Repeat(18s, 25s);
                        break;
                    case Events::VolrothFelBreath:
                        DoCastVictim(Spells::VolrothFelBreath);
                        _events.Repeat(12s, 15s);
                        break;
                    default:
                        break;
                }
            }

            me->DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        TaskScheduler _scheduler;
        ObjectGuid _engagerGuid;
        std::vector<ObjectGuid> _captiveGUIDs;

        void SpawnCaptives()
        {
            for (VolrothCaptiveSpawn const& spawn : VolrothCaptiveSpawns)
                if (Creature* captive = me->SummonCreature(spawn.Entry, spawn.Pos))
                {
                    _captiveGUIDs.push_back(captive->GetGUID());
                    captive->SetReactState(REACT_PASSIVE);
                    captive->SetSessile(true);
                    PhasingHandler::SetAlwaysVisible(captive, true, true);
                }
        }

        void CombatCaptives()
        {
            for (ObjectGuid guid : _captiveGUIDs)
                if (Creature* captive = ObjectAccessor::GetCreature(*me, guid))
                    if (captive->IsAlive())
                    {
                        captive->SetReactState(REACT_AGGRESSIVE);
                        captive->RemoveUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
                    }
        }

        void ReleaseCaptives()
        {
            std::vector<Creature*> captives;
            for (ObjectGuid guid : _captiveGUIDs)
                if (Creature* captive = ObjectAccessor::GetCreature(*me, guid))
                    if (captive->IsAlive())
                        captives.push_back(captive);

            if (captives.empty())
                return;

            if (captives.front()->AI())
                captives.front()->AI()->Talk(CreatureText::VolrothCaptiveReleased);

            for (Creature* captive : captives)
            {
                captive->m_Events.AddEventAtOffset([captive]()
                {
                    captive->SetSessile(false);
                    captive->SetControlled(false, UNIT_STATE_ROOT);   // sessile unroot never fires without a gravity aura
                    captive->SetDisableGravity(false, false, true);   // restore gravity disabled by sessile
                    captive->GetMotionMaster()->Clear();
                    captive->GetMotionMaster()->MovePoint(Movement::CaptivesDespawn, VolrothCaptiveExitPos);

                    captive->m_Events.AddEventAtOffset([captive]()
                    {
                        captive->DespawnOrUnsummon();
                    }, 30s);
                }, 5s);
            }
        }
    };

    // 98711 - Kor'vas Bloodthorn (Foul Creche)
    struct npc_korvas_bloodthorn_foul_creche : public ScriptedAI
    {
        npc_korvas_bloodthorn_foul_creche(Creature* creature) : ScriptedAI(creature) { }

        void OnQuestAccept(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() != Quests::TheImpMothersTome)
                return;

            ObjectGuid playerGuid = player->GetGUID();

            _scheduler.Schedule(3s, [this, playerGuid](TaskContext const& /*context*/)
            {
                if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                {
                    Talk(CreatureText::KorvasImpMothersTomeAccept, player);

                    _scheduler.Schedule(5s, [this, playerGuid](TaskContext const& /*context*/)
                    {
                        if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                            Talk(CreatureText::KorvasImpMothersTomeAccept2, player);
                    });
                }
            });

            // Scheduled on the player's EventProcessor so it is dropped on logout
            player->m_Events.AddEventAtOffset([player]()
            {
                std::list<TempSummon*> minions;
                player->GetAllMinionsByEntry(minions, Creatures::ShivarraDestroyer);
                if (minions.empty())
                    player->CastSpell(player, Spells::SummonShivarraDestroyer, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            }, 30s);
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        TaskScheduler _scheduler;
    };

    // 98986 - Prolifica (Foul Creche rare)
    struct npc_prolifica : public ScriptedAI
    {
        npc_prolifica(Creature* creature) : ScriptedAI(creature)
        {
            me->SetSessile(true);
        }

        void Reset() override
        {
            _events.Reset();
            _engagerGuid = ObjectGuid::Empty;
            _lowHealthTalked = false;
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(CreatureText::ProlificaAggro, who);

            if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
                _engagerGuid = player->GetGUID();

            _events.ScheduleEvent(Events::ProlificaFelGeyser, 10s);
            _events.ScheduleEvent(Events::ProlificaGaseousBreath, 10s);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
        {
            if (_lowHealthTalked || !me->HealthBelowPct(50))
                return;

            _lowHealthTalked = true;

            if (Player* player = ObjectAccessor::GetPlayer(*me, _engagerGuid))
                Talk(CreatureText::ProlificaLowHealth, player);
        }

        void JustDied(Unit* killer) override
        {
            // Port fix: no SetAlwaysVisible here. Her spawn is in phase 5344 (40222 not complete), which keeps her
            // corpse visible to the player until the tome item completes the quest.
            Talk(CreatureText::ProlificaDeath, killer);

            // the killing blow may come from a companion - resolve the owning player
            if (Player* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
            {
                PhasingHandler::OnConditionChange(player, true);

                std::list<TempSummon*> minions;
                player->GetAllMinionsByEntry(minions, Creatures::ShivarraDestroyer);
                for (TempSummon* minion : minions)
                    minion->UnSummon();
            }

            // Scheduled on the player's EventProcessor so it is dropped on logout
            if (Player* player = ObjectAccessor::GetPlayer(*me, _engagerGuid))
                player->m_Events.AddEventAtOffset([player]()
                {
                    Conversation::CreateConversation(Conversations::ProlificaDeath, player, *player, player->GetGUID());
                }, 10s);
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);

            if (!UpdateVictim())
                return;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::ProlificaFelGeyser:
                    {
                        std::list<Creature*> geysers;
                        me->GetCreatureListWithEntryInGrid(geysers, Creatures::FelGeyser, Misc::FelGeyserSearchRange);
                        if (Creature* geyser = Trinity::Containers::SelectRandomContainerElement(geysers))
                            DoCast(geyser, Spells::ProlificaFelGeyser);
                        _events.Repeat(15s, 20s);
                        break;
                    }
                    case Events::ProlificaGaseousBreath:
                        DoCastVictim(Spells::ProlificaGaseousBreath);
                        _events.Repeat(10s, 15s);
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        EventMap _events;
        TaskScheduler _scheduler;
        ObjectGuid _engagerGuid;
        bool _lowHealthTalked = false;
    };

    // 97676 - Lady S'theno (Soul Engine)
    struct npc_lady_stheno : public ScriptedAI
    {
        npc_lady_stheno(Creature* creature) : ScriptedAI(creature)
        {
            _scheduler.Schedule(5s, [this](TaskContext context)
            {
                MaintainAttackers();
                context.Repeat();
            });
        }

        void JustAppeared() override
        {
            SpawnAttackers();
        }

        void Reset() override
        {
            _events.Reset();
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (_greetingOnCooldown || !who->IsPlayer())
                return;

            _greetingOnCooldown = true;
            Talk(CreatureText::SthenoGreeting, who);

            _scheduler.Schedule(10min, [this](TaskContext const& /*context*/)
            {
                _greetingOnCooldown = false;
            });
        }

        void JustEngagedWith(Unit* /*who*/) override
        {
            _events.ScheduleEvent(Events::SthenoAqueousShield, 1s);
            _events.ScheduleEvent(Events::SthenoHealingWave, 15s);
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
        {
            if (attacker->IsCreature() && me->HealthBelowPct(90))
                damage = 1;
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);

            if (!UpdateVictim())
                return;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::SthenoAqueousShield:
                        DoCastSelf(Spells::SthenoAqueousShield);
                        _events.Repeat(15s);
                        break;
                    case Events::SthenoHealingWave:
                        if (me->HealthBelowPct(50))
                            DoCastSelf(Spells::SeaCallerHealingWave);
                        _events.Repeat(15s);
                        break;
                    default:
                        break;
                }

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;
            }

            me->DoMeleeAttackIfReady();
        }

    private:
        static constexpr uint32 AttackerPool[] =
        {
            Creatures::VileSoulmaster,
            Creatures::BurningSoulstalker,
            Creatures::VileSoulmaster2,
            Creatures::BurningSoulstalker,
            Creatures::BurningSoulstalker
        };

        void SpawnAttackers()
        {
            for (uint32 i = 0; i < Misc::SthenoAttackerCount; ++i)
                SpawnAttacker();
        }

        void SpawnAttacker()
        {
            uint32 entry = Trinity::Containers::SelectRandomContainerElement(AttackerPool);
            if (Creature* attacker = me->SummonCreature(entry, me->GetRandomNearPosition(Misc::SthenoAttackerSpawnRange)))
            {
                attacker->EngageWithTarget(me);
                _attackerGuids.push_back(attacker->GetGUID());
            }
        }

        void MaintainAttackers()
        {
            std::erase_if(_attackerGuids, [this](ObjectGuid guid)
            {
                Creature* attacker = ObjectAccessor::GetCreature(*me, guid);
                return !attacker || !attacker->IsAlive();
            });

            if (_attackerGuids.size() < Misc::SthenoAttackerCount)
                SpawnAttacker();
        }

        EventMap _events;
        TaskScheduler _scheduler;
        std::vector<ObjectGuid> _attackerGuids;
        bool _greetingOnCooldown = false;
    };

    // 93802 - Brood Queen Tyranna (Fel Hammer boss)
    struct npc_brood_queen_tyranna : public ScriptedAI
    {
        npc_brood_queen_tyranna(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            _scheduler.CancelAll();
            ReleaseGrabbedPlayer();
            DespawnBrood();
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (Player* player = who->ToPlayer())
            {
                if (player->GetQuestStatus(Quests::TheKeystone) != QUEST_STATUS_INCOMPLETE)
                    return;

                if (_greetedPlayers.insert(player->GetGUID()).second)
                {
                    Talk(CreatureText::TyrannaGreeting, player);

                    ObjectGuid playerGuid = player->GetGUID();
                    _scheduler.Schedule(5s, [this, playerGuid](TaskContext const& /*context*/)
                    {
                        if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                            Talk(CreatureText::TyrannaGreeting2, player);
                    });
                }
            }

            ScriptedAI::MoveInLineOfSight(who);
        }

        void JustEngagedWith(Unit* who) override
        {
            _events.ScheduleEvent(Events::TyrannaQueensBite, 15s, 20s);
            _events.ScheduleEvent(Events::TyrannaBroodSwarm, 30s);

            // Item 883: the Fel Hammer Illidari join when she is engaged, not when 38728 is accepted, so a player
            // who reaches her later still fights her with them (she used to die to them before the player arrived).
            EngageFelHammerIllidari(who);
        }

        void JustDied(Unit* /*killer*/) override
        {
            Talk(CreatureText::TyrannaDeath);
            ReleaseGrabbedPlayer();
            DespawnBrood();
            // Port fix: the shared Fel Hammer Kayn (97244) stays; the next player still finds him here.
            if (Creature* kayn = me->FindNearestCreatureWithOptions(Misc::FelHammerSearchRange, { .CreatureId = Creatures::KaynFelHammer, .IgnorePhases = true, .IgnorePrivateObjects = true }))
            {
                TC_LOG_DEBUG("scripts.ai.mardum", "npc_brood_queen_tyranna: died - shared Kayn {} at ({:.1f}, {:.1f}, {:.1f}) alive {}",
                    kayn->GetGUID().ToString(), kayn->GetPositionX(), kayn->GetPositionY(), kayn->GetPositionZ(), kayn->IsAlive());
                kayn->m_Events.AddEventAtOffset([kayn]()
                {
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_brood_queen_tyranna: died+45s - shared Kayn {} at ({:.1f}, {:.1f}, {:.1f}) alive {}",
                        kayn->GetGUID().ToString(), kayn->GetPositionX(), kayn->GetPositionY(), kayn->GetPositionZ(), kayn->IsAlive());
                }, 45s);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);

            if (!UpdateVictim())
                return;

            _events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case Events::TyrannaQueensBite:
                    {
                        Unit* biteTarget = me->GetVictim() && me->GetVictim()->IsPlayer()
                            ? me->GetVictim()
                            : me->SelectNearestTarget(Misc::TyrannaBiteTargetRange, true);

                        _events.Repeat(15s, 20s);

                        if (!biteTarget)
                            break;

                        // she is a vehicle npc (VehicleId 4497) - the bite seizes the player in her jaws
                        Talk(CreatureText::TyrannaQueensBite);
                        //DoCastSelf(Spells::QueensBite);
                        me->AddAura(Spells::QueensBite, biteTarget);
                        me->CastSpell(biteTarget, 197493, true); // Tyranna's Bite (buff)
                        biteTarget->EnterVehicle(me);
                        _grabbedTarget = biteTarget->GetGUID();
                        _scheduler.Schedule(5s, [this](TaskContext const& /*context*/)
                        {
                            ReleaseGrabbedPlayer();
                        });
                        break;
                    }
                    case Events::TyrannaBroodSwarm:
                        DoCastVictim(Spells::BroodSwarm);
                        Talk(CreatureText::TyrannaBroodSwarm);
                        SummonBrood();
                        _scheduler.Schedule(1s, [this](TaskContext const& /*context*/)
                        {
                            Talk(CreatureText::TyrannaIntoTheShadows);
                            me->CastSpell(me, Spells::IntoTheShadows, true);
                        });
                        _events.Repeat(30s);
                        break;
                    default:
                        break;
                }
            }

            me->DoMeleeAttackIfReady();
        }

    private:
        void EngageFelHammerIllidari(Unit* who)
        {
            for (uint32 entry : { Creatures::KorvasFelHammer, Creatures::JaceFelHammer, Creatures::KaynFelHammer, Creatures::AllariFelHammer })
            {
                Creature* illidari = me->FindNearestCreatureWithOptions(Misc::FelHammerSearchRange, { .CreatureId = entry, .IgnorePhases = true, .IgnorePrivateObjects = true });
                if (!illidari || !illidari->IsAlive() || illidari->IsInCombatWith(me))
                    continue;
                illidari->EngageWithTarget(me);
                TC_LOG_DEBUG("scripts.ai.mardum", "npc_brood_queen_tyranna: aggro on {} - {} ({}) engages {} ({}), in combat {}",
                    who ? who->GetName() : std::string("?"), illidari->GetName(), entry, me->GetName(), me->GetEntry(), illidari->IsInCombatWith(me));
            }
        }

        // Port fix: the brood positions are the sniffed spawn points of 100333/100334 on the deck (stefalwow
        // spawned them and hid the shared spawns map-wide); the spawns are not ported, the swarm summons here.
        static constexpr std::array<std::pair<uint32, Position>, 6> BroodSpawns =
        { {
            { Creatures::SkitteringBroodling, { 1526.0f, 1383.0f, 243.0f, 0.0f } },
            { Creatures::SkitteringBroodling, { 1522.0f, 1435.0f, 243.0f, 0.0f } },
            { Creatures::SkitteringBroodling, { 1602.0f, 1443.0f, 243.0f, 0.0f } },
            { Creatures::SkitteringBroodling, { 1600.0f, 1381.0f, 243.0f, 0.0f } },
            { Creatures::TyrannasSpawn,       { 1562.0f, 1378.0f, 265.0f, 0.0f } },
            { Creatures::TyrannasSpawn,       { 1561.0f, 1448.0f, 265.0f, 0.0f } }
        } };

        void SummonBrood()
        {
            for (auto const& [entry, pos] : BroodSpawns)
                    if (Creature* spider = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s))
                    {
                        _broodGuids.push_back(spider->GetGUID());

                        spider->SetReactState(REACT_PASSIVE);

                        ObjectGuid spiderGuid = spider->GetGUID();
                        _scheduler.Schedule(1s, 5s, [this, spiderGuid](TaskContext const& /*context*/)
                        {
                            if (Creature* spider = ObjectAccessor::GetCreature(*me, spiderGuid))
                            {
                                spider->SetReactState(REACT_AGGRESSIVE);
                                if (Unit* target = spider->SelectNearestTarget(Misc::FelHammerSearchRange))
                                    spider->EngageWithTarget(target);
                            }
                        });
                    }
        }

        void DespawnBrood()
        {
            for (ObjectGuid guid : _broodGuids)
                if (Creature* spider = ObjectAccessor::GetCreature(*me, guid))
                    spider->DespawnOrUnsummon();

            _broodGuids.clear();
        }

        void ReleaseGrabbedPlayer()
        {
            if (Unit* grabbed = ObjectAccessor::GetUnit(*me, _grabbedTarget))
            {
                grabbed->ExitVehicle();
                grabbed->RemoveAurasDueToSpell(Spells::QueensBite);
            }

            _grabbedTarget.Clear();
        }

        EventMap _events;
        TaskScheduler _scheduler;
        GuidUnorderedSet _greetedPlayers;
        ObjectGuid _grabbedTarget;
        std::vector<ObjectGuid> _broodGuids;
    };

    // 101760 - "The Keystone" Make Your Way Downstairs Quest Kill Credit
    struct npc_keystone_downstairs_kill_credit : public ScriptedAI
    {
        npc_keystone_downstairs_kill_credit(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            if (Player* player = who->ToPlayer())
            {
                if (me->IsWithinDist(player, Misc::KeystoneKillCreditRange)
                    && player->GetQuestStatus(Quests::TheKeystone) == QUEST_STATUS_INCOMPLETE
                    && player->IsQuestObjectiveComplete(Quests::TheKeystone, Objectives::KeystoneMakeYourWayDownstairs)
                    && !player->IsQuestObjectiveComplete(Quests::TheKeystone, Objectives::KeystoneFindTheWayDownstairs))
                {
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_keystone_downstairs_kill_credit: {} credited {}", player->GetName(), Creatures::KeystoneKillCredit);
                    player->KilledMonsterCredit(Creatures::KeystoneKillCredit, me->GetGUID());
                    PhasingHandler::OnConditionChange(player, true);
                }
            }

            ScriptedAI::MoveInLineOfSight(who);
        }
    };

    // 97303 - Kayn Sunfury (The Keystone turn-in / Return to the Black Temple)
    struct npc_kayn_sunfury_keystone : public ScriptedAI
    {
        npc_kayn_sunfury_keystone(Creature* creature) : ScriptedAI(creature) { }

        void OnQuestAccept(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() == Quests::ReturnToTheBlackTemple)
            {
                Talk(0, player);
                SummonKeystoneFor(player);
            }
        }

        // Port fix: the keystone is a personal summon that a relog or a restart takes away; a player who still has
        // 38729's objective open gets it back when they come to Kayn.
        void MoveInLineOfSight(Unit* who) override
        {
            if (Player* player = who->ToPlayer())
                if (player->GetQuestStatus(Quests::ReturnToTheBlackTemple) == QUEST_STATUS_INCOMPLETE
                    && me->IsWithinDist(player, 30.0f)
                    && !player->FindNearestGameObjectWithOptions(60.0f, { .GameObjectId = GameObjects::SargeriteKeystone }))
                {
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_kayn_sunfury_keystone: {} has 38729 open and no keystone - summoning it", player->GetName());
                    SummonKeystoneFor(player);
                }

            ScriptedAI::MoveInLineOfSight(who);
        }

    private:
        void SummonKeystoneFor(Player* player)
        {
            me->SummonGameObject(GameObjects::SargeriteKeystone, Positions::SargeriteKeystone,
                QuaternionData(), 0s, GO_SUMMON_TIMED_OR_CORPSE_DESPAWN, player->GetGUID());
        }
    };


    /*######
    ## 244439 Legion Communicator #1
    ## 244440 Legion Communicator #2
    ## CMSG_GAMEOBJECT_REPORT_USE -> talking-head conversation, then the
    ## gameobject is marked not selectable after use and remains spawned
    ######*/

    struct go_legion_communicator : public GameObjectAI
    {
        go_legion_communicator(GameObject* go) : GameObjectAI(go)
        {
            DetermineCommunicator();
        }

        bool OnReportUse(Player* player) override
        {
            // Port fix: per-player state - the objective is the latch, the communicator stays usable for others.
            if (player->IsQuestObjectiveComplete(Quests::AssaultOnMardum, _questObjective))
                return true;

            Conversation::CreateConversation(_conversationId, player, *player, player->GetGUID());
            player->KilledMonsterCredit(_killCreditEntry);
            return false;
        }

    private:
        uint32 _questObjective = 0;
        uint32 _conversationId = 0;
        uint32 _killCreditEntry = 0;

        void DetermineCommunicator()
        {
            switch (me->GetEntry())
            {
            case GameObjects::LegionCommunicator1:
                _questObjective = Objectives::LegionCommunicator1;
                _conversationId = Conversations::LegionCommunicatorReport1;
                _killCreditEntry = Creatures::LegionCommunicator1;
                break;
            case GameObjects::LegionCommunicator2:
                _questObjective = Objectives::LegionCommunicator2;
                _conversationId = Conversations::LegionCommunicatorReport2;
                _killCreditEntry = Creatures::LegionCommunicator2;
                break;
            default:
                break;
            }
        }
    };

    /*######
    ## 243968 Banner Doom Fortress      -> 96562 Ashtongue Stalker
    ## 243967 Banner Forge of Corruption -> 96564 Priestess of Dementia
    ## 243965 Banner Soul Engine         -> 96561 Coilskar Harpooner
    ## CMSG_GAMEOBJECT_REPORT_USE -> SetData on the trigger npc, which then
    ## sabotages the nearby Legion Devastator (npc_illidari_banner_trigger)
    ######*/

    struct go_mardum_illidari_banner : public GameObjectAI
    {
        go_mardum_illidari_banner(GameObject* go) : GameObjectAI(go)
        {
            DetermineTrigger();
        }

        bool OnReportUse(Player* player) override
        {
            // Port fix: per-player state. Every user whose banner credit is still open is credited, and the
            // devastator event runs on a personal clone of the trigger npc; the banner is never made unselectable.
            if (player->GetQuestStatus(Quests::StopTheBombardment) != QUEST_STATUS_INCOMPLETE)
                return true;

            // One sabotage per player at a time: the user's own trigger clone is still on its way.
            if (player->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = _triggerEntry, .IsSummon = true, .IgnorePhases = true, .PrivateObjectOwnerGuid = player->GetGUID() }))
                return true;

            player->KilledMonsterCredit(_killCreditEntry);
            TC_LOG_DEBUG("scripts.ai.mardum", "go_mardum_illidari_banner: {} report-use on {}, credit {}", player->GetName(), me->GetEntry(), _killCreditEntry);

            if (Creature* trigger = me->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = _triggerEntry, .IgnorePhases = true, .IgnorePrivateObjects = true }))
                if (TempSummon* clone = trigger->SummonPersonalClone(trigger->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 60s, 0, 0, player))
                    if (clone->AI())
                        clone->AI()->SetData(Misc::BannerTriggered, 1);

            return false;
        }

    private:
        uint32 _triggerEntry = 0;
        uint32 _killCreditEntry = 0;

        void DetermineTrigger()
        {
            switch (me->GetEntry())
            {
            case GameObjects::BannerDoomFortress:
                _triggerEntry = Creatures::AshtongueStalker;
                _killCreditEntry = Creatures::BannerKillCreditDoomFortress;
                break;
            case GameObjects::BannerForgeOfCorruption:
                _triggerEntry = Creatures::PriestessOfDementia;
                _killCreditEntry = Creatures::BannerKillCreditForgeOfCorruption;
                break;
            case GameObjects::BannerSoulEngine:
                _triggerEntry = Creatures::CoilskarHarpooner;
                _killCreditEntry = Creatures::BannerKillCreditSoulEngine;
                break;
            default:
                break;
            }
        }
    };

    /*######
    ## 245995 Spire Stabilizer ("Their Numbers Are Legion" 38819)
    ## 246012 Spire Stabilizer ("Their Numbers Are Legion" 38819)
    ## On spawn/respawn: every Spire of Woe Fire (101318,101321) in range channels
    ## 199707 Fel Beam onto the nearest Spire of Woe Bunny (101320).
    ## On use: the fire npcs and bunny despawn, the stabilizer follows 1s later.
    ######*/

    struct go_spire_stabilizer : public GameObjectAI
    {
        go_spire_stabilizer(GameObject* go) : GameObjectAI(go) { }

        void Reset() override
        {
            _used = false;
            _fireGuids.clear();
            _bunnyGuid.Clear();

            // Deferred one tick: Reset runs before AddToMap, and at initial
            // spawn the creatures may not be loaded in the grid yet.
            _scheduler.Schedule(1s, [this](TaskContext const& /*context*/)
            {
                SetupBeams();
            });
        }

        bool OnReportUse(Player* /*player*/) override
        {
            if (_used)
                return true;

            _used = true;

            for (ObjectGuid const& fireGuid : _fireGuids)
                if (Creature* fire = ObjectAccessor::GetCreature(*me, fireGuid))
                    fire->DespawnOrUnsummon();

            if (Creature* bunny = ObjectAccessor::GetCreature(*me, _bunnyGuid))
                bunny->DespawnOrUnsummon();

            me->DespawnOrUnsummon(0s, 30s); // port fix: (delay, respawn) - stefalwow had the arguments swapped (7200s, 1s)
            return false;
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        bool _used = false;
        std::vector<ObjectGuid> _fireGuids;
        ObjectGuid _bunnyGuid;
        TaskScheduler _scheduler;

        void SetupBeams()
        {
            Creature* bunny = me->FindNearestCreature(Creatures::SpireOfWoeBunny, Misc::SearchRange);
            if (!bunny)
                return;

            _bunnyGuid = bunny->GetGUID();

            std::list<Creature*> fires;
            me->GetCreatureListWithEntryInGrid(fires, Creatures::SpireOfWoeFire, Misc::SearchRange);
            me->GetCreatureListWithEntryInGrid(fires, Creatures::SpireOfWoeFire2, Misc::SearchRange);
            for (Creature* fire : fires)
            {
                _fireGuids.push_back(fire->GetGUID());
                fire->CastSpell(bunny, Spells::SpireOfWoeFelBeam, true);
            }
        }
    };

    /*######
    ## 246280 Cylinder Collision ("Their Numbers Are Legion" 38819)
    ## On spawn: summons the Well of Souls (102916) at the cylinder's position.
    ## GameObject::Create sets map/position before AIM_Initialize, so the
    ## position is already valid in the constructor.
    ######*/

    struct go_cylinder_collision : public GameObjectAI
    {
        go_cylinder_collision(GameObject* go) : GameObjectAI(go)
        {
            // Port fix: 246280 is also spawned outside Mardum; the Well of Souls is Count Nefarious' (38819) only.
            if (me->GetMapId() != Maps::Mardum)
                return;

            if (Creature* well = me->SummonCreature(Creatures::WellOfSouls, me->GetPosition()))
                PhasingHandler::SetAlwaysVisible(well, true, true);
        }
    };

    /*######
    ## 245728 Sargerite Keystone ("Return to the Black Temple" 38729)
    ## On use: 5s later the two phase-0 ELM bunnies beside it link with
    ## Fel Beam (first -> second); 5s after that the user is credited.
    ######*/

    struct go_sargerite_keystone : public GameObjectAI
    {
        go_sargerite_keystone(GameObject* go) : GameObjectAI(go) { }

        bool OnReportUse(Player* player) override
        {
            if (_used)
                return true;

            _used = true;
            me->SetFlag(GO_FLAG_NOT_SELECTABLE);

            ObjectGuid playerGuid = player->GetGUID();
            _scheduler.Schedule(5s, [this](TaskContext const& /*context*/)
            {
                std::list<Creature*> bunnies;
                me->GetCreatureListWithEntryInGrid(bunnies, Creatures::KeystoneFelBeamBunny, Misc::KeystoneBunnySearchRange);
                if (bunnies.size() >= 2)
                    bunnies.front()->CastSpell(bunnies.back(), Spells::KeystoneFelBeam, true);
            });
            _scheduler.Schedule(10s, [this, playerGuid](TaskContext const& /*context*/)
            {
                if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                    player->KilledMonsterCredit(Creatures::KeystoneActivatedCredit);
            });
            return false;
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        bool _used = false;
        TaskScheduler _scheduler;
    };

    /*######
    ## 244466 Fel Portal ("Return to the Black Temple" 38729)
    ## On reward: Back to Black Temple (192140) applies the fel screen effect and
    ## plays movie 471. player_mardum_back_to_black_temple::OnMovieComplete then
    ## removes the aura, teleports the player out and sets their homebind.
    ######*/

    struct go_fel_portal : public GameObjectAI
    {
        go_fel_portal(GameObject* go) : GameObjectAI(go) { }

        void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
        {
            if (quest->GetQuestId() != Quests::ReturnToTheBlackTemple)
                return;

            // Port fix: 192140 is quest_template.RewardSpell of 38729 and is cast by the reward itself; only the
            // fallback for a client that never completes the movie stays here.

            // Fallback: if the client kills the movie without ever sending
            // CMSG_COMPLETE_MOVIE, run the completion once it can no longer be
            // playing anyway so the player is not stranded under the overlay.
            // This was an observed bug within the client where after movie plays
            // for the first time it will stop working on subsequent runs
            player->m_Events.AddEventAtOffset([player]()
            {
                if (player->HasAura(Spells::BackToBlackTemple))
                    sScriptMgr->OnMovieComplete(player, Movies::BackToBlackTemple);
            }, 180s);
        }
    };


    // 39279 - Assault on Mardum (bonus objective, auto-granted to Demon Hunters entering Mardum)
    class player_mardum_assault_bonus_objective : public PlayerScript
    {
    public:
        player_mardum_assault_bonus_objective() : PlayerScript("player_mardum_assault_bonus_objective") { }

        void OnQuestStatusChange(Player* player, uint32 questId) override
        {
            if (questId != Quests::TheInvasionBegins)
                return;

            QuestStatus status = player->GetQuestStatus(questId);

            if (status == QUEST_STATUS_REWARDED)
                TryGrant(player);
        }

    private:
        void TryGrant(Player* player)
        {
            if (player->GetClass() != CLASS_DEMON_HUNTER || player->GetMapId() != Maps::Mardum)
                return;

            // QUEST_STATUS_NONE only when never taken (or abandoned) - skips in-log, complete and rewarded
            if (player->GetQuestStatus(Quests::AssaultOnMardum) != QUEST_STATUS_NONE)
                return;

            if (Quest const* quest = sObjectMgr->GetQuestTemplate(Quests::AssaultOnMardum))
                if (player->CanAddQuest(quest, false))
                    player->AddQuest(quest, nullptr);
        }
    };

    // 38727/38819/38725 - Illidari assault quests; 569 - Illidari Foothold
    // Once all three are taken, the last accept schedules the briefing conversation.
    static bool IsAssaultQuest(uint32 questId)
    {
        return questId == Quests::StopTheBombardment
            || questId == Quests::TheirNumbersAreLegion
            || questId == Quests::IntoTheFoulCreche;
    }

    // "Taken" = in the quest log (not abandoned).
    static bool AllAssaultQuestsTaken(Player* player)
    {
        for (uint32 questId : { Quests::StopTheBombardment, Quests::TheirNumbersAreLegion, Quests::IntoTheFoulCreche })
        {
            QuestStatus status = player->GetQuestStatus(questId);
            if (status == QUEST_STATUS_NONE)
                return false;
        }
        return true;
    }

    class player_mardum_illidari_foothold : public PlayerScript
    {
    public:
        player_mardum_illidari_foothold() : PlayerScript("player_mardum_illidari_foothold") { }

        void OnQuestStatusChange(Player* player, uint32 questId) override
        {
            // Only a fresh accept/re-accept of an assault quest can complete the set;
            // this also fires on other status changes so both conditions are checked.
            if (!IsAssaultQuest(questId) || player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
                return;

            if (!AllAssaultQuestsTaken(player))
                return;

            // Scheduled on the player's EventProcessor so it is dropped on logout;
            // the in-log re-check cancels it if a quest is abandoned in the window.
            player->m_Events.AddEventAtOffset([player]()
            {
                if (AllAssaultQuestsTaken(player))
                    Conversation::CreateConversation(Conversations::IllidariFoothold, player, *player, player->GetGUID(), nullptr);
            }, 30s);
        }
    };

    // 38729 - Return to the Black Temple
    // Spell 192140 applies the fel screen effect (aura 260, misc 827) and
    // triggers movie 471. When the client reports the movie finished or
    // skipped, the player is teleported to the Fel Hammer and bound there.
    class player_mardum_back_to_black_temple : public PlayerScript
    {
    public:
        player_mardum_back_to_black_temple() : PlayerScript("player_mardum_back_to_black_temple") { }

        void OnMovieComplete(Player* player, uint32 movieId) override
        {
            // The aura marks a player mid-sequence; removing it makes re-entry safe.
            if (movieId != Movies::BackToBlackTemple || !player->HasAura(Spells::BackToBlackTemple))
                return;

            player->RemoveAurasDueToSpell(Spells::BackToBlackTemple);
            player->CastSpell(player, Spells::TeleportVaultOfWardens, true);
            player->m_Events.AddEventAtOffset([player]()
            {
                player->SetHomebind(player->GetWorldLocation(), Misc::KeystoneReturnBindArea);
            }, 1s);
        }

        // Covers relogging while the movie was playing - the aura survives the
        // logout but CMSG_COMPLETE_MOVIE will never arrive for it.
        void OnLogin(Player* player, bool /*firstLogin*/) override
        {
            if (player->HasAura(Spells::BackToBlackTemple) &&
                player->GetQuestRewardStatus(Quests::ReturnToTheBlackTemple))
                OnMovieComplete(player, Movies::BackToBlackTemple);
        }
    };


    // 39663 - On Felbat Wings (quest_template_addon.ScriptName)
    // Port fix: stefalwow moved and force-despawned the shared Foothold Kayn, Kor'vas, Cyana and Allari for every
    // player. The escort here runs on personal clones of the four; the shared hub NPCs never move or despawn.
    class quest_on_felbat_wings : public QuestScript
    {
    public:
        quest_on_felbat_wings() : QuestScript("quest_on_felbat_wings") { }

        void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
        {
            if (newStatus != QUEST_STATUS_INCOMPLETE)
                return;

            Creature* kayn = player->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = Creatures::KaynFoothold, .IgnorePhases = true, .IgnorePrivateObjects = true });
            if (!kayn)
                return;

            TempSummon* kaynClone = kayn->SummonPersonalClone(kayn->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 40s, 0, 0, player);
            if (!kaynClone)
                return;

            std::vector<ObjectGuid> escort{ kaynClone->GetGUID() };
            for (uint32 entry : { Creatures::KorvasFoothold, Creatures::CyanaFoothold, Creatures::AllariFoothold })
                if (Creature* follower = player->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = entry, .IgnorePhases = true, .IgnorePrivateObjects = true }))
                    if (TempSummon* clone = follower->SummonPersonalClone(follower->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 40s, 0, 0, player))
                    {
                        clone->GetMotionMaster()->MoveFollow(kaynClone, Misc::FelbatWingsFollowDist);
                        escort.push_back(clone->GetGUID());
                    }

            TC_LOG_DEBUG("scripts.ai.mardum", "quest_on_felbat_wings: {} accepted - {} personal escort clones", player->GetName(), escort.size());

            // Shared-state check: the four shared hub NPCs, live, at the accept and after the clones are gone.
            std::vector<ObjectGuid> shared;
            for (uint32 entry : { Creatures::KaynFoothold, Creatures::KorvasFoothold, Creatures::CyanaFoothold, Creatures::AllariFoothold })
                if (Creature* npc = player->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = entry, .IgnorePhases = true, .IgnorePrivateObjects = true }))
                    shared.push_back(npc->GetGUID());
            auto logShared = [shared](Player* p, char const* when)
            {
                for (ObjectGuid guid : shared)
                {
                    Creature* npc = ObjectAccessor::GetCreature(*p, guid);
                    TC_LOG_DEBUG("scripts.ai.mardum", "quest_on_felbat_wings: {} shared {} ({}) {} at ({:.1f}, {:.1f}, {:.1f}) alive {}",
                        when, guid.GetEntry(), guid.ToString(), npc ? "present" : "MISSING",
                        npc ? npc->GetPositionX() : 0.f, npc ? npc->GetPositionY() : 0.f, npc ? npc->GetPositionZ() : 0.f, npc && npc->IsAlive());
                }
            };
            logShared(player, "accept");
            player->m_Events.AddEventAtOffset([player, logShared]() { logShared(player, "accept+45s"); }, 45s);

            kaynClone->m_Events.AddEventAtOffset([kaynClone, escort]()
            {
                for (ObjectGuid guid : escort)
                    if (Creature* npc = ObjectAccessor::GetCreature(*kaynClone, guid))
                        npc->Mount(Misc::FelSaberMountDisplay);
            }, 3s);

            kaynClone->m_Events.AddEventAtOffset([kaynClone]()
            {
                kaynClone->GetMotionMaster()->MovePath(
                    WaypointPath(Misc::FelbatWingsPathId, {
                        WaypointNode(0, 1418.64f, 1753.663f, 55.6051f),
                        WaypointNode(1, 1452.15f, 1688.47f, 47.3072f)
                    }, WaypointMoveType::Run, WaypointPathFlags::None), false);
            }, 5s);
        }
    };


    // 191466 - Illidari Reinforcements (5s periodic dummy, Mardum-only area aura)
    // In combat, periodically summons one of the three Illidari helpers for the
    // player - never a second one while any of them is still out.
    class spell_illidari_reinforcements : public AuraScript
    {
        void HandlePeriodic(AuraEffect const* /*aurEff*/)
        {
            Unit* target = GetTarget();
            if (!target->IsInCombat())
                return;

            for (uint32 entry : { Creatures::SummonedAshtongueStalker,
                                  Creatures::CoilskarSeaCaller,
                                  Creatures::ShivarraDestroyer })
            {
                std::list<TempSummon*> minions;
                target->GetAllMinionsByEntry(minions, entry);
                if (!minions.empty())
                    return;
            }

            static constexpr uint32 SummonSpells[3] =
            {
                Spells::SummonAshtongueStalker,
                Spells::SummonCoilskarSeaCaller,
                Spells::SummonShivarraDestroyer
            };
            target->CastSpell(target, SummonSpells[urand(0, 2)], true);
        }

        void Register() override
        {
            OnEffectPeriodic += AuraEffectPeriodicFn(spell_illidari_reinforcements::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        }
    };


    // 10195 - Carrion Storm areatrigger (create-properties 5494, visual spell 198947)
    // applies 199035 to enemies standing inside; cleared on exit or AT removal
    struct at_nefarious_carrion_storm : AreaTriggerAI
    {
        at_nefarious_carrion_storm(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

        void OnUnitEnter(Unit* unit) override
        {
            if (Unit* caster = at->GetCaster())
                if (caster->IsValidAttackTarget(unit))
                    caster->CastSpell(unit, Spells::NefariousCarrionStormAura, true);
        }

        void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
        {
            unit->RemoveAurasDueToSpell(Spells::NefariousCarrionStormAura);
        }
    };

    // 5127 - Fel Beam areatrigger
    // units inside self-cast 194811 (NoCaster, Negative) on sniff; removed on exit
    struct at_fel_beam : AreaTriggerAI
    {
        at_fel_beam(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

        void OnUnitEnter(Unit* unit) override
        {
            if (Unit* caster = at->GetCaster())
                if (caster->IsValidAttackTarget(unit))
                    unit->CastSpell(unit, Spells::FelBeamDamage, true);
        }

        void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
        {
            unit->RemoveAurasDueToSpell(Spells::FelBeamDamage);
        }
    };

}

void AddSC_zone_mardum()
{
    RegisterCreatureAI(npc_doom_commander_beliash);
    new playerchoice_fel_secrets();

    // Creature
    RegisterCreatureAI(npc_kayn_sunfury_invasion_begins);
    RegisterCreatureAI(npc_jayce_darkweaver_invasion_begins);
    RegisterCreatureAI(npc_allari_the_souleater_invasion_begins);
    RegisterCreatureAI(npc_korvas_bloodthorn_invasion_begins);
    RegisterCreatureAI(npc_sevis_brightflame_invasion_begins);
    RegisterCreatureAI(npc_cyana_nightglaive_invasion_begins);
    RegisterCreatureAI(npc_illidari_fighting_invasion_begins);
    RegisterCreatureAI(npc_inquisitor_baleful_molten_shore);
    RegisterCreatureAI(npc_baleful_beaming_eye);
    RegisterCreatureAI(npc_sevis_brightflame_shivarra_gateway);
    RegisterCreatureAI(npc_fel_lord_caza_cryptic_hollow);
    RegisterCreatureAI(npc_cyana_nightglaive_fel_hammer);

    // AISelector
    new FactoryCreatureScript<CreatureAI, &KaynSunfuryNearLegionBannerAISelector>("npc_kayn_sunfury_ashtongue_intro");
    new FactoryCreatureScript<CreatureAI, &SevisBrightflameAshtongueGatewayAISelector>("npc_sevis_brightflame_ashtongue_gateway_private");
    new FactoryCreatureScript<CreatureAI, &SevisBrightflameCoilskarGatewayAISelector>("npc_sevis_brightflame_coilskar_gateway_private");
    new FactoryCreatureScript<CreatureAI, &CyanaNightglaiveFreedAISelector>("npc_cyana_nightglaive_freed_private");
    new FactoryCreatureScript<CreatureAI, &IzalWhitemoonFreedAISelector>("npc_izal_whitemoon_freed_private");
    new FactoryCreatureScript<CreatureAI, &BelathDawnbladeFreedAISelector>("npc_belath_dawnblade_freed_private");
    new FactoryCreatureScript<CreatureAI, &MannethrelDarkstarFreedAISelector>("npc_mannethrel_darkstar_freed_private");
    new FactoryCreatureScript<CreatureAI, &JayceDarkweaverCrypticHollowAISelector>("npc_jayce_darkweaver_cryptic_hollow");
    new FactoryCreatureScript<CreatureAI, &DemonHunterHiddenNoMoreAISelector>("npc_demon_hunter_hidden_no_more_private");
    new FactoryCreatureScript<CreatureAI, &BasicHiddenNoMoreAISelector>("npc_basic_hidden_no_more_private");

    // AreaTrigger
    RegisterAreaTriggerAI(at_enter_the_illidari_ashtongue_allari_killcredit);
    RegisterAreaTriggerAI(at_enter_the_illidari_shivarra_conversation);
    RegisterAreaTriggerAI(at_fel_lord_caza_intro);
    RegisterAreaTriggerAI(at_fel_lord_caza_fel_infusion);
    RegisterAreaTriggerAI(at_fel_lord_caza_throw_axe_knockback);

    // EventScript
    new event_sevis_sacrifice_player();
    new event_sevis_sacrifice_self();

    // Conversation
    RegisterConversationAI(conversation_the_invasion_begins);

    // Scene
    new scene_demonhunter_intro();
    new scene_enter_the_illidari_ashtongue();
    new scene_enter_the_illidari_coilskar();

    // Quests
    new quest_enter_the_illidari_shivarra();
    new quest_hidden_no_more();

    // Spells
    RegisterSpellScript(spell_demon_hunter_intro_aura);
    RegisterSpellScript(spell_accepting_felsaber_gift);
    RegisterSpellScript(spell_mardum_baleful_legion_aegis);
    RegisterSpellScript(spell_mardum_coloss_infernal_smash_selector);
    RegisterSpellScript(spell_mardum_baleful_beaming_gaze_selector);
    RegisterSpellScript(spell_give_me_sight_beyond_sight_periodic);
    RegisterSpellScriptWithArgs(spell_freed_killcredit_set_them_free<NPC_CYANA_NIGHTGLAIVE_FREED>, "spell_cyana_nightglaive_killcredit_set_them_free");
    RegisterSpellScriptWithArgs(spell_freed_killcredit_set_them_free<NPC_IZAL_WHITEMOON_FREED>, "spell_izal_whitemoon_killcredit_set_them_free");
    RegisterSpellScriptWithArgs(spell_freed_killcredit_set_them_free<NPC_BELATH_DAWNBLADE_FREED>, "spell_belath_dawnblade_killcredit_set_them_free");
    RegisterSpellScriptWithArgs(spell_freed_killcredit_set_them_free<NPC_MANNETHREL_DARKSTAR_FREED>, "spell_mannethrel_darkstar_killcredit_set_them_free");
    RegisterSpellScript(spell_fel_lord_caza_throwing_axe_selector);
    RegisterSpellScript(spell_fel_lord_caza_dies_02);
    RegisterSpellScript(spell_fel_lord_caza_disarmed);

    // stefalwow Mardum port
    {
        using namespace Scripts::BrokenIsles::Mardum;
        RegisterCreatureAI(npc_fel_spreader);
        RegisterCreatureAI(npc_ashtongue_mystic);
        RegisterCreatureAI(npc_jace_darkweaver);
        RegisterCreatureAI(npc_coilskar_sea_caller);
        RegisterCreatureAI(npc_legion_devastator);
        RegisterCreatureAI(npc_legion_command_center);
        RegisterCreatureAI(npc_king_voras);
        RegisterCreatureAI(npc_illidari_banner_trigger);
        RegisterCreatureAI(npc_doom_fortress_stabilizer);
        RegisterCreatureAI(npc_overseer_brutarg);
        RegisterCreatureAI(npc_count_nefarious);
        RegisterCreatureAI(npc_wounded_demon_hunter);
        RegisterCreatureAI(npc_well_of_souls);
        RegisterCreatureAI(npc_general_volroth);
        RegisterCreatureAI(npc_korvas_bloodthorn_foul_creche);
        RegisterCreatureAI(npc_prolifica);
        RegisterCreatureAI(npc_lady_stheno);
        RegisterCreatureAI(npc_brood_queen_tyranna);
        RegisterCreatureAI(npc_keystone_downstairs_kill_credit);
        RegisterCreatureAI(npc_kayn_sunfury_keystone);
        RegisterGameObjectAI(go_legion_communicator);
        RegisterGameObjectAI(go_mardum_illidari_banner);
        RegisterGameObjectAI(go_spire_stabilizer);
        RegisterGameObjectAI(go_cylinder_collision);
        RegisterGameObjectAI(go_sargerite_keystone);
        RegisterGameObjectAI(go_fel_portal);
        new player_mardum_assault_bonus_objective();
        new player_mardum_illidari_foothold();
        new player_mardum_back_to_black_temple();
        new quest_on_felbat_wings();
        RegisterSpellScript(spell_illidari_reinforcements);
        RegisterAreaTriggerAI(at_nefarious_carrion_storm);
        RegisterAreaTriggerAI(at_fel_beam);
    }
}
