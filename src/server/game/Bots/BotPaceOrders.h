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

#ifndef TRINITYCORE_BOT_PACE_ORDERS_H
#define TRINITYCORE_BOT_PACE_ORDERS_H

#include "Define.h"

class BotInstanceController;
class InstanceMap;
struct BotDungeonRun;

/// The pace lane of the instance controller: a keystone run's walks between pulls. While nobody fights and the tank walks, each
/// member spends the movement abilities its spec's rows of `characters.bot_walk_pace` name, when `BotPaceRules::Decide` says that
/// the walk is worth it and the next fight does not miss it: the tank ahead while its party keeps up, the others behind it. A
/// dash or leap whose way or landing comes within a waiting creature's aggro radius is not made. The gather's walk stays the
/// tank's own (`BotAI::UseGatherWalkAbility`).
/// A long way out of combat is ridden (`BotPaceRules::DecideRide`): the tank's walk to its next pull with its whole party beside it, the
/// way of a member far behind its tank, and the run back of one that released. The lane summons the mount, and sets the rider on foot
/// ahead of the pull, the fight or a waiting creature (`BotPaceRules::EndOf`). Row `Group.pace.ride` at the end of each ride.
class TC_GAME_API BotPaceOrders
{
public:
    /// The controller's tick.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// Read `characters.bot_walk_pace` (boot).
    static void Load();
    /// Whether \a bot summons its mount or rides for this lane: it takes no target and casts nothing of its own until it is on foot.
    static bool Rides(Player const* bot);
    /// \a member, a Druid, takes Travel Form where it stands or runs, out of any other form. False when it cannot; \a refused receives a refusal.
    static bool TakeTravelForm(Player* member, bool* refused = nullptr);
    /// The yards a second \a bot runs on foot: a plan of a fight does not count on the mount it rides to it.
    /// The seconds \a member takes for \a yards after its party, ridden when that is faster and the place it stands on allows it.
    static float CatchUpSec(Player* member, float yards);
    static float FootSpeed(Player const* bot);
    /// The run speed rate the speed effects on \a bot make, without its Speed rating.
    static float EffectRate(Player const* bot);
    /// The yards a second \a bot runs on foot with no speed effect: the base speed and its Speed rating.
    static float SteadySpeed(Player const* bot);
    /// The yards a second \a member runs over the next \a ms: its speed now, less what a sprint that ends before then adds.
    static float SpeedOver(Player const* member, uint32 ms);
    /// The yards of a way of \a yards \a member goes on foot when it sets out where it is now (`BotPaceRules::FootYd`).
    static float FootYd(Player* member, float yards);
    /// The seconds \a member needs for \a yards of the cleared route from point \a from to point \a to, ridden where a mount carries it.
    static float WayBackSec(BotDungeonRun& run, Player const* member, std::size_t from, std::size_t to, float yards);
};

#endif // TRINITYCORE_BOT_PACE_ORDERS_H
