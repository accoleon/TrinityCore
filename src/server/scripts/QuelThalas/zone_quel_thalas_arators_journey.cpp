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
#include "Conversation.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"

namespace Scripts::QuelThalas::AratorsJourney
{
    namespace Quests
    {
        static constexpr uint32 TheSunwalkerPath = 86845;
        static constexpr uint32 RelinquishingRelics = 86902;
    }

    namespace Objectives
    {
        static constexpr uint32 RemainingRelicsGiven = 464391;
    }

    namespace Creatures
    {
        static constexpr uint32 MehlarDawnblade = 248321;
        static constexpr uint32 Salandria = 248322;
        static constexpr uint32 TaeliaFordragon = 248323;
        static constexpr uint32 Valunei = 248326;
        static constexpr uint32 AratorHammerfall = 248348;
        static constexpr uint32 FaolHammerfall = 246413;
        static constexpr uint32 CreditReadyToDepart = 237511;
        static constexpr uint32 CreditPortalCreated = 264111;
    }

    namespace Conversations
    {
        static constexpr uint32 TaeliaTakesRelic = 983620;
        static constexpr uint32 ValuneiTakesRelic = 983621;
        static constexpr uint32 MehlarTakesRelic = 983622;
        static constexpr uint32 SalandriaTakesRelic = 983623;
        static constexpr uint32 VelenTakesRelics = 985608;
        static constexpr uint32 ArrivalInHammerfall = 980026;
    }

    namespace Texts
    {
        static constexpr uint32 VelenThanks = 923962301;
    }

// 248321 - Mehlar Dawnblade
// 248322 - Salandria
// 248323 - Taelia Fordragon
// 248326 - Valunei
struct npc_sunwell_relic_recipient : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::RelinquishingRelics) != QUEST_STATUS_INCOMPLETE)
            return true;

        // Credits the character and the label that counts the relics handed out
        player->KilledMonster(me);
        if (uint32 conversationId = GetConversation())
            Conversation::CreateConversation(conversationId, player, *player, player->GetGUID());

        return true;
    }

private:
    uint32 GetConversation() const
    {
        switch (me->GetEntry())
        {
            case Creatures::MehlarDawnblade: return Conversations::MehlarTakesRelic;
            case Creatures::Salandria: return Conversations::SalandriaTakesRelic;
            case Creatures::TaeliaFordragon: return Conversations::TaeliaTakesRelic;
            case Creatures::Valunei: return Conversations::ValuneiTakesRelic;
            default: return 0;
        }
    }
};

// 239623 - Prophet Velen
struct npc_prophet_velen_sunwell_relics : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        ClearGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::RelinquishingRelics) == QUEST_STATUS_INCOMPLETE)
        {
            player->KilledMonsterCredit(me->GetEntry(), me->GetGUID());
            if (player->GetQuestObjectiveData(Quests::RelinquishingRelics, Objectives::RemainingRelicsGiven))
                Conversation::CreateConversation(Conversations::VelenTakesRelics, player, *player, player->GetGUID());
        }

        SendGossipMenuFor(player, Texts::VelenThanks, me->GetGUID());
        return true;
    }
};

// 248408 - Aelyse
struct npc_aelyse_sunwell : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipHello(Player* player) override
    {
        player->TalkedToCreature(me->GetEntry(), me->GetGUID());
        return false;
    }
};

// 251355 - Alonsus Faol, who opens the portal to Hammerfall for the player that asks for it
struct npc_alonsus_faol_court_of_the_phoenix : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::TheSunwalkerPath) != QUEST_STATUS_INCOMPLETE)
            return true;

        player->KilledMonsterCredit(Creatures::CreditReadyToDepart);
        me->SetEmoteState(EMOTE_STATE_SPELL_CHANNEL_OMNI);

        // The portal stands for the player once its objective is credited
        _scheduler.Schedule(3s, [this, playerGuid = player->GetGUID()](TaskContext const& /*task*/)
        {
            me->SetEmoteState(EMOTE_ONESHOT_NONE);

            Player* target = ObjectAccessor::GetPlayer(*me, playerGuid);
            if (!target || target->GetQuestStatus(Quests::TheSunwalkerPath) != QUEST_STATUS_INCOMPLETE)
                return;

            target->KilledMonsterCredit(Creatures::CreditPortalCreated);
            target->UpdateVisibilityForPlayer();
        });
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 248348 - Arator
// 246413 - Alonsus Faol
// They walk to Sunwalker Dezco at the player's sides
struct npc_hammerfall_companion : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        if (Player* player = summoner->ToPlayer())
            me->GetMotionMaster()->MoveFollow(player, 2.0f, GetFollowAngle(me->GetEntry()));

        // The quest ends at Sunwalker Dezco; without the player they are not needed any longer
        _scheduler.Schedule(1s, [this](TaskContext& task)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner());
            if (!player || player->GetQuestStatus(Quests::TheSunwalkerPath) != QUEST_STATUS_COMPLETE || !me->IsWithinDist(player, MaxDistance))
            {
                me->DespawnOrUnsummon();

                // The Faol of the quests that follow takes the companion's place
                if (player)
                    player->UpdateVisibilityForPlayer();
                return;
            }
            task.Repeat();
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

    static float GetFollowAngle(uint32 entry)
    {
        return entry == Creatures::AratorHammerfall ? float(M_PI / 2.0f) : float(-M_PI / 2.0f);
    }

private:
    static constexpr float MaxDistance = 100.0f;

    TaskScheduler _scheduler;
};

// Hammerfall, where the portal from Silvermoon leads to
struct at_hammerfall_portal_arrival : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->GetQuestStatus(Quests::TheSunwalkerPath) != QUEST_STATUS_COMPLETE)
            return;

        if (player->FindNearestCreatureWithOptions(100.0f, { .CreatureId = Creatures::AratorHammerfall, .PrivateObjectOwnerGuid = player->GetGUID() }))
            return;

        for (uint32 entry : { Creatures::AratorHammerfall, Creatures::FaolHammerfall })
            player->SummonCreature(entry, player->GetNearPosition(2.0f, npc_hammerfall_companion::GetFollowAngle(entry)),
                TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player->GetGUID());

        Conversation::CreateConversation(Conversations::ArrivalInHammerfall, player, *player, player->GetGUID());
    }
};
}

void AddSC_quel_thalas_arators_journey()
{
    using namespace Scripts::QuelThalas::AratorsJourney;

    // Creatures
    RegisterCreatureAI(npc_sunwell_relic_recipient);
    RegisterCreatureAI(npc_prophet_velen_sunwell_relics);
    RegisterCreatureAI(npc_aelyse_sunwell);
    RegisterCreatureAI(npc_alonsus_faol_court_of_the_phoenix);
    RegisterCreatureAI(npc_hammerfall_companion);

    // AreaTriggers
    RegisterAreaTriggerAI(at_hammerfall_portal_arrival);
}
