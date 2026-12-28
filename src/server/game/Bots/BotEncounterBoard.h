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

#ifndef TRINITYCORE_BOT_ENCOUNTER_BOARD_H
#define TRINITYCORE_BOT_ENCOUNTER_BOARD_H

#include "BotTacticPlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <unordered_map>
#include <utility>

/// The encounter coordination of one instance: which member answered a tactic verb on which unit, the unit each member's
/// tactic step casts at, each member's last cast per verb, the boss each member's tactic kit was logged for, and the
/// side each member last went round a ground hazard by. Written by `BotEncounter` (`ClaimTactic`, `SetTacticTarget`,
/// `TacticKitDue`, the hazard detour).
struct BotEncounterBoard
{
    struct TacticClaim
    {
        ObjectGuid Holder;
        uint32 ExpireMs = 0;
    };
    /// The side (+1 counter-clockwise, -1 clockwise) a bot last went round a ground hazard by, and the hazard's centre.
    struct HazardSide
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Sign = 0.0f;
        uint32 Ms = 0;
    };

    /// Keyed by target, verb.
    std::map<std::pair<ObjectGuid, uint8>, TacticClaim> TacticClaims;   // bot-state: owner BotEncounterBoard
    std::map<ObjectGuid, ObjectGuid> TacticTargets;                     // bot-state: owner BotEncounterBoard
    /// Keyed by bot, verb.
    std::map<std::pair<ObjectGuid, uint8>, uint32> TacticLastCast;      // bot-state: owner BotEncounterBoard
    std::map<ObjectGuid, ObjectGuid> TacticKitLogged;                   // bot-state: owner BotEncounterBoard
    std::unordered_map<ObjectGuid, HazardSide> HazardSides;             // bot-state: owner BotEncounterBoard
    /// The tactic lane's state (`BotTacticPlan`): on a controller's board the tactic orders (on the controller's order
    /// board) replace the claims, the targets each bot picks and the per-bot gap of the tactic step; the process-wide
    /// board has none.
    BotTacticPlan::State TacticPlan;
    /// When the controller last planned them (`BotRotationMgr::PlanTacticOrders`).
    uint32 TacticLastPlanMs = 0;
    /// Keyed by add: since when it walks free with no order on it, and when its last `Group.controller.tactic_gap` row
    /// was written (0: none yet).
    std::map<ObjectGuid, std::pair<uint32, uint32>> TacticGapWatch;    // bot-state: owner BotEncounterBoard
};

#endif
