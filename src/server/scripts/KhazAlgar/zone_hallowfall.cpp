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

#include "GameObject.h"
#include "GameObjectAI.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include <array>
#include <vector>

namespace CookingWithStyle
{
    static constexpr uint32 QUEST_COOKING_WITH_STYLE = 82222;
    static constexpr uint32 OBJECTIVE_START_COOKING = 450064;
    static constexpr uint32 OBJECTIVE_COOK = 450339;

    // Cutting Board, Spices, Onion, Potato: the parts of the "Cook!" progress bar.
    static constexpr std::array<uint32, 4> INGREDIENTS = { 451408, 451512, 454353, 454361 };

    static constexpr float COOKHOUSE_RANGE = 25.0f;
    static constexpr Milliseconds COOK_INTERVAL = 2500ms;
}

// 451408 - Cutting Board (82222): the family cooks on whether a player helps or not. Every step fills the "Cook!" bar
// of each player in the cookhouse who has started cooking.
struct go_cooking_with_style_cutting_board : public GameObjectAI
{
    go_cooking_with_style_cutting_board(GameObject* go) : GameObjectAI(go) { }

    void UpdateAI(uint32 diff) override
    {
        using namespace CookingWithStyle;
        _elapsed += Milliseconds(diff);
        if (_elapsed < COOK_INTERVAL)
            return;
        _elapsed = 0ms;
        _step = (_step + 1) % INGREDIENTS.size();

        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, COOKHOUSE_RANGE);
        for (Player* player : players)
            if (player->GetQuestStatus(QUEST_COOKING_WITH_STYLE) == QUEST_STATUS_INCOMPLETE
                && player->IsQuestObjectiveComplete(QUEST_COOKING_WITH_STYLE, OBJECTIVE_START_COOKING)
                && !player->IsQuestObjectiveComplete(QUEST_COOKING_WITH_STYLE, OBJECTIVE_COOK))
                player->KillCreditGO(INGREDIENTS[_step]);
    }

private:
    Milliseconds _elapsed = 0ms;
    std::size_t _step = 0;
};

void AddSC_zone_hallowfall()
{
    RegisterGameObjectAI(go_cooking_with_style_cutting_board);
}
