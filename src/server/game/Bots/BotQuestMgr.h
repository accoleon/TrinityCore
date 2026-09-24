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

#ifndef TRINITYCORE_BOT_QUEST_MGR_H
#define TRINITYCORE_BOT_QUEST_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <vector>

class Player;

///
///
class TC_GAME_API BotQuestMgr
{
public:
    static BotQuestMgr* instance();

    BotQuestMgr(BotQuestMgr const&) = delete;
    BotQuestMgr(BotQuestMgr&&) = delete;
    BotQuestMgr& operator=(BotQuestMgr const&) = delete;
    BotQuestMgr& operator=(BotQuestMgr&&) = delete;

    void UpdateBot(Player* bot, uint32 diff);

    /// Drop the per-bot state (called from BotMgr::LogoutBot).
    void StopBot(ObjectGuid guid);


private:
    ~BotQuestMgr() = default;

    struct State
    {
        uint32 Step = 0;
        uint32 LastRunMs = 0;
        ObjectGuid AttackTarget;
        bool Started = false;
        bool Finished = false;
    };

    void Advance(Player* bot, State& state);

    void StopCombat(Player* bot, State& state);

    std::map<ObjectGuid, State> _states;
};

#define sBotQuestMgr BotQuestMgr::instance()

#endif // TRINITYCORE_BOT_QUEST_MGR_H
