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
#include "BotPullPlan.h"
#include <vector>

class BotInstanceController;
class InstanceMap;
class Player;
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
    /// A creature's cast starting (`Spell::prepare`): the planned cast entry it fulfils takes its time, and a walk-out cast
    /// names its target the walk-out entry's member.
    void NoteCastStart(Spell const* spell);

    /// A party member died (the bot's death edge): the next tick re-plans for it, also when a battle resurrection brought it
    /// back before the tick saw it dead.
    void NoteDeath(Player* member);

    /// The member \a party's pull plan assigned to the entry of \a kind an order due at \a atMs (getMSTime()) carries out
    /// (`BotPullPlan::Assignee`), and its planned ability in \a botSpell. Empty when the party has no plan or no such entry.
    /// The controller's lock held.
    ObjectGuid PlannedBot(BotInstanceController& controller, ObjectGuid party, BotPullPlan::EntryKind kind, uint32 spell,
        uint32 casterEntry, uint32 atMs, uint32* botSpell = nullptr);
    /// The members \a party's pull plan assigned to the soak of \a spell by \a casterEntry due at \a atMs (getMSTime()): its
    /// expected marked member first, then its soakers. Empty when none was assigned.
    std::vector<ObjectGuid> PlannedSoakers(BotInstanceController& controller, ObjectGuid party, uint32 spell, uint32 casterEntry, uint32 atMs);
}

#endif // TRINITYCORE_BOT_PULL_PLAN_ORDERS_H
