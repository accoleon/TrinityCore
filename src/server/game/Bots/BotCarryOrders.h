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


#ifndef TRINITYCORE_BOT_CARRY_ORDERS_H
#define TRINITYCORE_BOT_CARRY_ORDERS_H

#include "BotDungeonMgr.h"
#include "Define.h"

class BotInstanceController;
class Creature;
class InstanceMap;
class Player;
class Unit;

/// The carry lane of the instance controller: route pulls carried into a boss's pull (the guide's `route ... into BOSS
/// [keys MIN[-MAX]]`). The controller decides, per tick, which creatures wait walked past until their boss can be pulled
/// (alive, out of combat, not immune to players: its gate is open): the carried pulls' creatures, every creature standing
/// beside one (its pull would wake the carried pack), and the route pulls deferred behind the carry because the walk to
/// them has no way round a waiting creature (they wait until the boss fights the party or dies). The decision is the
/// run's `Carry` state: the pickers walk past a waiting creature (`BotDungeonMgr::RouteWalksPast` reads `Waits`), the pull
/// walk (`BotPullApproachOrders`) gathers the carried pulls as one pull once the boss is ready (`ReadyBoss`) and fights them
/// at a stand before the boss; the puller pulls the boss with the ones still alive (`BotPrepOrders::UpdateLeftover`).
/// A carried creature that stands off from its boss, out of the cleave, is pulled in beside him (`pull carry pull_in`).
/// A waiting creature that fights the party before its boss is ready is named (`pull carry woken`). A carried pull the puller's
/// own walk has no way round for a few seconds is fought where it stands (`pull carry no_way_round`).
class TC_GAME_API BotCarryOrders
{
public:
    /// The controller's tick: every run of the instance.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// The boss \a creature's route pull is carried into at the run's keystone level, 0 when none.
    static uint32 IntoOf(BotDungeonMgr::Run const& run, Creature const* creature);
    /// Whether \a creature waits, walked past, for its carry boss (the lane's last decision).
    static bool Waits(BotDungeonMgr::Run const& run, Creature const* creature);
    /// Whether \a tank sets out for \a boss now though it is still immune: the instance names the moment it is attackable, and the
    /// walk there takes as long (`BotCarryRules::LeavesForBoss`).
    /// \a leadMs: asked that long ahead.
    static bool LeavesForBoss(Player* tank, BotDungeonMgr::Run& run, Creature* boss, uint32 leadMs = 0);
    /// Whether the puller holds its pull of \a boss: a pull carried into it still lives, not gathered yet (the carry gather
    /// comes first; bounded once the boss is ready).
    static bool HoldsBoss(BotDungeonMgr::Run const& run, Creature const* boss);
    /// The boss of \a entry while the lane decided it can be pulled, null when it waits.
    static Creature* ReadyBoss(Player* tank, BotDungeonMgr::Run const& run, uint32 entry);
    /// The carry gather of \a run ended with no creature drawn: its boss has no carry, its route pulls are ordinary pulls.
    static void NothingDrawn(BotDungeonMgr::Run& run, Player* tank);
    /// A member's own walk of \a bot to (\a x, \a y, \a z) (a run back to the party, a nav-link approach) whose navmesh path
    /// passes within the aggro reach of a creature waiting for its carry boss: where to walk first in (\a wx, \a wy, \a wz)
    /// (the path point before the reach, then a rim waypoint round it; where the member stands when no way round is clear),
    /// true; false when the path keeps clear. \a caller names
    /// the walk on the `Travel carry round` row.
    /// \a all: the walk goes round every creature nobody has pulled, as a member's own way does; where no way round leads there it goes straight.
    static bool WaypointRound(Player* bot, float x, float y, float z, float& wx, float& wy, float& wz, char const* caller = "", bool all = false);
    /// Whether \a member follows a way over the floor `WaypointRound` found to (\a x, \a y): it leads round what the straight line crosses.
    static bool OnFoundWay(Player const* member, float x, float y);
    /// The walk to \a head has no way round the waiting \a blocker: the head's route pull is deferred behind \a blocker's
    /// carry (it waits until that boss fights the party or dies). False when the head is on no route pull or is carried.
    static bool Defer(BotDungeonMgr::Run& run, Player* tank, Creature* head, Creature* blocker);
    /// The puller of \a run has no way round the waiting \a creatures and nothing of its pull fights: their carry ends once that stays so
    /// (`BotCarryRules::Shut`).
    static void NoteShut(BotDungeonMgr::Run& run, std::vector<Creature*> const& creatures, uint32 now);
    /// The route pulls of the waiting \a creatures are carried no more, and the creatures wait no more: they are ordinary route pulls for the
    /// rest of the run. \a result names the cause on the `pull carry` row. False when none of them is on a carried pull.
    static bool EndsFor(BotDungeonMgr::Run& run, Player* tank, std::vector<Creature*> const& creatures, char const* result);
    /// The party resumes after a death or a wipe: a carry boss that stands alive out of combat has reset, so its carry is
    /// open again, and the marks of the lost attempt (the hold's clock, the opened gather, the woken creatures) go.
    static void NoteResume(BotDungeonMgr::Run& run, Player* voice);
};

#endif // TRINITYCORE_BOT_CARRY_ORDERS_H
