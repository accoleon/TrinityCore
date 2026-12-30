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

#ifndef TRINITY_BOT_STEER_H
#define TRINITY_BOT_STEER_H

#include "Define.h"
#include "ObjectGuid.h"
#include "MovementDefines.h"
#include "MoveSplineInitArgs.h"
#include <cmath>
#include <initializer_list>

class Map;
class ObjectGuid;
class Player;
class PathGenerator;
class PhaseShift;
class Unit;
class dtNavMeshQuery;

/**
 * Every bot walk steers within a visible horizon. Planning (the Router, the guide, a dungeon route, a
 * vendor or a dig site) gives the target point; the movement toward it is a navmesh path to a point at
 * most `STEER_HORIZON_YD` (2D) ahead, re-planned from the bot's new position when that leg ends. A
 * target inside the horizon is pathed directly. TrinityCore is therefore never asked for a path whose
 * destination lies in an unloaded mmap tile, which it would answer with a straight-line shortcut
 * (`PATHFIND_NOT_USING_PATH`).
 *
 * A leg beyond the horizon goes along the 2D bearing bot -> target, and when the navmesh has no path to
 * that point, along bearings +30, -30, +60, -60 degrees. When none is pathable nothing new is issued and
 * the caller's own stall/deadline logic decides. Arrival is always the caller's range check: a leg point
 * is never an arrival.
 *
 * Events: `Travel.steer.leg` per issued leg, `Travel.steer.blocked` when every bearing fails
 * (docs/bot-events.md).
 *
 * A flying bot (MOVEMENTFLAG_FLYING, no transport or vehicle) steers in the air instead: the leg to the target (capped at
 * the horizon) is a straight fly spline when the line of sight holds and every sample keeps a clearance above the
 * ground or water (the final descent onto a ground target excepted), else BotTravelMgr::PlanFlightLine's
 * climb/cruise/descend, else a `Travel.steer.blocked` whose tries name the air refusal. `leg_cause` is `air` or
 * `air_cruise`, `path_type` 0. A leg that ends on the ground lands: FLYING is cleared when its spline finalized.
 * A ground target inside the horizon that both refuse (under a roof, a porch, a canopy) gets a third try, `air_land_near`: the
 * nearest open ground at the target's level (rings of 6-40 yd, the bot's side first) with a navmesh walk to the target
 * (NORMAL, or INCOMPLETE ending within 5 yd of it), flown to and landed on;
 * the walk is then steered on the ground. A search with no candidate adds ` near:<refusal counts>` to the blocked tries.
 *
 * Under the world: a bot far below the terrain, off the navmesh, with no floor under it, never gets a path
 * (PathGenerator finds no start poly). `ProbeUnderworld` is the one detector: alive, not flying/swimming/
 * on a transport, no floor within UNDERWORLD_FLOOR_YD below, the top-down ground more than
 * UNDERWORLD_GROUND_ABOVE_YD above and no navmesh poly within UNDERWORLD_POLY_YD. It runs when a bot enters
 * the world (`login`) and after UNDERWORLD_BLOCKED_RUNS consecutive `Travel.steer.blocked` at one spot
 * (`travel`); `RecoverUnderworld` moves the bot to the ground above (a poly within 3 yd of it), else the
 * nearest graveyard, else its homebind, and emits `Travel.underworld.recovered`. `.bots underworld` scans
 * the roster with the same probe (offline characters against the map's terrain and navmesh).
 *
 * Above the floor: the same probe also flags a bot stranded high over the navmesh - a bot left on a
 * spline end in mid-air or on a model surface the navmesh does not cover: alive, not flying/swimming/on a transport,
 * not under the world, no poly within UNDERWORLD_POLY_YD and the nearest poly (box 3/10/25/50 yd) lying more than
 * UNDERWORLD_ABOVE_YD below it. Every walk from there is FARFROMPOLY_START. The verdict does not read the ground
 * (a model surface under the bot may hold it, which keeps the fall-first rule from dropping it). Same triggers;
 * `RecoverUnderworld` puts it on that nearest poly (method `nearest_poly`), else the graveyard / homebind; the row's
 * `kind` is `above` (`under` for the under-the-world case).
 *
 * Below the floor: a bot standing on a floor the navmesh does not cover (an unmeshed pit it fell into) with the closest
 * poly in 3D (the smallest distance over the probe's boxes, not the first box's hit: under a pit a deeper floor lies
 * within the 3 yd box) more than UNDERWORLD_BELOW_YD above it - off the navmesh (no poly within UNDERWORLD_POLY_YD), a
 * floor within UNDERWORLD_FLOOR_YD under its feet, not under the world. Every walk from there is FARFROMPOLY_START and the
 * floor exit finds no walk up. Only the `travel` trigger recovers it (after the floor exit is refused and the blocked
 * runs pile up at one spot), never `login`, so a bot that can walk out never gets it; there it takes precedence over
 * `above`. `RecoverUnderworld` puts it on that closest poly (method `nearest_poly`); the row's `kind` is `below`.
 */
namespace BotSteer
{
    constexpr float STEER_HORIZON_YD = 80.0f;   // the longest leg, 2D
    constexpr float LEG_REPLAN_YD = 10.0f;      // a leg point this close takes the next leg

    struct Issue
    {
        bool Issued = false;        // a MovePoint was sent this call
        float X = 0.0f, Y = 0.0f, Z = 0.0f; // where it was sent (the target or a leg point)
        bool Leg = false;           // the point is a horizon leg, not the target
        bool NavLink = false;       // the leg is a nav link's approach or hop: its point is a mouth, maybe away from the target
        bool AwayLeg = false;       // the leg leads away from the target on purpose: a nav link's (NavLink), or a far leg on the
                                    // polygon-capped prefix of the way to a reachable target whose end lies farther from it
                                    // than the bot (the walk watchdogs count the bot moving as progress)
        char const* DstShortcut = "none"; // PathGenerator's shortcut cause for the direct path to the target
        bool Blocked = false;       // No leg was accepted this call (the Travel.steer.blocked case)
        uint32 DirectType = 0;      // The PathGenerator type of this call's path straight to the target (0 = none planned)
        float DirectGap = -1.0f;    // 3D from that path's end to the target (-1 = none planned)
    };

    /// The leg counters of the bot's current steering target (the `.bots moveto` result and collision hits).
    struct LegStats
    {
        uint32 Legs = 0;
        uint32 LegPathType = 0;         // the PathGenerator type of the last issued leg
    };
    TC_GAME_API bool GetLegStats(ObjectGuid guid, LegStats& out);
    /// The steering target of the bot's current walk (`MoveTo`'s x, y, z) when the bot's spline ends at that walk's current
    /// leg point or at the target (\a splineEnd): a walk of short legs (path corners, follow stops) toward a farther target.
    /// False on a transport deck or when the spline belongs to another walk.
    TC_GAME_API bool GetWalkTarget(ObjectGuid guid, G3D::Vector3 const& splineEnd, float& x, float& y, float& z);
    /// Steers `bot` toward (x, y, z). Returns true when a new point movement was issued. The same target
    /// (within `sameTargetYd`) is not re-issued while its point movement runs, except to take the next leg
    /// when the bot is within LEG_REPLAN_YD of the current leg point. `caller` is a static string tag.
    /// \a straightPath plans the leg inside the horizon from the corridor's straight path first
    /// (PathGenerator::SetUseStraightPath: findStraightPath corners plus the corridor height points), its interior points
    /// lifted to the standable surface over their polygon when the core's height probe snapped them to a floor below
    /// (LiftSnappedPathPoints); the smooth path is the fallback.
    TC_GAME_API bool MoveTo(Player* bot, float x, float y, float z, char const* caller, Issue* issue = nullptr, float sameTargetYd = 0.5f,
        bool straightPath = false);
    /// An interior point of \a pts lying more than SURFACE_STEP_UP_YD under the navmesh polygon at its (x, y) -
    /// PathGenerator::NormalizePath probes the height from the point's polygon height + 0.5, which starts under a
    /// collision surface the navmesh lies 2-4 yd under (Den of Nalorakk, (4234.13,-5550.41): polygon 61.58, ground 63.41,
    /// snapped to 46.57) - takes the standable surface found from 3 yd over the polygon, else the polygon's height.
    /// Returns the number of points lifted.
    TC_GAME_API uint32 LiftSnappedPathPoints(Map* map, PhaseShift const& phaseShift, Movement::PointsArray& pts);
    /// The length of the way over the points of \a pts.
    TC_GAME_API float PathLength(Movement::PointsArray const& pts);
    /// A path counts as reaching a point when its last point lies this close to it (the navmesh end).
    constexpr float WALK_END_YD = 5.0f;
    /// The length of \a path when it is a complete walk to \a to, else infinite: not PATHFIND_NORMAL (INCOMPLETE, NOPATH),
    /// cut at the point limit (PATHFIND_SHORT), or ending more than WALK_END_YD from it.
    TC_GAME_API float CompleteWalkYards(PathGenerator const& path, G3D::Vector3 const& to);
    /// The shortest walk from the bot to \a to over one authored open-world link the steering crosses (`walk`, `drop`), of
    /// those whose near mouth it considers from here: the walk to the near mouth, the crossing, and the walk from the far
    /// mouth, both walks complete. Infinite without one; no path is asked when no link is in reach.
    TC_GAME_API float LinkWalkYards(Player const* bot, G3D::Vector3 const& to);
    /// Drop the bot's steering state (target, leg, blocked back-off): its next MoveTo plans afresh. A walk that something
    /// else ended (a carried ride) must not be taken for the one still running toward the same target.
    TC_GAME_API void Forget(ObjectGuid guid);
    /// Ends \a bot's walk that was launched at less than half its present speed: a launched leg keeps the pace it began with, so one begun
    /// under a slow crawls on after it. Whoever ordered the walk orders it again. False: it walks at its speed, or not at all.
    TC_GAME_API bool EndSlowedLeg(Player* bot);
    /// Ends \a bot's walk, chase or follow where it stands. `MotionMaster::MoveIdle` leaves the running generator in place: a chase
    /// goes on with its target's next step, and a move that has not begun yet begins after the stop. A jump and a push go on.
    TC_GAME_API void Halt(Player* bot);
    /// Whether `Halt` ends the running generator \a active (`MOTION_SLOT_ACTIVE`): not a jump, a fall or a push.
    constexpr bool EndsMove(MovementGeneratorType active, bool jumping) { return !jumping && active != EFFECT_MOTION_TYPE; }
    /// The Steer entry of BotMgr::LogoutBot's teardown list: `Forget` plus the per-bot state a new run
    /// keeps (the walk escape, the walk_reject throttle, the crossed nav link's cooldown, the surface window).
    TC_GAME_API void StopBot(ObjectGuid guid);
    /// How many of the per-bot tables (BotSteer.cpp) still hold \a guid; \a kept receives 0.
    TC_GAME_API std::size_t CountBotState(ObjectGuid guid, std::size_t& kept);
    /// An air leg that ends on the ground or the water surface clears MOVEMENTFLAG_FLYING once its spline
    /// finalized at that end (Travel.steer.air_land), so the next MoveTo steers on the ground. Called every bot update
    /// and at the start of MoveTo; free while no such leg is pending.
    TC_GAME_API void NoteAirLanding(Player* bot);

    /// The surface a walking position stands in. A client reports a position on the surface it stands on;
    /// a server-moved bot can sit under a building's floor (a spline line under stair treads, a target z on a floor
    /// slab's underside), where the core finds no building and reads the terrain's area, outdoors.
    constexpr float SURFACE_STEP_UP_YD = 1.0f;     // the client's step-up: the surface a position is under is read from this far above it
    constexpr float SURFACE_LIFT_YD = 2.0f;        // a surface this close above the position is the one it stands in
    constexpr float SURFACE_HEADROOM_YD = 2.0f;    // a standable surface has no model surface this close above it
    constexpr float SURFACE_EPS_YD = 0.05f;        // closer than this is on the surface
    struct SurfaceRead
    {
        float Surface = -200000.0f;     // the first surface at or below z + SURFACE_LIFT_YD (vmap and terrain)
        float Depth = 0.0f;             // Surface - z when the position is under it, else 0
        float FloorBelow = -200000.0f;  // the first surface below z + SURFACE_EPS_YD: the one the position is on
        bool Headroom = false;          // Surface is standable (HasHeadroom)
    };
    TC_GAME_API SurfaceRead ReadSurface(Map* map, PhaseShift const& phaseShift, float x, float y, float z);
    /// (x, y, z) has standing room: no model surface (doodads aside) within SURFACE_HEADROOM_YD above it. The underside
    /// of a floor slab, which a downward probe from inside the slab reads as a floor, has the slab's top face above it.
    TC_GAME_API bool HasHeadroom(Map* map, PhaseShift const& phaseShift, float x, float y, float z);
    /// The next surface down from \a from, for a top-down listing of the floors at (x, y): the first within 500 yd, else
    /// the terrain, or the floor laid on it when the terrain has no standing room. Map::GetHeight answers the terrain at
    /// any depth but a model surface only within its search, so over a deeper gap (a cavern's sky shell) it passes over
    /// that floor. The surfaces hanging in such a gap (tree crowns, more shell) are not listed. Where the terrain has a
    /// hole, the first model surface at any depth.
    TC_GAME_API float NextSurfaceDown(Map* map, PhaseShift const& phaseShift, float x, float y, float from);
    /// (x, y, z) is inside a building: the surface it stands on or in (a standable surface within
    /// SURFACE_LIFT_YD above it when it is under one) is a WMO group the core reads indoors.
    TC_GAME_API bool IndoorsAt(Map* map, PhaseShift const& phaseShift, float x, float y, float z);
    /// (x, y, z) is a landing point (a surface within SURFACE_LIFT_YD of it) inside a building or on top of
    /// one: a standable surface of the column at (x, y), from z + SURFACE_LIFT_YD down through the building's WMO
    /// surfaces to the first surface outside any WMO, reads indoors. A roof over a room or the arch over a doorway is
    /// such a point; open ground or an air point is not. The search ends \a maxBelowYd under the first surface.
    TC_GAME_API bool IndoorColumn(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float maxBelowYd = 100000.0f);
    /// The \a maxBelowYd of a flight's landing: a room farther than this under the floor is not the one the floor is the
    /// roof of (a tower's open top, whose hall lies at the tower's foot).
    inline constexpr float INDOOR_COLUMN_LANDING_YD = 40.0f;
    /// A model surface more than this over a place is a sky or a zone's canopy, not a roof: no flight reaches it (a flight
    /// line rises at most this much over its higher end).
    constexpr float SKY_MODEL_YD = 400.0f;
    /// The top-down surface at (x, y) for a place at height \a z: the terrain at any height, and the models up to
    /// SKY_MODEL_YD over z. INVALID_HEIGHT when there is none.
    TC_GAME_API float TopSurface(Map* map, PhaseShift const& phaseShift, float x, float y, float z);
    /// Keeps a walking bot's position on the surface it walks on, every bot update before any layer acts.
    /// A client reports the surface it stands on; a server spline's line can run under stair treads, and a point on a
    /// floor slab's underside under the floor, where the core finds no building (the position reads outdoors). A bot
    /// under a standable surface within SURFACE_LIFT_YD, not standing on a standable floor of its own, is put on that
    /// surface (Map::PlayerRelocation: the core's area/indoors data follows; no movement-interrupt flag is set). The
    /// running spline is left alone. Travel.surface.under reports the deepest such position per second.
    /// Travel.surface.walk reports, per second of a live ground spline, the samples, how many the core read
    /// outdoors, its area at the first sample and how many read another area: the core's cached reads at the stored
    /// (GroundSnapZ) position.
    TC_GAME_API void KeepOnSurface(Player* bot);
    /// A walking leg whose points follow the standable surface, the way a client's movement does. PathGenerator's
    /// corners are joined by straight lines that run under stair treads (Mortwake's Tower: about a third of the walking
    /// ticks were up to 1.46 yd under the stairs, where the core reads no building). Each segment is sampled every
    /// SURFACE_PATH_STEP_YD; where the standable surface (a surface within SURFACE_PATH_REACH_YD of the line, with
    /// headroom: not a slab's underside) leaves the line by more than SURFACE_PATH_OFF_YD, the sample is a point at the
    /// surface's z (with one half-step refinement), so the spline between the points stays on the treads. \a out is
    /// \a path itself when the surface follows the line everywhere; returns the number of points added.
    constexpr float SURFACE_PATH_STEP_YD = 1.0f;
    constexpr float SURFACE_PATH_OFF_YD = 0.1f;
    constexpr float SURFACE_PATH_REACH_YD = 2.0f;
    TC_GAME_API uint32 BuildSurfacePath(Map* map, PhaseShift const& phaseShift, Movement::PointsArray const& path, Movement::PointsArray& out);

    /// Cuts from a walked \a path what comes back to a point it was at (within PATH_SAME_YD): a navmesh path can run to and fro between two
    /// points before it goes on. The first and the last point stay. Returns the yards cut.
    constexpr float PATH_SAME_YD = 0.5f;
    TC_GAME_API float CutLoops(Movement::PointsArray& path);

    /// The z a bot's walking spline position is stored at, the way a client's collision puts its feet on the
    /// surface every frame. Unit::UpdateSplinePosition stores the straight-line point between two spline points as the
    /// bot's position, with no collision and no step-up, so on a stair it runs under or over the treads. The snapped z
    /// is the highest standable surface (HasHeadroom: not a slab's underside) at or under splineZ + GROUND_SNAP_REACH_YD
    /// and no lower than splineZ - SURFACE_PATH_REACH_YD: a riser is one jump up, and going down the lower tread is taken
    /// as soon as the xy passes the edge. The lift over the spline is bounded by the reach whatever the bot's own z, so
    /// successive updates cannot step it higher and higher. currentZ (the position before this update) only
    /// keeps a bot above that reach on the floor it already stands on: the first standable surface at or under currentZ
    /// (never above it by more than SURFACE_EPS_YD), down to the reach, until its xy leaves that floor. NaN when no
    /// standable surface is in range (the z is left alone).
    /// The tolerance covers Mortwake's Tower's highest risers (0.83-1.0 yd, which a client climbs) with 0.5 yd left
    /// under SURFACE_HEADROOM_YD, so the next turn of a spiral stair (more than the headroom above) is never taken.
    constexpr float GROUND_SNAP_TOLERANCE_YD = 0.5f;
    constexpr float GROUND_SNAP_REACH_YD = SURFACE_STEP_UP_YD + GROUND_SNAP_TOLERANCE_YD;
    static_assert(GROUND_SNAP_REACH_YD < SURFACE_HEADROOM_YD, "the ground snap must not reach the next floor");
    TC_GAME_API float GroundSnapZ(Map* map, PhaseShift const& phaseShift, float x, float y, float splineZ, float currentZ);

    /// GroundSnapZ / BuildSurfacePath pass a surface without headroom (`passed`) for the standable one under it
    /// (`under`). When the line runs nearer `passed` than `under` and `under` lies more than SURFACE_STEP_UP_YD below the
    /// line, the line is on `passed`'s floor and `under` is the ground beneath that floor (Shadowfang Keep: the keep's
    /// floor at 100.65 over the terrain at 98.0, the navmesh line at 99.88 between them): the bot would sink into the
    /// model, so the surface is not taken.
    inline bool SinksUnderPassedFloor(float passed, float under, float lineZ)
    {
        return !std::isnan(passed) && lineZ - under > SURFACE_STEP_UP_YD && std::fabs(passed - lineZ) < lineZ - under;
    }

    /// Chase/follow beyond the horizon: when `target` is more than STEER_HORIZON_YD (2D) away the bot steers to
    /// its current position through MoveTo and this returns true, so the caller skips its MoveChase/MoveFollow.
    /// Inside the horizon it returns false and the caller's chase/follow runs unchanged.
    TC_GAME_API bool SteerBeyondHorizon(Player* bot, Unit const* target, char const* caller);

    constexpr float UNDERWORLD_FLOOR_YD = 5.0f;         // a floor this close below the bot is a floor
    constexpr float UNDERWORLD_GROUND_ABOVE_YD = 10.0f; // the top-down ground this far above is "under"
    constexpr float UNDERWORLD_POLY_YD = 5.0f;          // a navmesh poly this close is on the mesh
    constexpr float UNDERWORLD_GROUND_POLY_YD = 3.0f;   // the ground target needs a poly this close
    constexpr float UNDERWORLD_SPOT_YD = 5.0f;          // blocked runs within this of one spot count together
    constexpr uint32 UNDERWORLD_BLOCKED_RUNS = 3;       // consecutive Travel.steer.blocked before the probe
    constexpr float UNDERWORLD_INSTANCE_POLY_YD = 100.0f; // An instance's widened nearest-floor search
    constexpr float UNDERWORLD_ABOVE_YD = 10.0f;        // The nearest poly this far below an off-mesh bot is "above"
    constexpr float UNDERWORLD_BELOW_YD = 3.0f;         // The closest poly this far above an off-mesh bot on a floor is "below"

    /// The nearest navmesh poly to (x, y, z): the first growing horizontal box in `boxes` (vertical extent
    /// `vert`) with one. `Dist` is the 3D distance to its closest point.
    struct PolyHit
    {
        bool Found = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Dist = -1.0f;
        float Box = 0.0f;
    };
    TC_GAME_API PolyHit NearestPoly(dtNavMeshQuery const* query, float x, float y, float z, std::initializer_list<float> boxes, float vert);

    /// The floor under a position whose feet are on a surface it cannot stand on - the surface at its feet
    /// (within UNSTOOD_FEET_YD under z) has geometry within SURFACE_HEADROOM_YD over it (the underside of a floor slab, the
    /// inside of a model) - when the next surface down, within \a maxDrop of z, is standable (HasHeadroom) and nothing else
    /// lies between. NaN when the feet's surface is standable, or no standable floor is in reach.
    constexpr float UNSTOOD_FEET_YD = 0.3f;
    TC_GAME_API float UnstoodDropFloor(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float maxDrop);
    /// The navmesh's own height at (x, y) near \a z: the closest point of the nearest polygon within \a box
    /// (2D) x \a vert, when that point lies within \a vert of z (Detour's search box admits a polygon by its bounds, whose
    /// closest point can lie further off: the polygon under a model surface 4.7 yd below the bot). NaN when none.
    TC_GAME_API float NavFloorZ(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float box, float vert);
    // Whether a navmesh liquid polygon (NAV_WATER or NAV_MAGMA_SLIME: the mmaps generator lays them on a liquid's surface)
    // lies under (x, y) within `vert` of z.
    TC_GAME_API bool LiquidPolyAt(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float vert);

    /// The straight walk along the navmesh surface from (ax, ay, az) toward (x, y) - Detour's raycast from the
    /// polygon under the start (within MESH_RAY_START_2D_YD in 2D and MESH_RAY_START_Z_YD in z), the formation clip
    /// mod-playerbots makes with `Map::CheckCollisionAndGetValidCoords`. False when no polygon lies under the start.
    /// \a hit says the ray met the mesh's edge (a hole, a wall) before (x, y); (x, y, z) then receive the reached point
    /// pulled back \a pullBack yards toward the start, and in every case z is the height of the polygon the ray ends on.
    constexpr float MESH_RAY_START_2D_YD = 1.5f;
    constexpr float MESH_RAY_START_Z_YD = 3.0f;
    TC_GAME_API bool MeshRay(Map* map, PhaseShift const& phaseShift, float ax, float ay, float az, float& x, float& y, float& z,
        bool& hit, float pullBack = 0.3f);

    /// Line of sight between a unit whose eye is at (\a x, \a y, \a ez) and \a unit, in both directions (a model's
    /// back faces can hide a ray one way only); M2s ignored as spells do (Spell::CheckCast). The far end is the point
    /// the core's spell line of sight aims at (`WorldObject::IsWithinLOSInMap`): a player's position at eye height, and
    /// for any other unit its hit-sphere point toward the eye (`WorldObject::GetHitSpherePointFor`). The follow stop
    /// test, the spot pickers and the dungeon run's gather hold all ask this one test.
    TC_GAME_API bool EyesMeetAt(Map const* map, PhaseShift const& phase, float x, float y, float ez, float ux, float uy, float uz);
    constexpr float EYE_FEET_YD = 0.1f;      // the ceiling probe starts this far over the feet
    constexpr float EYE_CEILING_YD = 0.1f;   // an eye under a low ceiling sits this far under it
    /// The eye z of a unit with eye height \a height standing at (x, y, z), for EyesMeetAt: z + height, or, where a
    /// model surface (M2s ignored) is lower than that over the feet - a rock overhang over a slope, a unit scaled up by an
    /// aura - EYE_CEILING_YD under that surface (never under z + EYE_FEET_YD), so the eye is never inside geometry. The
    /// feet are the floor the unit stands on: the map's or a gameobject's top surface within SURFACE_STEP_UP_YD over z (a
    /// unit sunk into a gameobject floor's top face), else z, and over any surface the upward probe meets within that step;
    /// the eye height and the probe are measured from it.
    TC_GAME_API float EyeZ(Map const* map, PhaseShift const& phase, float x, float y, float z, float height);
    TC_GAME_API bool EyesMeet(Map const* map, PhaseShift const& phase, float x, float y, float ez, Unit const* unit);
    /// EyesMeet from \a viewer's own eye (EyeZ at its position with its collision height) to \a unit.
    TC_GAME_API bool UnitsEyesMeet(Unit const* viewer, Unit const* unit);

    /// The navmesh query for (x, y) on `map` (the phase's terrain map); null when the mmaps are not loaded.
    TC_GAME_API dtNavMeshQuery const* NavQuery(Map* map, PhaseShift const& phaseShift, float x, float y, uint32* meshMapId = nullptr);

    struct UnderworldProbe
    {
        bool Checked = false;       // the tests ran (terrain and a navmesh query)
        bool Under = false;         // all tests hold
        bool Above = false;         // Off the navmesh, the nearest poly more than UNDERWORLD_ABOVE_YD below
        bool Below = false;         // Off the navmesh on a floor, the closest poly more than UNDERWORLD_BELOW_YD above (travel trigger only)
        char const* Skip = "";      // why not checked: dead, flying, swimming, transport, not_in_world, no_navmesh, no_map
        float FloorBelow = -200000.0f;  // Map::GetHeight from z + 2 (vmap), INVALID_HEIGHT when none
        float GroundZ = -200000.0f;     // the top-down ground at (x, y) (terrain + vmap from MAX_HEIGHT)
        float NearPolyDist = -1.0f;     // nearest poly within UNDERWORLD_POLY_YD, -1 none
        PolyHit Nearest;                // nearest poly, growing box 3/10/25/50 yd (50 yd vertical)
        PolyHit Closest;                // The closest poly in 3D over the same boxes (the smallest distance, not the first box's hit)
    };

    /// The detector for an online bot.
    TC_GAME_API UnderworldProbe ProbeUnderworld(Player* bot);
    /// The detector for a saved position (an offline character): the map's terrain, grids and navmesh tile
    /// loaded on demand; a map with no instance-0 Map object is reported as `no_map` (not checked).
    TC_GAME_API UnderworldProbe ProbeUnderworldAt(uint32 mapId, float x, float y, float z);
    /// Moves an under-the-world bot out (ground / graveyard / homebind), or a bot stranded above or below the navmesh onto
    /// its nearest poly (graveyard / homebind when none), and emits Travel.underworld.recovered.
    TC_GAME_API bool RecoverUnderworld(Player* bot, char const* trigger, UnderworldProbe const& probe);
    /// The spot a bot the walk cannot get out of is put on, on its own map first: the nearest graveyard for its team
    /// (TrinityCore's own choice) when on the bot's map, else its homebind when on the bot's map, else the nearest
    /// flight master of its team on the map; with none of them, the graveyard (another map), else the homebind.
    /// \a method receives "graveyard", "homebind" or "flight_master". Shared by RecoverUnderworld and the travel
    /// executor's island recovery.
    TC_GAME_API WorldLocation SafeSpot(Player* bot, char const*& method);
    /// Teleports the bot to \a to (a near teleport on its own map) and, when it took, drops the steering state (target,
    /// leg, blocked back-off) so the walk re-plans from the new position.
    TC_GAME_API bool TeleportToSafeSpot(Player* bot, WorldLocation const& to);
    /// ProbeUnderworld + RecoverUnderworld when it says under the world or above the navmesh, or (the `travel` trigger
    /// only) below the navmesh.
    TC_GAME_API bool CheckUnderworld(Player* bot, char const* trigger);
    /// The PathGenerator result (PathType) of the last leg MoveTo issued for \a guid, when that leg's point
    /// lies within 3 yd (2D) of (x, y) - the end of the bot's running point spline. False when it was not MoveTo's leg.
    TC_GAME_API bool LegPathResult(ObjectGuid const& guid, float x, float y, uint32& pathType);
    /// The navmesh path a steered walk of \a bot to (x, y, z) follows, from the bot, in \a out: in an instance, when the
    /// production path is INCOMPLETE (its corridor capped at MAX_PATH_LENGTH or its search out of nodes), the wider search's
    /// way the far legs walk (the bot's kept way while it leads to the target, else the same search); else the production
    /// path. False when neither has two points.
    TC_GAME_API bool WalkedPath(Player* bot, float x, float y, float z, Movement::PointsArray& out);
}

#endif
