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

// 66258 - Oh No, Ohn'ahra!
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

void AddSC_zone_ohnahran_plains()
{
    new quest_competing_company();
    new quest_oh_no_ohnahra();
}
