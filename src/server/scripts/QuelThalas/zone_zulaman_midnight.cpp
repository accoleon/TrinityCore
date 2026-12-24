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

#include "Conversation.h"
#include "ConversationAI.h"
#include "EventProcessor.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectData.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"

using namespace std::chrono_literals;

namespace Scripts::QuelThalas::ZulAman
{
enum Quests
{
    QUEST_SHOW_US_YOUR_WORTH = 86717
};

enum Creatures
{
    NPC_CREDIT_LIGHTWOOD_FIRE      = 253333,
    NPC_CREDIT_HUGE_LIGHTWOOD_FIRE = 253334
};

enum GameObjects
{
    GO_HUGE_LIGHTWOOD_PILE = 536910
};

enum Spells
{
    SPELL_CONVERSATION_FINISHED = 1277538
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
}

void AddSC_zone_zulaman_midnight()
{
    using namespace Scripts::QuelThalas::ZulAman;

    RegisterGameObjectAI(go_atalaman_lightwood_pile);
    RegisterGameObjectAI(go_atalaman_twilight_breakable);
    RegisterConversationAI(conversation_atalaman_council);
}
