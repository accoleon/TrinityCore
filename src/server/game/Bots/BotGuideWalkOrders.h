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

#ifndef TRINITYCORE_BOT_GUIDE_WALK_ORDERS_H
#define TRINITYCORE_BOT_GUIDE_WALK_ORDERS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <cstddef>
#include <string>

class BotInstanceController;
class Creature;
class Group;
class InstanceScript;
class Player;
struct BotDungeonRun;
struct BotGuideStep;
struct BotInstanceRoutePoint;
struct DungeonEncounterEntry;

/// The guide walk of a dungeon run: the guide's cursor, its paths, the step loop, the step's chat lines and the
/// instance-route fallback. The state it works on is the run's (`BotDungeonRun::Walk`, `BotDungeonRun::Route`), held by the
/// instance's controller.
class TC_GAME_API BotGuideWalkOrders
{
public:
    using Run = BotDungeonRun;

    /// World thread, at startup: the creature spawns by map, which otherwise the first stalled run's map update builds.
    static void BuildMapSpawnIndex();

    /// Resolve the run's compiled dungeon guide, once, and say what it is: the
    /// guide keyed to the instance map the party is standing on
    /// (`BotGuideMgr::GetDungeonRoute`). Sets `GuideResolved` whatever the
    /// answer, so a map with no guide is asked about once and then keeps the
    /// proximity pack finder.
    static void ResolveGuide(Player* bot, Run& run);

    /// Moves `run.Walk.GuideOrder` up to the highest kill order whose boss is DONE with every earlier boss order DONE
    /// too, so a party entering an instance whose first bosses are done (a staged clear, a lock) does not walk back
    /// to the trash steps before them. Runs when the instance's DONE-boss count changes.
    static void SeedGuideFromBosses(Player* bot, Run& run);

    /// A staged group placed at a boss's pull point (a stage group's `cleared`, `BotStageMgr::ClearPathTrash`): the
    /// group's run in \a instanceId starts its guide at \a order with the order's `path` walked up to waypoint
    /// \a pathIdx, applied once on the run's next tick (`ApplyStagedGuideStart`).
    static void SetStagedGuideStart(ObjectGuid group, uint32 instanceId, uint32 order, uint32 pathIdx);

    /// The staged starts no run has taken yet (the teardown count's kept state).
    static std::size_t CountStagedStarts();

    /// The staged guide start `SetStagedGuideStart` holds for \a run's group and instance, once the guide resolved.
    static void ApplyStagedGuideStart(Player* bot, Run& run);

    /// The step the guide says the party is on: the first step at or after
    /// `run.Walk.GuideOrder` that the run can *act on* - a row with a world
    /// coordinate, or a `kill` row. The guide's own quest interactions
    /// (`talk`/`accept`/`turnin`) and its tactic lines (`tip`) are not steps of
    /// the march and are never returned, whatever else they carry: a `talk` row
    /// names a friendly NPC and has no point, so acting on it walks nowhere and
    /// pulls nothing. Within one order a pointed row beats a
    /// target-only `kill`, and a `kill` that names its creature entry beats one
    /// that does not (the run can observe the former finishing).
    static BotGuideStep const* CurrentGuideStep(Run const& run);

    /// `CurrentGuideStep` with the orders the run is done with stepped over first (done, outside the instance, out of reach,
    /// given up on), the step announced and its clocks started. Null when none is left, or after 8 steps in one tick.
    static BotGuideStep const* OpenGuideStep(Player* bot, Run& run, uint32 now);

    /// The run's guide goes back to \a order, which it gave up (\a why).
    static void ReturnToGuideOrder(Player* bot, Run& run, uint32 order, char const* why);

    /// The instance boss a `kill` order with no npc id names by name (nullptr = not linked); `bossIndex`
    /// is its index in the InstanceScript. Read-only, nothing cached.
    static DungeonEncounterEntry const* GuideLinkedEncounter(Player* bot, Run const& run, BotGuideStep const& step,
        InstanceScript*& script, uint32& bossIndex);

    /// The ending phase says the done row of an order whose boss died in the run's last tick.
    static void FinishLinkedGuideSteps(Player* bot, Run& run, uint32 now);

    /// \a step, or - for a kill order whose named creature has no live fightable spawn within
    /// `Bot.Dungeon.PullRange` of the guide's point while one stands elsewhere on the instance map - the
    /// order's row moved onto the spawn nearest that point (`Run::KillAnchor`, one `Guide.step.anchored` row
    /// per order and spawn). A named creature with no fightable spawn at all (a friendly creature of the boss's
    /// name) is stood in for by the fightable spawn the instance script maps to the same boss, the anchor's
    /// `NpcId` being that spawn's entry. The walk, its clear-the-way pick and the guide target search use it.
    static BotGuideStep const& SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep const& step);
    static BotGuideStep const& SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep&& step) = delete;

    /// The height of the step's point - the floor sBotGuideMgr->ResolveCoordinate resolves at (WorldX,
    /// WorldY) on the instance map the bot stands on (cached per step in the run). False (\a z the terrain's top, the
    /// walk's old target) when the bot is not on the step's map or the coordinate does not resolve: the step is then
    /// judged in 2D.
    static bool GuideStepZ(Player* bot, Run const& run, BotGuideStep const& step, float& z);

    /// The row the guide walk heads for on \a step - the order's next `path` waypoint
    /// (`BotGuideRoute::PathAt`) not yet reached or skipped, else \a step itself.
    static BotGuideStep const& GuideWalkTarget(Run const& run, BotGuideStep const& step);
    static BotGuideStep const& GuideWalkTarget(Run const& run, BotGuideStep&& step) = delete;

    /// The step's point is on this instance map and the puller is still beyond
    /// its arrive radius - the walk `WalkToGuideStep` would make this tick
    /// (what the walk's clear-the-way pick is asked for).
    static bool GuideStepAhead(Player* bot, Run const& run, BotGuideStep const& step);

    /// Walk the puller (and so the party behind it) to the current step's
    /// compiled world point. Returns true while the bot still has to walk, in
    /// which case the tick's pull is skipped.
    static bool WalkToGuideStep(Player* bot, Run& run, BotGuideStep const& step, uint32 now, bool movementOverridden);

    /// Whether the instance-route fallback is on (`Bot.Dungeon.Route.Enabled`,
    /// default 1). The control arm turns it off, which reproduces the pre-route
    /// hold exactly.
    static bool RouteFallbackEnabled();

    /// The route fallback itself, called where a run would otherwise hold: the
    /// compiled guide has no actionable order (`CurrentGuideStep` is null - the
    /// guide is exhausted, or the map has none) and `PickNextPack` found nothing
    /// within `Bot.Dungeon.PullRange`. Picks the next anchor - the next
    /// unconsumed `bot_instance_route` row, else the map-wide nearest live,
    /// attackable instance spawn (an unfinished instance encounter first) - and
    /// walks the puller to it with the same point-move and `Map::GetHeight`
    /// mechanics `WalkToGuideStep` uses. Returns true when the tick was consumed
    /// (walking, arrived, held for the party, or a stuck anchor given up on);
    /// false only when there is no anchor at all, which is when the caller's old
    /// "holds the run" line runs. \a leftRun is set when the tick's hold was the
    /// human leash *leaving* the run (`BotPrepOrders::Decision::Left`), so the caller
    /// stops before it reads the run again - exactly what the guided path's own
    /// `Left` return does.
    static bool AdvanceRoute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, bool& leftRun);

    // Restarts a guided run's step give-up clocks while a between-fights hold holds it.
    static void KeepGuideClocks(Run& run, uint32 now);

    /// The next boss of \a bot's guided run (the cooldown reserve, `boss_reserve`): true when a later or current kill
    /// step names an encounter boss that is not defeated, with its distance from \a bot (2D, yards; a step on another
    /// map or without a point reads as 0, the nearest). False when \a bot holds no guided run or every boss is done.
    static bool NextBossOf(Player* bot, float& distanceYd, uint32& bossEntry);

private:
    /// Whether \a step's order kills only bosses this instance holds out of reach: every kill row's creature that the
    /// instance script maps to a boss (`InstanceScript::GetBossIdOfCreatureEntry`) is not DONE and fails
    /// `CheckRequiredBosses` (a raid finder wing instance's bosses of other wings, a gated boss). \a bossId names one.
    static bool GuideOrderEncounterLocked(Player* bot, Run const& run, BotGuideStep const& step, uint32& bossId);

    /// Whether the current step is finished: a `kill` step whose creature entry
    /// the run has killed, or a step whose outcome the run cannot observe (an
    /// event, a talk, a click) once the party has held its point for
    /// `GUIDE_ARRIVE_HOLD_MS`.
    /// `encounter` is set when the order is linked to a boss of the instance's script and that boss is DONE.
    static bool GuideStepDone(Player* bot, Run const& run, BotGuideStep const& step, uint32 now,
        DungeonEncounterEntry const*& encounter);

    /// Advance `run.Walk.GuideOrder` to the next order that carries a row the run can
    /// act on (a point to walk to, or a `kill`), say so, and name the rows of the
    /// orders the cursor steps over that the run can never satisfy (the guide's
    /// own `talk`/`accept`/`turnin` interactions - it does not take the guide's
    /// quests), so a skipped guide block is visible in the log.
    static void AdvanceGuide(Player* bot, Run& run);

    /// One line naming a guide row the run can never satisfy (`talk`, `accept`,
    /// `turnin`) and is therefore skipping as done, rather than waiting on it.
    static void LogSkippedGuideRow(Player* bot, Run const& run, BotGuideStep const& step);

    /// Whether a guide row's own point lies inside the instance
    /// the run stands in. A row that does not is *not* walked to and does not
    /// become what the party marches to - the run names it and moves on, exactly
    /// like the un-satisfiable rows above.
    ///
    /// Two facts of the row are used, each cheap: the map the compiler filed it
    /// under (`instance_map`, which must be the map the run is on - the guide is
    /// keyed by instance map, so a mismatch is a row from another map's body), and
    /// its distance from the run's own entrance, bounded by
    /// `Bot.Dungeon.GuideStepMaxDistanceYards`. The distance is a squared compare
    /// against an already-captured point (`Run::EntranceX/Y`, the first position
    /// this party was seen at on this map - where the finder put it in, and where
    /// a wipe re-forms); no pathfinder, no `GetHeight`, no DB2 lookup, so it
    /// cannot be confused by an instance whose navmesh is incomplete (Wailing
    /// Caverns' is).
    ///
    /// \a outYards is the measured distance, for the log line.
    static bool GuideStepInsideInstance(Run const& run, BotGuideStep const& step, float& outYards);

    /// One line naming the step, its target and the distance that put it outside
    /// the instance - the shape of the skip lines above, so a run's log says what
    /// it refused to do and why.
    static void LogOutOfInstanceGuideRow(Player* bot, Run const& run, BotGuideStep const& step, float yards);

    /// Move the waypoint cursor onto \a step's order (a new order starts at its first waypoint) and past
    /// the waypoints the walk is done with: reached (`Travel.steer.path_waypoint`), or skipped
    /// (`Travel.steer.path_waypoint_skipped`: `other_map`; `passed` - the puller stands in reach of a later waypoint or
    /// of the step's point; `no_progress` for half the walk timeout).
    static void AdvanceGuidePath(Player* bot, Run& run, BotGuideStep const& step, uint32 now, uint32 walkTimeoutMs);

    /// The un-engaged hostile the walk clear would pull from guide waypoint \a point (within `Bot.Dungeon.WalkClearRange`
    /// of it and in sight of a party standing there), or null.
    static Creature* WaypointWalkClearTrash(Player* bot, Run& run, BotGuideStep const& point, float range);

    /// The `Travel.steer.path_waypoint[_skipped]` row of waypoint \a idx of \a step's order.
    static void GuidePathRow(Player* bot, Run const& run, BotGuideStep const& point, uint32 idx, uint32 count, uint32 now,
        char const* skipReason);

    /// Why a raid finder wing instance does not walk an instance-route row (the map entrance row, a row leading to a
    /// boss whose encounter this instance holds out of reach), nullptr for a row it walks.
    static char const* RouteRowOutsideWing(Player* bot, BotInstanceRoutePoint const& row);

    /// The `lead.drive route_row_done` row of a route row the leader consumed or arrived at.
    static void RouteRowDone(Player* bot, Run const& run, BotInstanceRoutePoint const& row, float radius, char const* how);

    /// Say one guide line to \a group's chat as \a speaker (party, or raid in a
    /// raid group), and log it - the headless stacks have no chat frame to read
    /// it from. \a role is the tactic's own role tag, empty for a step's line.
    static void GuideChat(Run const& run, Group* group, Player* speaker, BotGuideStep const& step, std::string const& role, std::string const& text);

    /// Announce \a step to the party: hand every tactic line of its order to the
    /// members holding the role it is addressed to - the line is logged *as that
    /// bot*, with the mechanic the framework implements for it named when there
    /// is one (a front arc, a spread, a ground effect) - and kept in
    /// `run.Walk.MemberTips` so the run's state says what each role was told. With
    /// `Bot.Dungeon.GuideChat` on, the step's own guide line is said to the party
    /// by \a voice (the puller, i.e. the tank) and each tactic line by the first
    /// member holding its role, so a human in the group is guided through the
    /// instance in chat. Called once per step order.
    static void AnnounceGuideStep(Run& run, BotGuideStep const& step, Player* voice);
};

#endif // TRINITYCORE_BOT_GUIDE_WALK_ORDERS_H
