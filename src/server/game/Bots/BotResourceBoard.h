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

#ifndef TRINITYCORE_BOT_RESOURCE_BOARD_H
#define TRINITYCORE_BOT_RESOURCE_BOARD_H

#include "BotBurstOrders.h"
#include "BotDefensiveOrders.h"
#include "BotResourcePlanner.h"
#include "BotRoutePhase.h"
#include "Define.h"

/// The battle res, personal defensive and lust coordination of one instance: the three lanes' states (`BotBattleResPlan`,
/// `BotDefensivePlan`, `BotLustPlan`). Written by `BotRotationMgr` (`PlanResourceOrders`, the executors, the cast and resurrect answer
/// hooks).
struct BotResourceBoard
{
    BotBattleResPlan::State BattleRes;
    BotDefensivePlan::State Defensive;
    BotDefensiveOrders::State Worth;
    BotLustPlan::State Lust;
    BotBurstOrders::State Burst;
    BotRoutePhase::State Phase;
    /// When the controller last planned them (`BotRotationMgr::PlanResourceOrders`), getMSTime().
    uint32 LastPlanMs = 0;
};

#endif
