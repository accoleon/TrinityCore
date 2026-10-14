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
#include "Containers.h"
#include "Conversation.h"
#include "ConversationAI.h"
#include "CreatureAIImpl.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Log.h"
#include "ScriptedCreature.h"
#include "SmoothPhasing.h"
#include "TemporarySummon.h"

enum ToGhostlandsData
{
    NPC_SUMMONED_HIGH_ELF_RANGER        = 130919,
    NPC_ALLERIA_PERSONAL                = 126321, // item 529: retail Alleria Windrunner (questgiver) as the owner-only clone; others keep seeing the shared 130919 "High Elf Ranger"

    QUEST_TO_GHOSTLANDS                 = 49787,

    CONVO_SANCTUM_OF_THE_MOON           = 6467,
    CONVO_SANCTUM_OF_THE_MOON_FOLLOWUP  = 6634,
    CONVO_ANDILIEN_ESTATE               = 6469,
    CONVO_ANDILIEN_ESTATE_FOLLOWUP      = 6479,
    CONVO_DAWNSPAIR_SPIRE               = 6470,
    CONVO_DAWNSPAIR_SPIRE_UP            = 6637,
    CONVO_DAWNSPAIR_SPIRE_FOLLOWUP      = 6471,

    CONVO_ACTOR_HIGH_ELF_RANGER         = 61831
};

// 6468 - Conversation
class conversation_high_elf_ranger_to_ghostlands : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnCreate(Unit* creator) override
    {
        Creature* highElfRanger = creator->FindNearestCreatureWithOptions(20.0f, { .CreatureId = NPC_SUMMONED_HIGH_ELF_RANGER, .IgnorePhases = true, .OwnerGuid = creator->GetGUID() });
        if (!highElfRanger)
            return;

        conversation->AddActor(CONVO_ACTOR_HIGH_ELF_RANGER, 0, highElfRanger->GetGUID());
        conversation->Start();
    }
};

// 6478 - Conversation
// 6635 - Conversation
template<uint32 ConversationId>
class conversation_ghostlands_start_convo_on_end : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnStart() override
    {
        conversation->m_Events.AddEvent([conversation = conversation]()
        {
            Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner());
            if (!player)
                return;

            Conversation::CreateConversation(ConversationId, player, *player, player->GetGUID(), nullptr, true);
        }, conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()));
    }
};

// 6636 - Conversation
class conversation_dawnspair_spire_to_ghostlands : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    static constexpr Position AlleriaMoveToBookPosition = { 7835.05f, -7913.11f, 308.2204f };

    enum DawnspairSpireConvoData
    {
        POINT_ALLERIA_MOVE_TO_BOOK = 1
    };

    void OnCreate(Unit* creator) override
    {
        Creature* highElfRanger = creator->FindNearestCreatureWithOptions(20.0f, { .CreatureId = NPC_SUMMONED_HIGH_ELF_RANGER, .IgnorePhases = true, .OwnerGuid = creator->GetGUID() });
        if (!highElfRanger)
            return;

        Player* owner = creator->ToPlayer();
        if (!owner)
            return;
        // Personal clone with its own template: the owner sees "Alleria Windrunner", everybody else the shared 130919 "High Elf Ranger".
        SmoothPhasingInfo smoothPhasingInfo{ highElfRanger->GetGUID(), true, true };
        TempSummon* alleriaClone = highElfRanger->GetMap()->SummonCreature(NPC_ALLERIA_PERSONAL, highElfRanger->GetPosition(), nullptr, 0s, owner, 0, 0, owner->GetGUID(), &smoothPhasingInfo); // despawn on map change, quest remove, logout
        if (!alleriaClone)
            return;

        alleriaClone->GetMotionMaster()->MovePoint(POINT_ALLERIA_MOVE_TO_BOOK, AlleriaMoveToBookPosition, true, {}, {}, MovementWalkRunSpeedSelectionMode::ForceWalk);
    }

    void OnStart() override
    {
        conversation->m_Events.AddEvent([conversation = conversation]()
        {
            Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner());
            if (!player)
                return;

            Conversation::CreateConversation(CONVO_DAWNSPAIR_SPIRE_FOLLOWUP, player, *player, player->GetGUID(), nullptr, true);
        }, conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()));
    }
};

// 6471 - Conversation
class conversation_dawnspair_spire_followup_to_ghostlands : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    static constexpr Position AlleriaOpenRiftPosition = { 7832.54f, -7913.34f, 308.2204f };

    enum DawnspairSpireFollowupConvoData
    {
        POINT_ALLERIA_OPEN_PORTAL = 2
    };

    void OnCreate(Unit* creator) override
    {
        Creature* alleriaClone = creator->FindNearestCreatureWithOptions(20.0f, { .CreatureId = NPC_ALLERIA_PERSONAL, .IgnorePhases = true, .PrivateObjectOwnerGuid = creator->GetGUID() });
        if (!alleriaClone)
            return;

        conversation->AddActor(CONVO_ACTOR_HIGH_ELF_RANGER, 0, alleriaClone->GetGUID());
        conversation->Start();
    }

    void OnStart() override
    {
        conversation->m_Events.AddEvent([conversation = conversation]()
        {
            Creature* alleriaClone = conversation->GetActorCreature(0);
            if (!alleriaClone)
                return;

            alleriaClone->GetMotionMaster()->MovePoint(POINT_ALLERIA_OPEN_PORTAL, AlleriaOpenRiftPosition, true, {}, {}, MovementWalkRunSpeedSelectionMode::ForceWalk);

        }, conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()));
    }
};

// 100 - Ghostlands - Sanctum of the Moon
// 101 - Ghostlands - Andilien Estate
// 102 - Ghostlands - Dawnspair Spire
// 103 - Ghostlands - Dawnspair Spire second floor
template<uint32 QuestId, uint32 ConversationId>
struct at_ghostlands_conversation_to_ghostlands : AreaTriggerAI
{
    at_ghostlands_conversation_to_ghostlands(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) {}

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            return;

        Conversation::CreateConversation(ConversationId, player, *player, player->GetGUID(), nullptr, true);
    }
};

// Owner logs in near the Dawnspair Spire with 49787 done/active or 48962 active: the owner-only Alleria clone comes back after a short delay (retail
// shows 'High Elf Ranger' for a few seconds first).
class player_ghostlands_alleria_relog : public PlayerScript
{
public:
    player_ghostlands_alleria_relog() : PlayerScript("player_ghostlands_alleria_relog") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        player->m_Events.AddEventAtOffset([player]()
        {
            if (player->GetMapId() != 530 || !player->IsInWorld())
                return;
            bool wanted = player->GetQuestStatus(QUEST_TO_GHOSTLANDS) == QUEST_STATUS_REWARDED || player->GetQuestStatus(QUEST_TO_GHOSTLANDS) == QUEST_STATUS_COMPLETE
                || player->GetQuestStatus(48962) == QUEST_STATUS_INCOMPLETE;
            if (!wanted || player->GetQuestStatus(48962) == QUEST_STATUS_REWARDED)
                return;
            if (player->GetExactDist2d(7832.54f, -7913.34f) > 60.0f)
                return;
            if (player->FindNearestCreatureWithOptions(80.0f, { .CreatureId = NPC_ALLERIA_PERSONAL, .IgnorePhases = true, .PrivateObjectOwnerGuid = player->GetGUID() }))
                return;
            Creature* ranger = player->FindNearestCreatureWithOptions(80.0f, { .CreatureId = NPC_SUMMONED_HIGH_ELF_RANGER, .IgnorePhases = true, .OwnerGuid = player->GetGUID() });
            Position pos = ranger ? ranger->GetPosition() : Position(7832.54f, -7913.34f, 308.2204f, 0.0f);
            SmoothPhasingInfo info{ ranger ? ranger->GetGUID() : ObjectGuid::Empty, true, true };
            player->GetMap()->SummonCreature(NPC_ALLERIA_PERSONAL, pos, nullptr, 0s, player, 0, 0, player->GetGUID(), ranger ? &info : nullptr);
            TC_LOG_INFO("scripts.telogrus", "ghostlands: relog Alleria clone for {} (ranger {})", player->GetName(), ranger ? "found" : "none");
        }, 3s);
    }
};

void AddSC_ghostlands()
{
    // Conversation
    RegisterConversationAI(conversation_high_elf_ranger_to_ghostlands);
    RegisterConversationAI(conversation_dawnspair_spire_to_ghostlands);
    RegisterConversationAI(conversation_dawnspair_spire_followup_to_ghostlands);

    new player_ghostlands_alleria_relog();

    new player_ghostlands_alleria_relog();

    // Conversation Template
    new GenericConversationScript<conversation_ghostlands_start_convo_on_end<CONVO_SANCTUM_OF_THE_MOON_FOLLOWUP>>("conversation_sanctum_of_the_moon_to_ghostlands");
    new GenericConversationScript<conversation_ghostlands_start_convo_on_end<CONVO_ANDILIEN_ESTATE_FOLLOWUP>>("conversation_andilien_estate_to_ghostlands");

    // Areatrigger Template
    new GenericAreaTriggerEntityScript<at_ghostlands_conversation_to_ghostlands<QUEST_TO_GHOSTLANDS, CONVO_SANCTUM_OF_THE_MOON>>("at_ghostlands_sanctum_of_the_moon_conversation");
    new GenericAreaTriggerEntityScript<at_ghostlands_conversation_to_ghostlands<QUEST_TO_GHOSTLANDS, CONVO_ANDILIEN_ESTATE>>("at_ghostlands_andilien_estate_conversation");
    new GenericAreaTriggerEntityScript<at_ghostlands_conversation_to_ghostlands<QUEST_TO_GHOSTLANDS, CONVO_DAWNSPAIR_SPIRE>>("at_ghostlands_dawnspair_spire_conversation");
    new GenericAreaTriggerEntityScript<at_ghostlands_conversation_to_ghostlands<QUEST_TO_GHOSTLANDS, CONVO_DAWNSPAIR_SPIRE_UP>>("at_ghostlands_dawnspair_spire_second_floor_conversation");
}
