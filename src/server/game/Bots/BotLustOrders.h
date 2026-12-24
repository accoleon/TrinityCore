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

#ifndef TRINITYCORE_BOT_LUST_ORDERS_H
#define TRINITYCORE_BOT_LUST_ORDERS_H

#include "Define.h"
#include "ObjectGuid.h"

class BotInstanceController;
class Creature;
class Group;
class Map;
class Player;

/// The world's side of `BotLustSchedule` in a party instance (not a raid): reads the party's fight now, the route pulls and
/// guide bosses ahead of its run, its damage (`BotGatherCapacity`) and the time until its raid haste is ready, and keeps the
/// schedule's answer per party on the controller's lust state. `BotRotationMgr::PlanLustOrders` makes the order,
/// `LustOrderHolds` keeps the rotation's own lust rows out of a fight the schedule holds it from, and the rotation gate
/// `potion_waits_for_lust` reads the potion's side. The same fights ahead answer whether a member keeps a major cooldown for a
/// later stand (the gates `burst_waits` and `burst_waits_for_stand`).
class TC_GAME_API BotLustOrders
{
public:
    /// The controller's tick for the party of \a group on \a map: the schedule once a second while the party fights. The
    /// creature the haste's order is measured to when the fight now takes it, null otherwise. A boss's own pull plan names
    /// the moment there: \a bossPull only answers whether that plan's lust entry stands (`Holds`).
    static Creature const* Update(BotInstanceController& controller, Map* map, Group* group, bool bossPull, uint32 now);
    /// Whether the schedule keeps the haste of \a group for a later fight.
    static bool Holds(BotInstanceController& controller, ObjectGuid group);
    /// Whether the schedule of \a group gives the fight now the haste. A haste that comes off its cooldown in a fight waits for the
    /// schedule's answer: `Holds` only says that a ready one is kept.
    static bool Grants(BotInstanceController& controller, ObjectGuid group);
    /// On a route with a burst plan the plan answers for the presses it names (`BotBurstOrders::Holds`), here and in `BurstWaits`.
    /// Whether \a bot keeps its damage potion for the haste its party has planned, or for a better fight close ahead.
    static bool PotionWaits(Player const* bot);
    /// Whether \a bot keeps a ready major cooldown for its party's stand: the pack does not stand yet, or a later one is
    /// worth the wait (`BotLustSchedule::BurstWaits`). The cooldown is that of \a spell, 0: one of `DEFAULT_BURST_SEC`.
    static bool BurstWaits(Player const* bot, uint32 spell);

    /// Whether the party of \a group strikes a gather with its major cooldowns now: the pack closes on its stand, or stood up less than
    /// `BotLustSchedule::Config::BurstWindowSec` ago. The dealers' area damage is worth most then.
    static bool BurstOn(BotInstanceController& controller, ObjectGuid group, uint32 now);
    /// The seconds until the next gather of \a group stands as last projected, negative for none ahead;
    /// \a x and \a y receive where a creature of it stands.
    static double GatherInSec(BotInstanceController& controller, ObjectGuid group, uint32 now, float& x, float& y);

    static constexpr double DEFAULT_BURST_SEC = 90.0;
};

#endif // TRINITYCORE_BOT_LUST_ORDERS_H
