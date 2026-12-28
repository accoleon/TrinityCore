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

#ifndef TRINITYCORE_BOT_POSITION_BOARD_H
#define TRINITYCORE_BOT_POSITION_BOARD_H

#include "BotDropPlan.h"
#include "BotPositionPlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <utility>
#include <vector>

/// The positions coordination of one instance: the lane's state (`BotPositionPlan`). Written by `BotPositionOrders` (the
/// plan) and the executors (`BotAI::UpdateEncounterWalkOut` and the encounter stands).
struct BotPositionBoard
{
    BotPositionPlan::State Plan;
    /// When the controller last planned (`BotPositionOrders::Plan`), getMSTime().
    uint32 LastPlanMs = 0;
    /// When it last planned the pair stands (`stand between`), getMSTime().
    uint32 PairPlanMs = 0;
    /// A drop_edge aura seen on a bearer, by its cast id: where the bearer stood and how much of the aura was left, so the
    /// drop its expiry leaves is found and its spell learned.
    struct DropWatch
    {
        ObjectGuid Bearer;
        ObjectGuid Caster;
        uint32 Aura = 0;
        float X = 0.0f;
        float Y = 0.0f;
        int32 RemainingMs = 0;
        uint32 SeenMs = 0;
    };
    std::map<ObjectGuid, DropWatch> DropWatches;   // bot-state: owner BotPositionBoard - keyed by the aura's cast id
    /// The outer-edge spots of each drop_edge bearer's floor, by the aura's cast id (found once per aura).
    std::map<ObjectGuid, std::vector<std::pair<float, float>>> DropEdges;   // bot-state: owner BotPositionBoard
    /// The areatrigger spell a drop_edge aura's expiry leaves, by aura spell (learned from the first drop).
    std::map<uint32, uint32> DropSpells;
    /// The floor of the encounter arena whose drops are placed together, read once, and the arena it was read for.
    BotDropPlan::Floor Floor;
    float FloorX = 0.0f;
    float FloorY = 0.0f;
};

#endif
