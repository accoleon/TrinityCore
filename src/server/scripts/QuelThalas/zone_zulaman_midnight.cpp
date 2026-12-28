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
#include "ConversationAI.h"
#include "CreatureTextMgr.h"
#include "EventProcessor.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectData.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"

using namespace std::chrono_literals;

namespace Scripts::QuelThalas::ZulAman
{
enum Quests
{
    QUEST_BRUTAL_FEAST          = 86656,
    QUEST_SHOW_US_YOUR_WORTH    = 86717,
    QUEST_GROWING_UP_IS_HARD    = 92450,
    QUEST_I_THINK_I_CAN         = 92451,
    QUEST_NOT_ACCORDING_TO_PLAN = 92452,
    QUEST_FEARLESS              = 92453
};

enum QuestObjectives
{
    OBJECTIVE_HEAD_1           = 461839,
    OBJECTIVE_HEAD_2           = 461840,
    OBJECTIVE_HEADS_RETRIEVED  = 465822,
    OBJECTIVE_HEAD_3           = 461926,
    OBJECTIVE_BOAST_HEARD      = 467171,
    OBJECTIVE_CHEERED_ON       = 467173,
    OBJECTIVE_CHEERED_ON_AGAIN = 466005,
    OBJECTIVE_JUMP_OBSERVED    = 466014
};

enum Creatures
{
    NPC_ANI                        = 251258,
    NPC_JYNX                       = 255459,
    NPC_CREDIT_LIGHTWOOD_FIRE      = 253333,
    NPC_CREDIT_HUGE_LIGHTWOOD_FIRE = 253334
};

enum GameObjects
{
    GO_HUGE_LIGHTWOOD_PILE = 536910,
    GO_GNARLDIN_HEAD_1     = 539214,
    GO_GNARLDIN_HEAD_2     = 544089
};

enum Spells
{
    SPELL_CONVERSATION_FINISHED = 1277538,
    SPELL_CREDIT_WATERFALL      = 1259759,
    SPELL_CREDIT_BOAST_HEARD    = 1266550,
    SPELL_CHEER_BUTTON          = 1260016,
    SPELL_CREDIT_CHEERED_ON     = 1266552,
    SPELL_CHEER_AGAIN_BUTTON    = 1266556,
    SPELL_CREDIT_JUMP_OBSERVED  = 1260053,
    SPELL_CREDIT_VILLAGE        = 1264907
};

enum Conversations
{
    CONVERSATION_ANI_OVER_HERE   = 988025,
    CONVERSATION_ANI_COOK        = 988132,
    CONVERSATION_ANI_ROCK_TALE   = 989129,
    CONVERSATION_ANI_LEAVES_BOG  = 989140,
    CONVERSATION_ANI_BOAST       = 989447,
    CONVERSATION_ANI_JUMP        = 989459
};

// 506541 - Twilight Banner
// 506539 - Weapon Rack
// The object breaks for the player who used it and is gone for that player alone until its respawn time has passed.
struct go_atalaman_twilight_breakable : public GameObjectAI
{
    static constexpr Seconds DEFAULT_RESPAWN = 60s;

    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QUEST_SHOW_US_YOUR_WORTH) != QUEST_STATUS_INCOMPLETE)
            return false;

        // The object's own respawn delay is 0, as its template never despawns it: the time comes from its spawn.
        GameObjectData const* data = me->GetGameObjectData();
        Seconds const respawn = data ? Seconds(data->spawntimesecs) : DEFAULT_RESPAWN;

        // The use that follows credits the object and shows it broken; the wait leaves time to see that.
        me->m_Events.AddEventAtOffset([go = me, guid = player->GetGUID(), respawn]
        {
            if (Player* user = ObjectAccessor::GetPlayer(*go, guid))
                go->DespawnForPlayer(user, respawn);
        }, 1s);

        return false;
    }
};

// 536906 - Lightwood Pile
// 536910 - Huge Lightwood Pile
// The credit names the pile, which the object's own credit spell does not: the spawn tracking of the pile then counts it once for the
// player and shows it to that player without its flames.
struct go_atalaman_lightwood_pile : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        GameObjectData const* data = me->GetGameObjectData();
        if (!data || !data->spawnTrackingData)
            return false;

        if (player->GetSpawnTrackingStateByObjectives(data->spawnTrackingData->SpawnTrackingId, data->spawnTrackingQuestObjectives) == SpawnTrackingState::Active)
            player->KilledMonsterCredit(me->GetEntry() == GO_HUGE_LIGHTWOOD_PILE ? NPC_CREDIT_HUGE_LIGHTWOOD_FIRE : NPC_CREDIT_LIGHTWOOD_FIRE, me->GetGUID());

        return true;
    }
};

// 539214, 544089, 546885 - Gnarldin Head
// A head is placed once by each player, after the heads were taken from the sack.
struct go_zulaman_gnarldin_head : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        return player->GetQuestStatus(QUEST_BRUTAL_FEAST) != QUEST_STATUS_INCOMPLETE
            || !player->IsQuestObjectiveComplete(QUEST_BRUTAL_FEAST, OBJECTIVE_HEADS_RETRIEVED)
            || player->IsQuestObjectiveComplete(QUEST_BRUTAL_FEAST, GetPlaceObjective());
    }

private:
    uint32 GetPlaceObjective() const
    {
        switch (me->GetEntry())
        {
            case GO_GNARLDIN_HEAD_1:
                return OBJECTIVE_HEAD_1;
            case GO_GNARLDIN_HEAD_2:
                return OBJECTIVE_HEAD_2;
            default:
                return OBJECTIVE_HEAD_3;
        }
    }
};

// 987586 - The council of Zari Lodge
// The meeting counts as heard once its last line has been spoken.
class conversation_atalaman_council : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnStart() override
    {
        LocaleConstant privateOwnerLocale = conversation->GetPrivateObjectOwnerLocale();

        _scheduler.Schedule(conversation->GetLastLineEndTime(privateOwnerLocale), [this](TaskContext const& /*task*/)
        {
            if (Player* listener = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
                listener->CastSpell(listener, SPELL_CONVERSATION_FINISHED, true);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// The quest line of Ani, the troll child who dares the waterfall: Growing Up is Hard, I Think I Can, Not According to Plan and Fearless.
// Her spawns in the village, at the waterfall and in the bog show by the player's quests. Where she runs, jumps or rides, the player
// has an Ani of their own.
namespace Ani
{
enum Actions
{
    ACTION_RUN_TO_WATERFALL = 1,
    ACTION_JUMP             = 2,
    ACTION_RIDE_HOME        = 3
};

enum Points
{
    POINT_COOK      = 1,
    POINT_WATERFALL = 2,
    POINT_EDGE      = 3,
    POINT_POOL      = 4,
    POINT_HOME      = 5
};

enum Texts
{
    SAY_FOUND = 0
};

constexpr uint32 DISPLAY_JYNX = 124954;

Position const VillagePos   = { 4134.1f, -7686.12f, 154.104f, 5.29876f };
Position const CookPos      = { 4155.0f, -7721.0f, 152.86f, 4.9f };
Position const WaterfallPos = { 4266.0f, -7947.0f, 136.52f, 5.7f };
Position const EdgePos      = { 4270.0f, -7951.0f, 135.77f, 5.7f };
Position const PoolPos      = { 4310.0f, -7974.0f, 0.0f, 5.7f };
Position const BogPos       = { 4684.2f, -7633.37f, 6.28224f, 2.87258f };

// How far from Ani the cheer buttons work: the range of their spells.
constexpr float CHEER_RANGE = 25.0f;

// The quests change which of the spawns the player sees; the change shows once the quest log holds the new state.
void RefreshVisibility(Player* player)
{
    player->m_Events.AddEventAtOffset([player] { player->UpdateVisibilityForPlayer(); }, 100ms);
}

void Talk(Player* player, uint32 conversationId)
{
    Conversation::CreateConversation(conversationId, player, *player, player->GetGUID());
}

void SummonActor(Player* player, Position const& position, int32 action, Milliseconds despawnTime)
{
    if (TempSummon* ani = player->SummonCreature(NPC_ANI, position, TEMPSUMMON_TIMED_DESPAWN, despawnTime, 0, 0, player->GetGUID()))
        ani->AI()->DoAction(action);
}

// Gives the player at the waterfall what the next objective of I Think I Can needs. It runs when the quest is taken, when an objective
// is done and when the player comes back.
void ContinueCheering(Player* player)
{
    player->RemoveAurasDueToSpell(SPELL_CHEER_BUTTON);
    player->RemoveAurasDueToSpell(SPELL_CHEER_AGAIN_BUTTON);

    if (player->GetQuestStatus(QUEST_I_THINK_I_CAN) != QUEST_STATUS_INCOMPLETE || !player->IsWithinDist3d(&WaterfallPos, CHEER_RANGE))
        return;

    if (!player->IsQuestObjectiveComplete(QUEST_I_THINK_I_CAN, OBJECTIVE_BOAST_HEARD))
        Talk(player, CONVERSATION_ANI_BOAST);
    else if (!player->IsQuestObjectiveComplete(QUEST_I_THINK_I_CAN, OBJECTIVE_CHEERED_ON))
        player->CastSpell(player, SPELL_CHEER_BUTTON, true);
    else if (!player->IsQuestObjectiveComplete(QUEST_I_THINK_I_CAN, OBJECTIVE_CHEERED_ON_AGAIN))
        player->CastSpell(player, SPELL_CHEER_AGAIN_BUTTON, true);
    else if (!player->IsQuestObjectiveComplete(QUEST_I_THINK_I_CAN, OBJECTIVE_JUMP_OBSERVED))
    {
        RefreshVisibility(player);
        SummonActor(player, WaterfallPos, ACTION_JUMP, 20s);
    }
}
}

// 251258 - Ani
struct npc_zulaman_ani : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void DoAction(int32 action) override
    {
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(false);

        switch (action)
        {
            case Ani::ACTION_RUN_TO_WATERFALL:
                if (Creature* jynx = me->SummonCreature(NPC_JYNX, me->GetNearPosition(2.0f, float(M_PI)), TEMPSUMMON_TIMED_DESPAWN, 90s, 0, 0, me->GetPrivateObjectOwner()))
                    jynx->GetMotionMaster()->MoveFollow(me, 2.0f);
                me->GetMotionMaster()->MovePoint(Ani::POINT_COOK, Ani::CookPos);
                break;
            case Ani::ACTION_JUMP:
                // She takes the place of the spawn the player saw and is only faded in after a moment: she runs once she is seen.
                _scheduler.Schedule(1500ms, [this](TaskContext const& /*task*/)
                {
                    me->GetMotionMaster()->MovePoint(Ani::POINT_EDGE, Ani::EdgePos, false);
                });
                // The jump is over by its time, wherever the fall ends.
                _scheduler.Schedule(6500ms, [this](TaskContext const& /*task*/)
                {
                    if (Player* player = GetPlayer())
                        player->CastSpell(player, SPELL_CREDIT_JUMP_OBSERVED, true);
                    me->DespawnOrUnsummon(2s);
                });
                break;
            case Ani::ACTION_RIDE_HOME:
                me->SetMountDisplayId(Ani::DISPLAY_JYNX);
                me->GetMotionMaster()->MovePoint(Ani::POINT_HOME, Ani::VillagePos);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        switch (id)
        {
            case Ani::POINT_COOK:
                if (Player* player = GetPlayer())
                    if (Conversation* conversation = Conversation::CreateConversation(CONVERSATION_ANI_COOK, player, *player, player->GetGUID(), nullptr, false))
                    {
                        conversation->AddActor(0, 0, me->GetGUID());
                        if (!conversation->Start())
                            delete conversation;
                    }
                _scheduler.Schedule(2s, [this](TaskContext const& /*task*/)
                {
                    me->GetMotionMaster()->MovePoint(Ani::POINT_WATERFALL, Ani::WaterfallPos);
                });
                break;
            case Ani::POINT_EDGE:
                if (Player* player = GetPlayer())
                    if (Conversation* conversation = Conversation::CreateConversation(CONVERSATION_ANI_JUMP, player, *player, player->GetGUID(), nullptr, false))
                    {
                        conversation->AddActor(0, 0, me->GetGUID());
                        if (!conversation->Start())
                            delete conversation;
                    }
                me->GetMotionMaster()->MoveJump(Ani::POINT_POOL, Ani::PoolPos, 14.0f, 6.0f);
                break;
            case Ani::POINT_WATERFALL:
            case Ani::POINT_HOME:
                Leave();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsPrivateObject())
            return;

        _scheduler.Update(diff);
    }

private:
    Player* GetPlayer() const { return ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()); }

    void Leave()
    {
        std::vector<Creature*> companions;
        me->GetCreatureListWithOptionsInGrid(companions, 30.0f, { .CreatureId = NPC_JYNX, .PrivateObjectOwnerGuid = me->GetPrivateObjectOwner() });
        for (Creature* companion : companions)
            companion->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    TaskScheduler _scheduler;
};

// 92450 - Growing Up is Hard
class quest_growing_up_is_hard : public QuestScript
{
public:
    quest_growing_up_is_hard() : QuestScript("quest_growing_up_is_hard") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        Ani::RefreshVisibility(player);
        if (newStatus == QUEST_STATUS_INCOMPLETE && player->IsWithinDist3d(&Ani::VillagePos, 50.0f))
            Ani::SummonActor(player, Ani::VillagePos, Ani::ACTION_RUN_TO_WATERFALL, 90s);
    }
};

// 92451 - I Think I Can
class quest_i_think_i_can : public QuestScript
{
public:
    quest_i_think_i_can() : QuestScript("quest_i_think_i_can") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus /*newStatus*/) override
    {
        Ani::RefreshVisibility(player);
        ContinueLater(player);
    }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (newAmount > oldAmount && newAmount >= objective.Amount)
            ContinueLater(player);
    }

private:
    // The credit of a cheer comes from its own spell, whose button is still in use here.
    static void ContinueLater(Player* player)
    {
        player->m_Events.AddEventAtOffset([player] { Ani::ContinueCheering(player); }, 200ms);
    }
};

// 92452 - Not According to Plan
class quest_not_according_to_plan : public QuestScript
{
public:
    quest_not_according_to_plan() : QuestScript("quest_not_according_to_plan") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus /*newStatus*/) override
    {
        Ani::RefreshVisibility(player);
    }
};

// 92453 - Fearless
class quest_fearless : public QuestScript
{
public:
    quest_fearless() : QuestScript("quest_fearless") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        Ani::RefreshVisibility(player);
        if (newStatus == QUEST_STATUS_INCOMPLETE && player->IsWithinDist3d(&Ani::BogPos, 50.0f))
        {
            Ani::Talk(player, CONVERSATION_ANI_LEAVES_BOG);
            Ani::SummonActor(player, Ani::BogPos, Ani::ACTION_RIDE_HOME, 12s);
        }
    }
};

// 32270 - Ani counts to three and stays where she is
// 989447 - Bwom taunts Ani
// The talk counts once its last line has been spoken.
template <uint32 CreditSpell>
class conversation_ani_credit : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnStart() override
    {
        _scheduler.Schedule(conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()), [this](TaskContext const& /*task*/)
        {
            if (Player* listener = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
                listener->CastSpell(listener, CreditSpell, true);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// The way to the waterfall: Ani calls the player who comes with her.
struct at_ani_waterfall_approach : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_GROWING_UP_IS_HARD) != QUEST_STATUS_INCOMPLETE)
            return;

        Ani::Talk(player, CONVERSATION_ANI_OVER_HERE);
        player->CastSpell(player, SPELL_CREDIT_WATERFALL, true);
    }
};

// Beside Ani at the waterfall: the cheer buttons are there only here.
struct at_ani_waterfall : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Player* player = unit->ToPlayer())
            Ani::ContinueCheering(player);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        if (Player* player = unit->ToPlayer())
        {
            player->RemoveAurasDueToSpell(SPELL_CHEER_BUTTON);
            player->RemoveAurasDueToSpell(SPELL_CHEER_AGAIN_BUTTON);
        }
    }
};

// Ani in the bog greets the player who followed her trinkets.
struct at_ani_bog : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_NOT_ACCORDING_TO_PLAN) != QUEST_STATUS_COMPLETE)
            return;

        if (Creature* ani = at->FindNearestCreature(NPC_ANI, 30.0f))
            sCreatureTextMgr->SendChat(ani, Ani::SAY_FOUND, player, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }
};

// Ani tells her friends in the village how she won.
struct at_ani_village : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_FEARLESS) != QUEST_STATUS_INCOMPLETE)
            return;

        player->CastSpell(player, SPELL_CREDIT_VILLAGE, true);
        Ani::Talk(player, CONVERSATION_ANI_ROCK_TALE);
    }
};
}

void AddSC_zone_zulaman_midnight()
{
    using namespace Scripts::QuelThalas::ZulAman;

    RegisterGameObjectAI(go_atalaman_lightwood_pile);
    RegisterGameObjectAI(go_atalaman_twilight_breakable);
    RegisterGameObjectAI(go_zulaman_gnarldin_head);
    RegisterConversationAI(conversation_atalaman_council);

    RegisterCreatureAI(npc_zulaman_ani);
    new quest_growing_up_is_hard();
    new quest_i_think_i_can();
    new quest_not_according_to_plan();
    new quest_fearless();
    new GenericConversationScript<conversation_ani_credit<SPELL_CREDIT_CHEERED_ON>>("conversation_ani_cheer");
    new GenericConversationScript<conversation_ani_credit<SPELL_CREDIT_BOAST_HEARD>>("conversation_ani_boast");
    RegisterAreaTriggerAI(at_ani_waterfall_approach);
    RegisterAreaTriggerAI(at_ani_waterfall);
    RegisterAreaTriggerAI(at_ani_bog);
    RegisterAreaTriggerAI(at_ani_village);
}
