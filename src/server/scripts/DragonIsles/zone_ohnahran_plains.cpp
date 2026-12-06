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

void AddSC_zone_ohnahran_plains()
{
    new quest_competing_company();
}
