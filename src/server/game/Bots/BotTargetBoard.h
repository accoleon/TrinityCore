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

#ifndef TRINITYCORE_BOT_TARGET_BOARD_H
#define TRINITYCORE_BOT_TARGET_BOARD_H

#include "BotTargetPlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <deque>
#include <map>
#include <set>
#include <utility>

/// The target coordination of one instance: the lane's state (`BotTargetPlan`). Written by `BotAI` (`PlanTargetOrders`,
/// the executor `RunTargetOrder`).
struct BotTargetBoard
{
    BotTargetPlan::State Plan;
    /// When the controller last planned (`BotAI::PlanTargetOrders`), getMSTime().
    uint32 LastPlanMs = 0;
    /// The strategy of the walking adds, per party: boss-through (no target or tactic order on a walking add) or the add
    /// split, when its `Group.controller.target_strategy` row was last written, and the boss's energy samples the strategy
    /// measures its gain by.
    struct Strategy
    {
        bool BossThrough = false;
        bool Known = false;
        uint32 LoggedMs = 0;            // the last `Group.controller.target_projection` row
        float EnergyFrom = 0.0f;
        uint32 EnergyFromMs = 0;
        uint32 FightFromMs = 0;         // the pull's start, the Stage Two start, the last wave of walking adds seen
        uint32 StageTwoMs = 0;
        uint32 WaveMs = 0;
        float WalkSec = 0.0f;           // the longest walk to the boss's home a walking add was first seen with
        std::set<ObjectGuid> Walkers;   // the walking adds seen; bot-state: owner Strategy
        std::deque<std::pair<uint32, double>> Healing;  // the healers' healing so far, sampled at each plan
        float PeakHealPerSec = 0.0f;    // their highest healing a second over a 5 s window on this pull
        float ManaFrom = 0.0f;          // their mean mana share at the pull
        bool Projected = false;         // the members' `Group.controller.bot_projection` rows of this pull are written
    };
    /// The strategy a GM forces on this instance (`.bots controller strategy`): auto (the projection decides), boss or split.
    enum class Forced : uint8 { Auto, Boss, Split };
    Forced Force = Forced::Auto;
    std::map<ObjectGuid, Strategy> Strategies;   // bot-state: owner BotTargetBoard
    /// Whether any party of the instance fights under boss-through (the tactic lane gives the walking adds no order then).
    bool BossThrough() const
    {
        for (auto const& [party, strategy] : Strategies)
            if (strategy.BossThrough)
                return true;
        return false;
    }
};

#endif
