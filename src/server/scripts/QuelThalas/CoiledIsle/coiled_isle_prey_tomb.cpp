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
#include "Creature.h"
#include "CreatureAI.h"
#include "Log.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"

namespace Scripts::QuelThalas::CoiledIslePreyTomb
{
namespace Creatures
{
    static constexpr uint32 Ethrandil = 265529;
}

namespace AreaTriggers
{
    static constexpr int32 FirstRoom    = 42918;
    static constexpr int32 BurialHall   = 42920;
}

// Ral'kala's three lines
namespace Conversations
{
    static constexpr uint32 GlowsWithPower  = 9213781;
    static constexpr uint32 BloodMagic      = 9213782;
    static constexpr uint32 BoneToPick      = 9213783;
}

static constexpr uint8 SayYourCrystal = 0;

// 96528 - Prey: Anguish from Beyond
class quest_prey_anguish_from_beyond : public QuestScript
{
public:
    quest_prey_anguish_from_beyond() : QuestScript("quest_prey_anguish_from_beyond") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus oldStatus, QuestStatus newStatus) override
    {
        if (oldStatus == QUEST_STATUS_NONE && newStatus == QUEST_STATUS_INCOMPLETE)
        {
            if (Creature* ethrandil = player->FindNearestCreature(Creatures::Ethrandil, 20.0f))
                ethrandil->AI()->Talk(SayYourCrystal, player);
        }
        else if (newStatus == QUEST_STATUS_COMPLETE)
            StartConversation(player, Conversations::BoneToPick);
    }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (objective.Type != QUEST_OBJECTIVE_AREA_TRIGGER_ENTER || oldAmount || !newAmount)
            return;

        if (objective.ObjectID == AreaTriggers::FirstRoom)
            StartConversation(player, Conversations::GlowsWithPower);
        else if (objective.ObjectID == AreaTriggers::BurialHall)
            StartConversation(player, Conversations::BloodMagic);
    }

private:
    static void StartConversation(Player* player, uint32 conversationId)
    {
        Conversation::CreateConversation(conversationId, player, *player, player->GetGUID());
        TC_LOG_INFO("scripts.prey", "Crypt of the Lost Warrior: {} hears conversation {}", player->GetName(), conversationId);
    }
};
}

void AddSC_coiled_isle_prey_tomb()
{
    using namespace Scripts::QuelThalas::CoiledIslePreyTomb;

    new quest_prey_anguish_from_beyond();
}
