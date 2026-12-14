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

#ifndef TRINITYCORE_BOT_POSITION_ORDERS_H
#define TRINITYCORE_BOT_POSITION_ORDERS_H

#include "Define.h"

class BotInstanceController;
class Map;

/// The world side of the positions lane (`BotPositionPlan`): the controller's snapshot and plan.
namespace BotPositionOrders
{
    /// The controller's tick: the walk-out casts and the stands of the runs' engaged encounters, the members, the lane's
    /// sweep, the plans and their commit, and the `Group.controller.order` rows of the changes.
    void Plan(BotInstanceController& controller, Map* map);

    /// Whether the controller plans the walk-out of a cast of a rule of \a ruleYd yards at a target that \a holdsCaster:
    /// every one but a short rule's cast at the caster's own tank, which steps aside only as far as the other tank's
    /// taunt allows (`BotAI::UpdateEncounterWalkOut`).
    bool PlansWalkOut(float ruleYd, bool holdsCaster);
}

#endif // TRINITYCORE_BOT_POSITION_ORDERS_H
