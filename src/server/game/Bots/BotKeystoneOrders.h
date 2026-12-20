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

#ifndef TRINITYCORE_BOT_KEYSTONE_ORDERS_H
#define TRINITYCORE_BOT_KEYSTONE_ORDERS_H

#include "BotDungeonMgr.h"
#include "Define.h"

class BotInstanceController;
class InstanceMap;
class Map;
class Player;

/// The keystone lane of the instance's order board: the start of a run on Mythic difficulty with a member's Mythic
/// Keystone for the dungeon, as a player party does it at the Font of Power. The controller decides the holder and the
/// Font, then per tick reads the party's readiness and orders each member's part (`BotOrder::KeystoneFields`):
///   * Walk: the holder and the puller walk to the Font and stand by it until the keystone is in; the rest follow the puller;
///   * Buff: a member that can cast a party buff a member lacks casts it (the party's first stage);
///   * Consume: once every member has the party buffs, each member uses its carried augment rune, dish and flask;
///   * Drink, Eat: once every member is buffed and fed, a member short of mana drinks, one short of health eats;
///   * ReadyCheck: the leader starts the ready check once the party stands at the Font, prepared (or the preparation's
///     bound ran out) and its healers have drunk;
///   * Answer: each member answers it, ready when it lacks nothing; a member not ready sends the party back to prepare;
///   * Countdown: the leader's countdown, once every member answered ready;
///   * Insert: the holder inserts the keystone at the countdown's end.
/// The phase and every decision are the run's `Keystone` state, written only here; the `Group.run.keystone` rows are the
/// timeline. Each member's tick acknowledges and carries out its orders (`Execute`).
class TC_GAME_API BotKeystoneOrders
{
public:
    /// The controller's tick: every run of the instance.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// \a bot's tick (`BotDungeonMgr::UpdateBot`, the controller held): carries out its open keystone orders. Returns true
    /// when the keystone start owns the bot's movement this tick (a walker by the Font, every member during the
    /// challenge mode's own countdown).
    static bool Execute(BotInstanceController& controller, Player* bot, BotDungeonMgr::Run& run, uint32 now, bool movementOverridden);
    /// Whether the keystone start holds \a run's members' own pre-pull consumables on \a map: until it is decided, and
    /// while the gathered party prepares (the controller's consume orders use them then).
    static bool HoldsConsumables(BotDungeonMgr::Run const& run, Map const* map);
    /// Whether \a run's keystone start is under way: from the gather to the challenge mode's own countdown.
    static bool Starting(BotDungeonMgr::Run const& run);
};

#endif // TRINITYCORE_BOT_KEYSTONE_ORDERS_H
