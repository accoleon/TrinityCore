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

#ifndef TRINITYCORE_BOT_BOON_ORDERS_H
#define TRINITYCORE_BOT_BOON_ORDERS_H

#include "Define.h"
#include "Position.h"
#include <optional>
#include <vector>

class BotInstanceController;
class InstanceMap;
class Player;
struct BotDungeonBoon;
struct BotDungeonBoonTarget;
struct BotDungeonRun;
struct BotGuideStep;

/// The boon lane of the instance's order board: a guide boon (`bot_dungeon_boon`, the guide's `boon` line) is an object a
/// member uses for a party aura before the step's boss. The controller decides, per tick, whether the party needs the boon
/// of its current guide step before its next pull (a living member lacks the aura, or holds it under the refresh time; a
/// usable spawn and a member able to use it are left) and which spawn: the decision is the run's `Gates.Boon*` state, which
/// the puller reads (`BoonOf`) to walk the party to the spawn before the route's next pull. A run on a route
/// is not walked to a spawn: one member fetches the boon alone (`Gates.BoonFetch`) while the puller goes
/// on, through its pulls, and follows after; neither the walk nor a pull waits for it (`BotDungeonPrepRules::FetchGoesOn`). While the puller draws a
/// gather, a member that nothing attacks uses a spawn it passes (`PASS_WAY_YARDS`), or one a short way off its walk to the gather's stand
/// (`BotDungeonPrepRules::BoonDetourPays`), once no creature that waits is on the way there (`Gates.BoonPassing`); no other member sets out
/// for one while the puller draws or fights (`BotDungeonPrepRules::BoonWayOpen`). Off a route, once the
/// puller is as near as its user's walk, form and cast take, the controller picks the user (a member that meets the use now, else one that knows the
/// boon's form spell; the nearer among equals) and gives it a boon order (`BotOrder::BoonFields`): walk to the spawn,
/// take the form, use it. The order lands when every living member carries the aura; a use that gives nothing is tried
/// again, and a spawn is given up after its tries or its stall.
class TC_GAME_API BotBoonOrders
{
public:
    /// The controller's tick: every run of the instance.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// (Re)load `characters.bot_dungeon_boon` with the dungeon gates (`BotGateOrders::LoadTable`); at world
    /// init and by `.bots navlinks reload`. Swapped whole.
    static void LoadDungeonBoons(bool reload = false);
    static std::vector<BotDungeonBoon> CopyDungeonBoons(uint32 mapId);
    /// The boon of \a step the controller decided the party uses before its next pull (`BotBoonOrders`): true with
    /// \a boon naming the spawn and whether the puller \a bot stands by it.
    static bool BoonOf(Player* bot, BotDungeonRun& run, BotGuideStep const& step, uint32 now, BotDungeonBoonTarget& out);
    /// One tick of the puller's walk to a boon: it marches the party to the spawn (nav links, near-mouth approach) and
    /// holds by it while the controller's boon order is carried out.
    static bool BoonWalk(Player* bot, BotDungeonRun& run, BotDungeonBoonTarget const& boon, uint32 now, bool movementOverridden);
    /// Whether \a bot carries out a boon order at a gather's stand (in or out of the fight) or fetches a boon alone (until something fights it): its walk to the spawn, the form
    /// and the use's cast. The party layer gives it the bot's movement (`MoveOwner::Boon`) and the rotation holds meanwhile.
    static bool HoldsBot(Player const* bot);
    /// Whether \a bot walks to a boon and keeps a speed ability of \a cooldownMs for the longer walk after the use, to the gather's stand or
    /// its puller (`BotDungeonPrepRules::SpeedKeptForWayOn`).
    static bool KeepsSpeed(Player* bot, uint32 cooldownMs);
    /// Whether \a member used a boon it passed during \a run's gather and is still on its way from there to the gather's stand or its puller.
    static bool UsedPassing(BotInstanceController& controller, BotDungeonRun const& run, Player const* member);
    /// Whether \a member is out alone for a boon of \a run: its order is open, or it has used it and is on its way back.
    static bool OnErrand(BotInstanceController& controller, BotDungeonRun const& run, Player const* member);
    /// Where \a member walks to use a boon, for the lane that lets it ride there: nothing once the use is cast.
    static std::optional<Position> WalksTo(BotInstanceController& controller, BotDungeonRun const& run, Player const* member);
    /// \a bot's tick (`BotInstanceController::UpdateBot`, the controller held): carries out its open boon order. Returns true
    /// while the order owns the bot's movement.
    static bool Execute(BotInstanceController& controller, Player* bot, BotDungeonRun& run, uint32 now, bool movementOverridden);
    /// Whether \a run follows a keystone route (`BotPullerOrders::RunRoute`), read from its puller.
    static bool OnRoute(Player* puller, BotDungeonRun& run);
};

#endif // TRINITYCORE_BOT_BOON_ORDERS_H
