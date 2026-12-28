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

#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include <array>

enum CompetingCompany
{
    NPC_CLUE_FOUND_KILL_CREDIT = 191078
};

// 65895 - Competing Company
// Each of the four clue items (Map of Nelthazan Ruins, Shattered Ornament, Recruitment Roster, Orders from
// Sarkareth) counts one "Clue found" when it enters the quest's progress; DB2 has no item effect for it.
class quest_competing_company : public QuestScript
{
public:
    quest_competing_company() : QuestScript("quest_competing_company") { }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (objective.Type != QUEST_OBJECTIVE_ITEM || oldAmount > 0 || newAmount <= 0)
            return;

        player->KilledMonsterCredit(NPC_CLUE_FOUND_KILL_CREDIT);
    }
};

enum OhNoOhnahra
{
    OBJECTIVE_KILL_CREDIT_A        = 428864,
    OBJECTIVE_KILL_CREDIT_B        = 428869,
    OBJECTIVE_KILL_CREDIT_C        = 428871,
    OBJECTIVE_OHNAHRA_FREED        = 430830,

    SPELL_KILL_CREDIT_DELAY        = 387268
};

// Oh No, Ohn'ahra!
// Ohn'ahra is freed once Boku has dispelled all three runes and the "Protect Boku from enemies" bar is full,
// whichever of the two comes last; the delayed kill credit spell grants "Ohn'ahra freed".
class quest_oh_no_ohnahra : public QuestScript
{
public:
    quest_oh_no_ohnahra() : QuestScript("quest_oh_no_ohnahra") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& /*objective*/, int32 oldAmount, int32 newAmount) override
    {
        if (newAmount <= oldAmount)
            return;

        uint16 slot = player->FindQuestSlot(quest->GetQuestId());
        if (slot >= MAX_QUEST_LOG_SIZE || !player->IsQuestObjectiveProgressBarComplete(slot, quest))
            return;

        for (uint32 objectiveId : { OBJECTIVE_KILL_CREDIT_A, OBJECTIVE_KILL_CREDIT_B, OBJECTIVE_KILL_CREDIT_C })
            if (!player->IsQuestObjectiveComplete(quest->GetQuestId(), objectiveId))
                return;

        if (player->IsQuestObjectiveComplete(quest->GetQuestId(), OBJECTIVE_OHNAHRA_FREED) || player->HasAura(SPELL_KILL_CREDIT_DELAY))
            return;

        player->CastSpell(player, SPELL_KILL_CREDIT_DELAY, true);
    }
};

enum HonoringOurAncestors
{
    OBJECTIVE_JAR_PICKED_UP        = 423831,
    OBJECTIVE_JAR_APPLIED          = 428403,
    OBJECTIVE_BASKET_PICKED_UP     = 423832,
    OBJECTIVE_BASKET_APPLIED       = 428404,
    OBJECTIVE_POT_PICKED_UP        = 423833,
    OBJECTIVE_POT_APPLIED          = 428405,
    OBJECTIVE_SPICED_MEAT          = 430432,
    OBJECTIVE_MEAT_COOKED          = 423834,

    SPELL_BUTTON_JAR_OF_SPICES     = 375681,
    SPELL_BUTTON_BASKET_OF_SPICES  = 375766,
    SPELL_BUTTON_CAULDRON          = 375774,
    SPELL_BUTTON_ROASTING          = 375933
};

// 66019 - Honoring Our Ancestors
// Each spice and the spiced meat give the extra action button that uses them; the button goes with the credit it brings.
class quest_honoring_our_ancestors : public QuestScript
{
    struct Button
    {
        uint32 PickedUp;
        uint32 Used;
        uint32 Aura;
    };

    static constexpr std::array<Button, 4> Buttons =
    { {
        { OBJECTIVE_JAR_PICKED_UP, OBJECTIVE_JAR_APPLIED, SPELL_BUTTON_JAR_OF_SPICES },
        { OBJECTIVE_BASKET_PICKED_UP, OBJECTIVE_BASKET_APPLIED, SPELL_BUTTON_BASKET_OF_SPICES },
        { OBJECTIVE_POT_PICKED_UP, OBJECTIVE_POT_APPLIED, SPELL_BUTTON_CAULDRON },
        { OBJECTIVE_SPICED_MEAT, OBJECTIVE_MEAT_COOKED, SPELL_BUTTON_ROASTING }
    } };

public:
    quest_honoring_our_ancestors() : QuestScript("quest_honoring_our_ancestors") { }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (newAmount <= oldAmount)
            return;

        for (Button const& button : Buttons)
        {
            if (objective.ID == button.PickedUp)
                player->CastSpell(player, button.Aura, true);
            else if (objective.ID == button.Used)
                player->RemoveAurasDueToSpell(button.Aura);
        }
    }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus == QUEST_STATUS_INCOMPLETE)
            return;

        for (Button const& button : Buttons)
            player->RemoveAurasDueToSpell(button.Aura);
    }
};

enum ShikaarGiver
{
    ITEM_YAK_MILK_PUDDING          = 199919,
    SPELL_PUDDING_PURCHASED_CREDIT = 389383
};

// 70730 - Shikaar Giver
class quest_shikaar_giver : public QuestScript
{
public:
    quest_shikaar_giver() : QuestScript("quest_shikaar_giver") { }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (objective.Type == QUEST_OBJECTIVE_ITEM && objective.ObjectID == ITEM_YAK_MILK_PUDDING && oldAmount <= 0 && newAmount > 0)
            player->CastSpell(player, SPELL_PUDDING_PURCHASED_CREDIT, true);
    }
};

void AddSC_zone_ohnahran_plains()
{
    new quest_honoring_our_ancestors();
    new quest_shikaar_giver();
    new quest_competing_company();
    new quest_oh_no_ohnahra();
}
