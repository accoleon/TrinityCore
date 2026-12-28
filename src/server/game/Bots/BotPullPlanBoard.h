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

#ifndef TRINITYCORE_BOT_PULL_PLAN_BOARD_H
#define TRINITYCORE_BOT_PULL_PLAN_BOARD_H

#include "BotPullPlan.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

/// The pull plans of one instance (`BotPullPlan`), one per party: the boss it was planned for, the pull's clock, the phase
/// and the members seen dead, and the refusals that keep a member out of one kind's entries. Written by
/// `BotPullPlanOrders` (the plan and its re-plans, the order link, the casts seen).
struct BotPullPlanBoard
{
    struct Party
    {
        BotPullPlan::Plan Plan;
        bool Has = false;               // a plan stands
        ObjectGuid Boss;
        uint32 BossEntry = 0;
        bool Engaged = false;
        uint32 PullMs = 0;              // getMSTime() of the pull
        uint32 BuiltMs = 0;             // getMSTime() of the first plan of this pull
        uint8 Phase = 0;
        std::map<uint8, uint32> PhaseSeen;              // bot-state: owner BotPullPlanBoard - phase -> start from the pull
        std::set<ObjectGuid> Dead;                      // bot-state: owner BotPullPlanBoard
        std::vector<ObjectGuid> DeathsSeen;             // bot-state: owner BotPullPlanBoard - deaths reported since the last tick
        std::vector<BotPullPlan::Input::Exclusion> Excluded;
        std::vector<std::string> PendingReasons;        // re-plan reasons waiting for the throttle
        std::set<uint32> SpentNoted;                    // bot-state: owner BotPullPlanBoard - entries whose member spent its ability off the plan
        uint32 LastReplanMs = 0;
        bool LustSpent = false;
        uint32 SearchMs = 0;            // the next boss search, getMSTime()
        std::set<uint32> Killed;                        // bot-state: owner BotPullPlanBoard - the boss entries of the encounters killed
    };
    std::map<ObjectGuid, Party> Parties;   // bot-state: owner BotPullPlanBoard
    uint32 LastPlanMs = 0;
};

#endif
