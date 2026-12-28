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

#ifndef TRINITYCORE_BOT_CHAIN_VALUES_H
#define TRINITYCORE_BOT_CHAIN_VALUES_H

#include "BotPullApproach.h"
#include "BotPullChainRules.h"
#include "Define.h"

/// The gather's trail, by the names `BotPullApproachOrders` reads the pull chain lane's values with, the bound of a chained pull's gather
/// (`bot_dungeon_pull_chain`) and the tank's health below which it stops drawing more.
namespace BotDungeonDetail
{
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_STEP_YD = BotPullChainRules::TRAIL_STEP_YD;
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_BACK_YD = BotPullChainRules::TRAIL_BACK_YD;
    constexpr uint32 BOT_DUNGEON_CHAIN_WAIT_PICK_MS = BotPullChainRules::WAIT_PICK_MS;
    constexpr uint32 BOT_DUNGEON_CHAIN_GATHER_MS = BotPullChainRules::GATHER_MS;
    constexpr float BOT_DUNGEON_CHAIN_TANK_HP_PCT = BotPullApproach::STOP_PCT;
}

#endif
