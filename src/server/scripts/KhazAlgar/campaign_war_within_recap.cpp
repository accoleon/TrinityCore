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

#include "Creature.h"
#include "GossipDef.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"

namespace Scripts::KhazAlgar::WarWithinRecap
{
namespace Creatures
{
    static constexpr uint32 TomeOfHistory = 248956;
}

namespace Quests
{
    static constexpr uint32 HarbingerOfTheVoid = 91843;
    static constexpr uint32 CatchUpWithAlleria = 452989;   // objective of A Light in the Dark: Speak with Anduin
}

namespace PlayerChoices
{
    static constexpr uint32 ResponseTheWarWithin = 5348;
}

// 974 - Which story would you like to hear?
class playerchoice_war_within_recap : public PlayerChoiceScript
{
public:
    playerchoice_war_within_recap() : PlayerChoiceScript("playerchoice_war_within_recap") { }

    void OnResponse(WorldObject* /*object*/, Player* player, PlayerChoice const* /*choice*/, PlayerChoiceResponse const* response, uint16 /*clientIdentifier*/) override
    {
        if (response->ResponseId != PlayerChoices::ResponseTheWarWithin)
            return;

        // The choice is sent by the player's own cast, so the quest is offered by the Tome beside the player.
        Creature* tome = player->FindNearestCreature(Creatures::TomeOfHistory, 2.0f * INTERACTION_DISTANCE);
        Quest const* quest = sObjectMgr->GetQuestTemplate(Quests::HarbingerOfTheVoid);
        if (tome && quest && player->CanTakeQuest(quest, true))
            player->PlayerTalkClass->SendQuestGiverQuestDetails(quest, tome->GetGUID(), true, false);
    }
};

// 78948 - A Light in the Dark
// The server has no scenario for "Defeat Xal'atath", so its criteria tree is credited once Anduin starts the chase.
class quest_a_light_in_the_dark : public QuestScript
{
public:
    quest_a_light_in_the_dark() : QuestScript("quest_a_light_in_the_dark") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& objective, int32 /*oldAmount*/, int32 newAmount) override
    {
        if (objective.ID != Quests::CatchUpWithAlleria || newAmount < objective.Amount)
            return;

        for (QuestObjective const& other : quest->GetObjectives())
            if (other.Type == QUEST_OBJECTIVE_CRITERIA_TREE)
                player->KillCreditCriteriaTreeObjective(other);
    }
};
}

void AddSC_campaign_war_within_recap()
{
    using namespace Scripts::KhazAlgar::WarWithinRecap;

    new playerchoice_war_within_recap();
    new quest_a_light_in_the_dark();
}
