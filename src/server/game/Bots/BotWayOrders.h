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

#ifndef TRINITYCORE_BOT_WAY_ORDERS_H
#define TRINITYCORE_BOT_WAY_ORDERS_H

#include "BotGroundTypes.h"
#include "BotWayRules.h"
#include "MoveSplineInitArgs.h"
#include "BotDungeonMgr.h"
#include "Define.h"
#include <vector>

namespace BotPlacePlan { struct Sleeper; }
class Creature;
class Player;
class Unit;

/// The way lane of the instance controller: only the puller starts a fight, and only the one it chose. A walk of any other member of a keystone run,
/// whatever layer issued it (the follow, a chase, a kick's step-in, an errand, the regroup, the shelter), that comes within the
/// aggro radius of a creature nobody has pulled - a patrol's where it will be by then - is led round it; where no way round
/// exists the member takes the tank's own trail, else it stands until the tank has pulled the creature or it has walked by,
/// `BotWayRules::HOLD_MAX_MS` at most. Before a creature that is on no pull of a route with a corridor it stands until a way exists. Before a creature that stands it goes back to the tank's walk and up it. The hazard escapes and the encounter's moves outrank it.
/// The puller itself is led on the walks no plan of its own keeps clear (`BotWayRules::LeadsPuller`): a chase of a creature that does not fight
/// yet, the walk to a gate's spawn, the recovery's walk and what it walks while it waits on the way of a gather. It waits for a patrol only; a creature that stands where no way round exists is walked past, except one the corridor keeps it from.
class TC_GAME_API BotWayOrders
{
public:
    /// \a bot's tick (`BotAI::UpdateInstanceParty`, after the mechanics). True while the lane owns the bot's movement.
    static bool Owns(Player* bot);
    /// Whether a patrol holds a living member of \a run's party back, or a member steps back from one now.
    static bool HeldByPatrol(Player* tank, BotDungeonMgr::Run const& run);
    /// Whether the healer of \a tank's party is such a member.
    static bool HealerHeld(Player* tank, BotDungeonMgr::Run const& run);
    /// Whether the puller \a tank of \a run stands and waits for such a member (`BotCorridorRules::WaitsForMembers`).
    static bool WaitsForMembers(Player* tank, BotDungeonMgr::Run& run);
    /// Whether the lane walks \a member of \a run now.
    static bool Leads(BotDungeonMgr::Run const& run, ObjectGuid member);
    /// Whether the lane keeps \a bot standing in a pocket between creatures that stand: the search over the floor found no way out. False for
    /// one sent to a gate's spawn by itself: its way is not to the tank.
    static bool InPocket(Player* bot);
    /// The creature nobody has pulled that a straight move of \a bot (a leap, a charge) to (\a x, \a y, \a z) would wake, null
    /// for none and outside a keystone run. The puller's leap onto the pull it opens wakes none (`BotWayRules::MindsLeap`).
    static Creature* Wakes(Player* bot, float x, float y, float z);
    /// Adds to \a disks the reach of every creature nobody has pulled that stands near \a bot (`BotGroundWalk::KeepsOut`), for a way round lasting
    /// ground to (\a x, \a y): one that leads through such a reach ends in this lane's hold. Nothing for the puller and outside a keystone run.
    static void AddStandingReach(Player* bot, float x, float y, std::vector<BotGroundWalk::Disk>& disks);
    /// The ground round \a bot of the creatures nobody has pulled, for the places of its party; empty outside a keystone run.
    static std::vector<BotPlacePlan::Sleeper> SleepersOf(Player* bot);
    /// The creature nobody has pulled that \a bot's walk to (\a x, \a y, \a z) would wake, null for none and outside a keystone run.
    static Creature* WalkMeets(Player* bot, float x, float y, float z);
    /// As `WalkMeets`, of the creatures that stand alone, each at the nearer berth the lane allows where the wider one has no way.
    static Creature* StandingMeets(Player* bot, float x, float y, float z);
    /// Whether the lane keeps \a member of \a run standing before a creature that stands: it found no way round it.
    static bool HeldByStanding(BotDungeonMgr::Run const& run, ObjectGuid member);
    /// \a way: the walk of \a summon after its owner. One that would wake a creature nobody has pulled is replaced by a walk along the tank's own;
    /// false when that would wake one too: the summon stands. True with \a way as it is for any other creature than a bot's summon in a keystone run.
    static bool LeadsSummon(Unit* summon, Unit* owner, Movement::PointsArray& way);
    /// Whether \a summon's walk to \a target would wake such a creature.
    static bool SummonWakes(Unit* summon, Unit const* target);
    /// Whether \a bot may call summons that fight: its \a target is alive within \a targetYd, and no creature nobody has pulled notices them where they
    /// appear, on their way to the target or beside it (`BotWayRules::CalledWake`). Outside a keystone run the target alone counts.
    static bool SummonsFit(Player* bot, Unit const* target, float targetYd, BotWayRules::Called const& called = {});
    /// The combat reach a summoned \a entry has, the largest of its models.
    static float SummonedReach(uint32 entry);
    /// Whether nothing \a bot puts down at (\a x, \a y, \a z) for \a sec seconds is noticed there by a creature nobody has pulled, a patrol on its walk
    /// included: a totem is a unit to them as a member is, noticed by its own combat reach \a reachYd. True outside a keystone run.
    static bool StandsUnnoticed(Player* bot, float x, float y, float z, float sec, float reachYd);
    /// Whether a patrol nobody has pulled notices \a bot at (\a x, \a y, \a z) between \a fromSec and \a toSec from now. False outside a keystone run.
    static bool PatrolComes(Player* bot, float x, float y, float z, float fromSec, float toSec);
    /// Whether a creature that can come after \a bot strikes it, or any creature casts at it now.
    static bool Beset(Player const* bot);
    /// Whether no healer of \a bot's group reaches it.
    static bool OutOfHeal(Player const* bot);
    /// The creatures nobody has pulled round the puller \a tank, none of the pull under way, with their combat reach (`BotWayRules::StruckOnWay`).
    static std::vector<BotWayRules::Body> Unpulled(Player* tank, BotDungeonMgr::Run& run, uint32 now);
    /// What is left of \a bot's walk under way; empty: it stands.
    static std::vector<BotWayRules::Step> WalkLeft(Player const* bot);
};

#endif // TRINITYCORE_BOT_WAY_ORDERS_H
