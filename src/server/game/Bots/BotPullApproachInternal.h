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

#ifndef TRINITYCORE_BOT_PULL_APPROACH_INTERNAL_H
#define TRINITYCORE_BOT_PULL_APPROACH_INTERNAL_H

#include "BotInstanceController.h"
#include <set>

class Creature;
class Player;

/// What `BotPullApproachOrders.cpp` and `BotPullApproachOrdersStand.cpp` use of each other.
namespace BotPullApproachDetail
{
    /// A moved `Party` stand is looked for this far round the stand.
    constexpr float STAND_MOVE_MAX_YD = 40.0f;

    // ---- BotPullApproachOrders.cpp ----

    /// Whether the \a boss of a carry gather can be pulled now.
    bool BossPullable(Creature const* boss);
    /// While the pack closes on the puller at its stand (the plan holds it there, so the melee gate's step and pack target do
    /// not run), the puller turns to put the most of the creatures in its melee reach in front of it, its victim inside the
    /// swing arc (a player dodges, parries and blocks nothing from behind). True when it turned.
    bool FaceStandPack(Player* tank, uint32& turned);

    // ---- BotPullApproachOrdersStand.cpp ----

    /// The party's living healer other than \a tank, or null.
    Player* StandHealer(Player* tank);
    /// The puller of a drawn pack pulls the caster that stands behind it for its cast (`BotPullApproach::PullsTrailing`), the one whose cast costs
    /// most first; the walk goes on.
    void PullTrailing(Player* tank, BotInstanceController::Run& run, uint32 now);
    /// The spells \a creature casts: its own list and its SmartAI's casts.
    std::set<uint32> CastsOf(Creature const* creature);
} // namespace BotPullApproachDetail

#endif // TRINITYCORE_BOT_PULL_APPROACH_INTERNAL_H
