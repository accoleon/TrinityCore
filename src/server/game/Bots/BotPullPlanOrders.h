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

#ifndef TRINITYCORE_BOT_PULL_PLAN_ORDERS_H
#define TRINITYCORE_BOT_PULL_PLAN_ORDERS_H

#include "BotOrderBoard.h"

class BotInstanceController;
class InstanceMap;
class Spell;

/// The controller's glue of the pull plan (`BotPullPlan`): reads the boss's declared timeline (`ScriptedPullTimeline`),
/// the encounter policy and the party into a plan before the pull, re-plans it on a phase change, a member's death or a
/// refused order, links every issued order to its entry and records when each planned cast was seen.
namespace BotPullPlanOrders
{
    /// The controller's tick (its lock held): each run party's plan, its pull, phase, deaths and refusals.
    void Update(BotInstanceController& controller, InstanceMap* map);
    /// The order board's linker (the controller's lock held): stamps \a order with its plan entry, or as unplanned.
    void Link(BotInstanceController& controller, BotOrder::Order& order);
    /// A creature's cast starting (`Spell::prepare`): the planned cast entry it fulfils takes its time.
    void NoteCastStart(Spell const* spell);
}

#endif // TRINITYCORE_BOT_PULL_PLAN_ORDERS_H
