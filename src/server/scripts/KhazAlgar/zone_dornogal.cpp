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

#include "Containers.h"
#include "Conversation.h"
#include "ConversationAI.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellDefines.h"
#include "TemporarySummon.h"

enum TheExpeditionAwaitsData
{
    NPC_CHIEF_OFFICER_HAMMERFLANGE  = 236055,
    NPC_GREASMONKEY_SURVEYOR        = 234986,
    NPC_ZEPPELIN_ENGINEER           = 234231
};

// 27051 - Conversation
class conversation_dawn_accept_the_expedition_awaits : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnCreate(Unit* creator) override
    {
        if (Creature* hammerflangeObject = GetClosestCreatureWithOptions(creator, 15.0f, { .CreatureId = NPC_CHIEF_OFFICER_HAMMERFLANGE, .IgnorePhases = true }))
            hammerflangeObject->SummonPersonalClone(hammerflangeObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());

        if (Creature* surveyorObject = GetClosestCreatureWithOptions(creator, 15.0f, { .CreatureId = NPC_GREASMONKEY_SURVEYOR, .IgnorePhases = true }))
            surveyorObject->SummonPersonalClone(surveyorObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());

        if (Creature* engineerObject = GetClosestCreatureWithOptions(creator, 15.0f, { .CreatureId = NPC_ZEPPELIN_ENGINEER, .IgnorePhases = true }))
            engineerObject->SummonPersonalClone(engineerObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());

        conversation->Start();
    }
};

// The Vault of Memory sub-chain of the War Within campaign: 83271 "There's Always Another Secret" ->
// 83286 "What's Hidden Beneath Dornogal" -> 83315 "Preparing for the Unknown" (roadmap item 761).
namespace VaultOfMemory
{
    namespace Quests
    {
        static constexpr uint32 AlwaysAnotherSecret        = 83271;
        static constexpr uint32 HiddenBeneathDornogal      = 83286;
    }

    namespace Credits
    {
        static constexpr uint32 WaygateActivated            = 226017;   // 83271 StorageIndex 0
        static constexpr uint32 TalkToDagran                = 226010;   // 83271 StorageIndex 1
        static constexpr uint32 WaygateUsed                 = 226020;   // 83271 StorageIndex 2
    }

    namespace Spells
    {
        static constexpr uint32 TeleportToTheArchives       = 454773;   // 252 TELEPORT_UNITS to spell_target_position
        static constexpr uint32 PuzzleSolvedCredit          = 455150;   // 90 KILL_CREDIT 226107
    }

    namespace Gossip
    {
        static constexpr uint32 MenuDagran                  = 90531;
        static constexpr int32 OptionImReady                = 122851;
        static constexpr uint32 MenuDeactivatedWaygate      = 90532;
        static constexpr int32 OptionTapTheWaygate          = 122852;
        static constexpr uint32 MenuCentralArchivesConsole  = 35273;    // gameobject_template 453747 Data19
        static constexpr int32 OptionRestartTheConsole      = 122926;
    }

    namespace Conversations
    {
        static constexpr uint32 BrintheValidatedDestination = 905312;   // ConversationLine 71102 / broadcast 266594
        static constexpr uint32 DagranItWorks               = 905313;   // ConversationLine 71108 / broadcast 266599
    }

    /// The offered option \a gossipListId of \a menuId is the one with GossipOptionID \a optionId.
    static bool IsSelectedOption(Player* player, uint32 menuId, uint32 gossipListId, uint32 expectedMenuId, int32 optionId)
    {
        if (menuId != expectedMenuId)
            return false;
        GossipMenuItem const* item = player->PlayerTalkClass->GetGossipMenu().GetItemByIndex(gossipListId);
        return item && item->GossipOptionID == optionId;
    }

    /// The objective crediting \a creditEntry is done: true once the quest is rewarded (it has left the quest log and
    /// its slot), false while it is not in the log.
    static bool HasObjectiveCredit(Player* player, uint32 questId, uint32 creditEntry)
    {
        if (player->GetQuestRewardStatus(questId))
            return true;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        uint16 const slot = player->FindQuestSlot(questId);
        if (!quest || slot >= MAX_QUEST_LOG_SIZE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == creditEntry)
                return player->IsQuestObjectiveComplete(slot, quest, objective);
        return false;
    }
}

// 217859 - Dagran Thaurissan II (The Archive, Dornogal)
struct npc_dagran_thaurissan_ii_archive : public ScriptedAI
{
    npc_dagran_thaurissan_ii_archive(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        using namespace VaultOfMemory;
        if (!IsSelectedOption(player, menuId, gossipListId, Gossip::MenuDagran, Gossip::OptionImReady))
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::AlwaysAnotherSecret) != QUEST_STATUS_INCOMPLETE)
            return true;

        player->KilledMonsterCredit(Credits::TalkToDagran, me->GetGUID());
        // Speaker Brinthe answers from the Archive's console: "I have validated a destination for the teleporter..."
        Conversation::CreateConversation(Conversations::BrintheValidatedDestination, player, *player, player->GetGUID());
        return true;
    }
};

// 453194 - Deactivated Waygate (The Archive, Dornogal)
// The first use offers "<Gently tap the center of the waypoint.>", which activates the waygate (226017); once it is
// active, a use casts 454773 Teleport to the Archives (MA) on the player and counts as 226020 "Waygate used".
struct go_dornogal_deactivated_waygate : public GameObjectAI
{
    go_dornogal_deactivated_waygate(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace VaultOfMemory;
        if (player->GetQuestStatus(Quests::AlwaysAnotherSecret) == QUEST_STATUS_NONE
            || !HasObjectiveCredit(player, Quests::AlwaysAnotherSecret, Credits::WaygateActivated))
        {
            player->PrepareGossipMenu(me, Gossip::MenuDeactivatedWaygate, true);
            player->SendPreparedGossip(me);
            return true;
        }

        if (player->CastSpell(player, Spells::TeleportToTheArchives, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID())) == SPELL_CAST_OK
            && player->GetQuestStatus(Quests::AlwaysAnotherSecret) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(Credits::WaygateUsed, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        using namespace VaultOfMemory;
        if (!IsSelectedOption(player, menuId, gossipListId, Gossip::MenuDeactivatedWaygate, Gossip::OptionTapTheWaygate))
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::AlwaysAnotherSecret) != QUEST_STATUS_INCOMPLETE)
            return true;

        player->KilledMonsterCredit(Credits::WaygateActivated, me->GetGUID());
        // Dagran: "It works! Oh, I hope it's more books or gems... Let's go!"
        Conversation::CreateConversation(Conversations::DagranItWorks, player, *player, player->GetGUID());
        return true;
    }
};

// 453747 - Central Archives Console (Vault of Memory)
// The orb puzzle is a client UI; the server side is the gossip option and the puzzle's credit spell.
struct go_central_archives_console : public GameObjectAI
{
    go_central_archives_console(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        using namespace VaultOfMemory;
        if (!IsSelectedOption(player, menuId, gossipListId, Gossip::MenuCentralArchivesConsole, Gossip::OptionRestartTheConsole))
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::HiddenBeneathDornogal) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, Spells::PuzzleSolvedCredit, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID()));
        return true;
    }
};

void AddSC_zone_dornogal()
{
    // Conversation
    RegisterConversationAI(conversation_dawn_accept_the_expedition_awaits);

    // Vault of Memory (roadmap item 761)
    RegisterCreatureAI(npc_dagran_thaurissan_ii_archive);
    RegisterGameObjectAI(go_dornogal_deactivated_waygate);
    RegisterGameObjectAI(go_central_archives_console);
}
