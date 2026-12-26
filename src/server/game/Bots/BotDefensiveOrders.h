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

#ifndef TRINITYCORE_BOT_DEFENSIVE_ORDERS_H
#define TRINITYCORE_BOT_DEFENSIVE_ORDERS_H

#include "BotDefensiveValue.h"
#include "ObjectGuid.h"
#include <map>
#include <utility>
#include <vector>

class BotInstanceController;
class Player;
namespace BotDefensivePlan { struct Member; }

/// The world's side of `BotDefensiveValue`: what the timeline expects at each member of a party, which of its own defensives the value rule
/// decides on, and the one it presses now. The controller plans it with the defensive orders; the guard plan's own steps and the rotation's
/// rows press such a defensive only when the rule chose it or the member dies without one.
namespace BotDefensiveOrders
{
    struct MemberState
    {
        BotDefensiveValue::Track Track;
        uint32 SampledMs = 0;
        uint32 PlannedMs = 0;           // the last plan
        std::vector<uint32> Decides;    // bot-state: owner MemberState - the defensives the rule decides on
        uint32 Spell = 0;               // the one to press now (0: none)
        uint32 SinceMs = 0;
        bool Open = false;              // the member is in danger: none is held
        std::vector<std::pair<uint32, float>> Losses;   // bot-state: owner MemberState - when and how much health it lost, percent, over `LOST_MS`
        float HealthPct = -1.0f;        // at the last plan (negative: none)
        std::vector<uint32> Held;       // bot-state: owner MemberState - the ready ones kept back, as last reported
        uint32 HeldMs = 0;
        uint8 Verdict = 0;
    };

    struct State
    {
        std::map<ObjectGuid, MemberState> Members;      // bot-state: owner State
    };

    /// Plans \a player of a party of five at \a nowMs: its choice becomes a hit of \a member with that defensive planned, and each of
    /// \a member's defensives gets its worth.
    void PlanMember(BotInstanceController& controller, Player* player, BotDefensivePlan::Member& member, float fightLeftSec, uint32 nowMs);

    /// Whether the value rule decides when \a bot presses its own \a spell, and whether it keeps it for now. Called with the instance's controller
    /// held or not.
    bool Decides(Player const* bot, uint32 spell);
    bool Holds(Player const* bot, uint32 spell);
}

#endif // TRINITYCORE_BOT_DEFENSIVE_ORDERS_H
