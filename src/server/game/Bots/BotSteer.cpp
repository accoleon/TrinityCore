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

#include "BotNavLinks.h"
#include "BotFloorRules.h"
#include "BotSteer.h"
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotTravelMgr.h"
#include "BotWalkValidator.h"
#include "DetourCommon.h"
#include "DetourNavMeshQuery.h"
#include "GameObject.h"
#include "GenericMovementGenerator.h"
#include "GridDefines.h"
#include "Log.h"
#include "MMapManager.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "TerrainMgr.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementDefines.h"
#include "MovementGenerator.h"
#include "PathGenerator.h"
#include "PathSearchRules.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "VehicleDefines.h"
#include "DB2Stores.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <atomic>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace
{
    // Per-bot steering state: the caller's target, the current leg point and its bearing offset.
    struct SteerState
    {
        bool Has = false;
        float DstX = 0.0f, DstY = 0.0f, DstZ = 0.0f;
        bool OnDeck = false;            // Dst* is a transport-local offset (a walk on a transport's deck)
        bool LegIsFar = false;          // the current point is a horizon leg, not the target
        float LegX = 0.0f, LegY = 0.0f, LegZ = 0.0f;
        int32 TurnDeg = 0;
        uint32 Legs = 0;                // legs issued toward this target
        char const* DstShortcut = nullptr; // computed once per target (events only)
        uint32 BlockedUntilMs = 0;      // no new bearing search before this
        bool Falling = false;           // a fall to the ground was launched and has not landed
        uint32 LegPathType = 0;         // the PathGenerator result of the issued leg
        uint32 LegIssuedMs = 0;         // getMSTime() the current leg was issued
        bool AirLeg = false;            // the current leg is an air spline (EFFECT_MOTION_TYPE), not a MovePoint
        bool AirLand = false;           // its end lies on the ground or the water surface: the landing clears FLYING
        float AirEndX = 0.0f, AirEndY = 0.0f, AirEndZ = 0.0f;   // the air spline's last point
        bool CapHas = false;            // CappedWayReaches's last answer for this target: whether the search reached it,
        bool CapReached = false;        // from where, when, and the search's node count
        float CapX = 0.0f, CapY = 0.0f, CapZ = 0.0f;
        uint32 CapMs = 0;
        int32 CapSearched = 0;
        bool WideHas = false;           // WideWay's last search for this target: from where, when, its node
        float WideX = 0.0f, WideY = 0.0f, WideZ = 0.0f;  // count, and its straight path when it reached the target's
        uint32 WideMs = 0;              // floor (empty when it did not)
        int32 WideSearched = 0;
        bool WideClosed = false;        // that search covered the bot's whole navmesh island without reaching the target
        Movement::PointsArray WidePath;
        bool WideActive = false;        // a leg on that way was issued for this target
        bool LegWatch = false;          // the current leg is a launched surface/path spline or its MovePoint
        float LegFromX = 0.0f, LegFromY = 0.0f, LegFromZ = 0.0f;  // fallback, judged by whether it moved the bot from here
        uint32 DeadLegs = 0;            // consecutive watched legs that ended with the bot where they were launched
        uint32 AvoidMapId = 0;          // the navmesh polygons where the walk validator refused this target's navmesh
        std::vector<uint64> AvoidPolys; // path (AvoidWay), searched round on the next path to it
    };

    std::mutex StateLock;
    // An air leg that ends on the ground or the water surface, by bot: its end point. NoteAirLanding clears
    // MOVEMENTFLAG_FLYING once the spline finalized there. PendingAirLandings mirrors its size (no lock while 0).
    std::unordered_map<ObjectGuid, G3D::Vector3> AirLandings;   // under StateLock
    std::atomic<size_t> PendingAirLandings{ 0 };
    std::unordered_map<ObjectGuid, SteerState> States;

    // The throttle is per bot (BlockedEmits), so these rows are one per BLOCKED_EMIT_MS whatever the callers.
    // Consecutive Travel.steer.blocked (at the event cadence, BLOCKED_EMIT_MS) within UNDERWORLD_SPOT_YD of one
    // spot, whatever the target: the travel trigger of the under-the-world probe. Reset by a leg or a move.
    struct BlockedRun
    {
        uint32 MapId = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 Count = 0;
    };
    std::unordered_map<ObjectGuid, BlockedRun> BlockedRuns;  // under StateLock

    // The Travel.steer.blocked throttle is per bot, not per target: two callers alternating targets on one
    // bot each reset a per-target SteerState and so each passed a per-target throttle every tick. Not erased when a leg
    // is issued (a leg/blocked alternation stays throttled); erased by Forget and the teleport reset. Under StateLock.
    std::unordered_map<ObjectGuid, uint32> BlockedEmits;
    std::unordered_set<ObjectGuid> InFlightHeld;              // bots whose current taxi ride already logged its hold row, under StateLock

    constexpr int32 TURNS_DEG[] = { 0, 30, -30, 60, -60 };
    constexpr uint32 BLOCKED_RETRY_MS = 1000;
    constexpr uint32 BLOCKED_EMIT_MS = 10000;

    // True (and stamps now) when this bot's last Travel.steer.blocked is BLOCKED_EMIT_MS or more old. Takes
    // StateLock: never call it while holding it.
    bool BlockedEmitDue(ObjectGuid guid, uint32 now)
    {
        std::lock_guard<std::mutex> lock(StateLock);
        uint32& stamp = BlockedEmits[guid];
        if (stamp && getMSTimeDiff(stamp, now) < BLOCKED_EMIT_MS)
            return false;
        stamp = now ? now : 1;
        return true;
    }
    constexpr float FALL_MIN_YD = 10.0f;        // hovering this far above the ground falls first
    constexpr float FALL_OFFMESH_MIN_YD = 2.0f; // hovering this far above the ground and off the navmesh falls too
    constexpr float FALL_PROBE_LIFT_YD = 2.0f;  // the fall probe starts this far above the bot
    constexpr float WATER_HOVER_YD = 0.5f;      // over water with no ground above the liquid, a bot this far above the surface falls to it
    // A hover over a crack between two collision surfaces is no hover: the floor of The Venomous Abyss's venom hall
    // reads no surface along a line a few tenths of a yard wide where two floor models meet (y 666.3), and a player's
    // body spans it. A bot whose probe finds no floor stands on one when a point FALL_SEAM_YD away in any of eight
    // bearings reads a floor within FALL_SEAM_DROP_YD of its feet.
    constexpr float FALL_SEAM_YD = 0.6f;
    constexpr float FALL_SEAM_DROP_YD = 1.5f;
    // Over a liquid only a floor above its surface (\a liquidZ) counts.
    bool OnFloorSeam(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float liquidZ = INVALID_HEIGHT)
    {
        return PathSearchRules::StandsOverCrack(x, y, z, FALL_SEAM_YD, FALL_SEAM_DROP_YD, std::max(liquidZ, INVALID_HEIGHT), [&](float px, float py)
        {
            return map->GetHeight(phaseShift, px, py, z + FALL_PROBE_LIFT_YD, true, FALL_PROBE_LIFT_YD + FALL_SEAM_DROP_YD);
        });
    }
    // A bot that would fall (hover / off_mesh) with a standable, meshed surface within FALL_LIFT_REACH_YD above
    // its feet is under that surface, not over the ground the probe found: a walking spline's line ran under a bridge deck
    // and the bot stopped mid-spline. It is put on the surface instead. The surface needs headroom (HasHeadroom: not a
    // slab's underside) and a navmesh polygon within FALL_LIFT_MESH_YD of it at the bot's (x, y) (FALL_LIFT_MESH_BOX_YD
    // box): the navmesh lies up to ~1.8 yd under the Den of Nalorakk bridge deck's collision (LiftSnappedPathPoints).
    constexpr float FALL_LIFT_REACH_YD = 4.5f;
    constexpr float FALL_LIFT_MESH_YD = 2.5f;
    constexpr float FALL_LIFT_MESH_BOX_YD = 1.5f;
    // A bot whose feet are on a surface without headroom (UnstoodDropFloor) falls to the standable floor under
    // it when the nearest polygon (UNSTOOD_POLY_BOX_YD box) lies more than UNSTOOD_OFF_MESH_YD under it (the walk validator's
    // line tolerance: it is not on the navmesh), that floor is within UNSTOOD_LAND_MESH_YD of the polygon and the drop is
    // at most UNSTOOD_DROP_MAX_YD (a player's fall takes damage from 14.57 yd, Player::HandleFall).
    constexpr float UNSTOOD_POLY_BOX_YD = 1.5f;
    constexpr float UNSTOOD_OFF_MESH_YD = 2.5f;
    constexpr float UNSTOOD_LAND_MESH_YD = 2.0f;
    constexpr float UNSTOOD_DROP_MAX_YD = 12.0f;
    constexpr float FAR_PATH_GAIN_YD = 2.0f;    // a partial navmesh path a far leg walks ends this much closer (EndGap3D)
    // A far leg's navmesh path cut at the polygon cap (MAX_PATH_LENGTH) whose end lies no nearer the target is walked when
    // the navmesh connects the bot to the target (CappedWayReaches): its search budget, and how long and how near the
    // bot's spot one answer is kept for the same target.
    constexpr uint32 CAPPED_WAY_SEARCH_NODES = 8192;
    constexpr uint32 CAPPED_WAY_SEARCH_POLYS = 2048;
    constexpr uint32 CAPPED_WAY_KEEP_MS = 10000;
    constexpr float CAPPED_WAY_KEEP_YD = 5.0f;
    constexpr float WIDE_KEEP_TARGET_YD = 10.0f;   // a target moved this little keeps the wide way
    // A navmesh path the walk validator refuses (a terrain lip steeper than a player climbs, which the mesh's climb filter
    // joined to the floors on both sides) is searched again paying PathDoorFilter::AVOID_COST for the polygon at the
    // refusal; a refusal of that way adds its polygon too, up to AVOID_ROUNDS searches per call and AVOID_MAX_POLYS
    // polygons per target.
    constexpr uint32 AVOID_ROUNDS = 3;
    constexpr size_t AVOID_MAX_POLYS = 8;
    // A wider search that runs out of CAPPED_WAY_SEARCH_NODES is asked once more with the island test's budget: the way
    // from the Quaking Cavern (area 14099) at (3244.3, -1394.7, 78.1), west of Wingrest Embassy, to the Restless Wetlands
    // at (3105, -1813, 18) is 235 polygons and 1369 yd back east and round by the coast, found after 9444 nodes, while
    // the production query's corridor ends in the cavern.
    constexpr uint32 WIDE_WAY_LONG_NODES = 65535;
    constexpr uint32 WIDE_WAY_LONG_POLYS = 8192;
    constexpr float WALKABLE_GRADE = 2.75f;     // tan 70 deg, the steepest slope the mmaps generator keeps walkable
    // A direct leg whose path PathGenerator cut at its point limit (PATHFIND_SHORT: a detour far longer than the target's
    // distance - the stairs and floors of Greymane Manor around Queen Mia 36606) is planned again from where the bot
    // stands this often: a few yards on, the same target can plan as the short partial path it is.
    constexpr uint32 SHORT_LEG_REPLAN_MS = 2000;

    // MoveSplineInitArgs::_checkPathLengths refuses a spline with a segment under 0.1 yd among path[1..]
    // (MoveSplineInit::Launch returns 0, the generator is dropped). A launched path keeps no segment under this.
    constexpr float SPLINE_MIN_SEGMENT_YD = 0.15f;
    // A watched leg that ended with the bot within this of where it was launched did not run (its end lies farther).
    constexpr float DEAD_LEG_YD = 0.1f;

    // Drops the points of \a pts within SPLINE_MIN_SEGMENT_YD of the last point kept (the first and the last point stay:
    // a last point too close to the one before it replaces that one). Returns the number of points dropped.
    uint32 DropShortSegments(Movement::PointsArray& pts)
    {
        if (pts.size() <= 2)
            return 0;
        size_t const before = pts.size();
        Movement::PointsArray out;
        out.reserve(before);
        out.push_back(pts.front());
        for (size_t i = 1; i < before; ++i)
        {
            if ((pts[i] - out.back()).length() >= SPLINE_MIN_SEGMENT_YD)
                out.push_back(pts[i]);
            else if (i + 1 == before)
            {
                if (out.size() >= 2)
                    out.back() = pts[i];
                else
                    out.push_back(pts[i]);
            }
        }
        while (out.size() > 2 && (out.back() - out[out.size() - 2]).length() < SPLINE_MIN_SEGMENT_YD)
            out.erase(out.end() - 2);
        pts = std::move(out);
        return uint32(before - pts.size());
    }

    char const* ShortcutCause(PathGenerator const& path)
    {
        return (path.GetPathType() & PATHFIND_NOT_USING_PATH) ? path.GetShortcutCause() : "none";
    }

    // A straight line from the bot to a point off its corridor. When the corridor is the start polygon
    // alone and the smoother gives one point, PathGenerator::BuildPointPath appends the raw request as the second
    // point: an INCOMPLETE two-point line with no FARFROMPOLY flag (the request lies within 7 yd of a polygon, a
    // rooftop over the street the bot stands on). A navmesh path steps at most SMOOTH_PATH_STEP_SIZE along its
    // corridor, so a two-point INCOMPLETE path longer than that which ends on the request itself is that line: a
    // spline through the air or the walls, never a walk.
    bool StraightTail(PathGenerator const& path)
    {
        PathType const type = path.GetPathType();
        if ((type & (PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH)) || !(type & PATHFIND_INCOMPLETE))
            return false;
        Movement::PointsArray const& pts = path.GetPath();
        if (pts.size() != 2)
            return false;
        G3D::Vector3 const& a = pts.front();
        G3D::Vector3 const& b = pts.back();
        G3D::Vector3 const& req = path.GetEndPosition();
        return std::hypot(b.x - a.x, b.y - a.y) > SMOOTH_PATH_STEP_SIZE && std::hypot(b.x - req.x, b.y - req.y) <= 0.5f;
    }

    // A path the bot may walk: a navmesh path. TrinityCore's straight line (NOT_USING_PATH, cause "none") is
    // what PathGenerator::BuildPolyPath builds for a unit that CanFly() when the start or end is more than 7 yd
    // from a polygon: a two-point line from the bot to the raw target (path_type 81). A spline has no collision
    // and nothing checks that line against the terrain, so it is accepted only for a bot in water that is not
    // flying. A flying bot never reaches here: MoveTo's air branch steers it on an air leg checked for line of
    // sight and ground clearance. A straight line caused by missing navmesh data (no_navmesh,
    // ignore_pathfinding, start_tile, dest_tile) or NOPATH never drives a walk.
    bool Walkable(Player const* bot, PathGenerator const& path)
    {
        PathType const type = path.GetPathType();
        if (type & PATHFIND_NOPATH)
            return false;
        if (type & PATHFIND_NOT_USING_PATH)
        {
            char const* cause = path.GetShortcutCause();
            if (!cause || std::string_view(cause) != "none")
                return false;
            if (bot->IsFlying())
                return false;
            // In water, or on a swimmable surface (liquid status WATER_WALK) with the end point under water: the
            // navmesh holds the surface polygon only, so a dive to an underwater target is the swim shortcut.
            G3D::Vector3 const& end = path.GetEndPosition();
            bool const endUnderWater = bot->GetMap()->IsUnderWater(bot->GetPhaseShift(), end.x, end.y, end.z);
            if (!bot->IsInWater() && !(endUnderWater && BotWalkValidator::OnSwimmableSurface(bot)))
                return false;
            // A swimmer goes straight down: a leg that ends under water has no ground grade. One that ends on land or at
            // the surface is judged by the grade check below.
            if (endUnderWater)
                return true;
            // From the navmesh to a dry end off it, the straight line is the flight shortcut of a bot that can fly, not a
            // swim: a bot wading at the top of a cliff walks off it.
            if (!(type & PATHFIND_FARFROMPOLY_START) && (type & PATHFIND_FARFROMPOLY_END)
                && bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), end.x, end.y, end.z, {}, nullptr,
                    bot->GetCollisionHeight()) == LIQUID_MAP_NO_WATER)
                return false;
        }
        if (type == PATHFIND_NORMAL)
            return true;
        if (StraightTail(path))
            return false;

        // Past StraightTail, an INCOMPLETE path does not end in a straight non-navmesh tail: MovePoint's
        // forceDestination=false clamps an off-mesh end to closestPointOnPoly and Detour clamps a partial path to its
        // last polygon. The grade check below refuses a final segment steeper than a walkable slope (a guide point on a deck
        // under the bot's) and accepts a shallower one.
        Movement::PointsArray const& pts = path.GetPath();
        if (pts.size() < 2)
            return true;
        G3D::Vector3 const& a = pts[pts.size() - 2];
        G3D::Vector3 const& b = pts.back();
        return std::fabs(b.z - a.z) <= std::hypot(b.x - a.x, b.y - a.y) * WALKABLE_GRADE + FALL_PROBE_LIFT_YD;
    }

    // The walk validator's verdicts on the candidate legs of one MoveTo call.
    struct WalkTally
    {
        uint32 Judged = 0;
        uint32 Rejected = 0;            // refusals (would-be refusals in log mode)
        uint64 Ns = 0;                  // summed validator time
        BotWalkValidator::Result Last;  // the verdict on the last judged candidate
        bool LastRan = false;
        uint32 RayRejected = 0;         // refusals by a ray (knee_hit, head_hit, step_up)
        bool AllowEscape = false;       // this call may launch a ray-refused candidate (WALK_ESCAPE_CALLS)
        bool Escaped = false;           // the issued leg is such a candidate
        bool FirstRayRefused = false;   // the call's first judged candidate (the preferred bearing) was ray-refused
        bool Hover = false;             // a candidate was not judged: the bot stands over the collision ground
    };

    // A bot whose way out the rays refuse (a pocket the navmesh entered under a 1.5 yd overhang or over a fence
    // higher than a jump) would stand or circle there forever. After WALK_ESCAPE_CALLS calls within
    // WALK_ESCAPE_SPOT_YD of one spot whose preferred candidate (the direct leg or the target's bearing) the rays
    // refused, that candidate launches (Travel.steer.walk_escape), and a refusal again within WALK_ESCAPE_SPOT_YD of the
    // escape's spot launches at once. A leg the ground or line checks refuse
    // (below/above ground, fall, no ground, too steep) never launches.
    struct WalkEscapeRun
    {
        uint32 MapId = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 Calls = 0;
    };
    std::unordered_map<ObjectGuid, WalkEscapeRun> WalkEscapeRuns;   // under StateLock
    constexpr uint32 WALK_ESCAPE_CALLS = 5;
    constexpr float WALK_ESCAPE_SPOT_YD = 10.0f;

    bool IsRayReason(BotWalkValidator::Reason why)
    {
        return why == BotWalkValidator::Reason::KneeHit || why == BotWalkValidator::Reason::HeadHit
            || why == BotWalkValidator::Reason::StepUp;
    }

    // A walk escape launches its candidate past the ray refusal, and the walk validator stops at that first
    // refusal: nothing judged the rest of the path. An INCOMPLETE path whose end polygon is another floor's (the roof of
    // Lion's Rest's hall over the street, 53 yd above it) ends in a straight segment from the start polygon's last corner
    // up to that floor; Walkable's grade check takes a last segment up to WALKABLE_GRADE (70 degrees), so from 19 yd away
    // that line passed, and the escaped leg (its surface line refused, MovePoint to the target) carried a walking bot up
    // through the air to the target. An escape launches only a path whose every segment climbs or drops no steeper than
    // the client's walkable slope (tan 50 degrees) plus a step-up.
    constexpr float ESCAPE_GRADE = 1.1917536f;  // tan 50 deg, the client's steepest walkable facet (BotWalkValidator)
    constexpr float ESCAPE_STEP_YD = 1.0f;      // a player's step-up
    bool EscapeClimbOk(Movement::PointsArray const& pts)
    {
        for (size_t i = 1; i < pts.size(); ++i)
            if (std::fabs(pts[i].z - pts[i - 1].z) > std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y) * ESCAPE_GRADE + ESCAPE_STEP_YD)
                return false;
        return true;
    }

    // Per-bot walk_reject event throttle (under StateLock).
    std::unordered_map<ObjectGuid, uint32> WalkRejectEmitMs;
    constexpr uint32 WALK_REJECT_EMIT_MS = 1000;

    // A candidate leg the bot may walk by the client's ground rules (BotWalkValidator), on top of Walkable(). A
    // refused leg is a blocked bearing: the caller tries the next candidate. In log mode the verdict is
    // reported and the leg is kept. Flying, swimming, transport and vehicle legs are not judged.
    // `pts` is the walk judged: a PathGenerator path, or the prefix of one a far leg walks.
    bool WalkOk(Player* bot, Movement::PointsArray const& pts, uint32 pathType, char const* caller, char const* candidate, WalkTally& tally, std::string* tries)
    {
        BotWalkValidator::Mode const mode = BotWalkValidator::CurrentMode();
        if (mode == BotWalkValidator::Mode::Off || !BotWalkValidator::AppliesTo(bot))
            return true;
        BotWalkValidator::Result const r = BotWalkValidator::Validate(bot, pts);
        tally.LastRan = r.Validated;
        tally.Hover = tally.Hover || r.StartHover;
        if (!r.Validated)
            return true;
        ++tally.Judged;
        tally.Ns += r.Ns;
        tally.Last = r;
        if (r.Ok())
            return true;
        ++tally.Rejected;
        bool const ray = IsRayReason(r.Why);
        if (ray)
        {
            ++tally.RayRejected;
            if (tally.Judged == 1)
                tally.FirstRayRefused = true;
        }
        bool const escape = ray && tally.Judged == 1 && tally.AllowEscape && !tally.Escaped && EscapeClimbOk(pts);
        bool const enforce = mode == BotWalkValidator::Mode::Enforce && !escape;
        if (tries)
            *tries += Trinity::StringFormat(" walk:{}:{}@{}", candidate, BotWalkValidator::ReasonName(r.Why), r.Segment);

        if (sBotEventLog->Enabled())
        {
            uint32 const now = getMSTime();
            bool emit = false;
            {
                std::lock_guard<std::mutex> lock(StateLock);
                uint32& last = WalkRejectEmitMs[bot->GetGUID()];
                if (!last || getMSTimeDiff(last, now) >= WALK_REJECT_EMIT_MS)
                {
                    last = now ? now : 1;
                    emit = true;
                }
            }
            if (emit)
            {
                G3D::Vector3 const& end = pts.back();
                BotEvent("Travel", "steer", "walk_reject").Bot(bot).Str("caller", caller).Str("candidate", candidate)
                    .Str("reason", BotWalkValidator::ReasonName(r.Why)).Bool("enforced", enforce)
                    .UInt("segment", r.Segment).UInt("points", uint32(pts.size()))
                    .UInt("path_type", pathType).Real("path_len", BotSteer::PathLength(pts))
                    .Real("end_x", end.x).Real("end_y", end.y).Real("end_z", end.z)
                    .Real("at_x", r.X).Real("at_y", r.Y).Real("ground_z", r.GroundZ).Real("line_z", r.LineZ).Real("detail", r.Detail)
                    .Real("hit_x", r.HitX).Real("hit_y", r.HitY).Real("hit_z", r.HitZ).Bool("hit_go", r.HitGo)
                    .Real("seg_ax", r.SegAX).Real("seg_ay", r.SegAY).Real("seg_az", r.SegAZ)
                    .Real("seg_bx", r.SegBX).Real("seg_by", r.SegBY).Real("seg_bz", r.SegBZ)
                    .UInt("steps", r.Steps).UInt("probes", r.Probes).UInt("rays", r.Rays)
                    .Bool("escape_armed", tally.AllowEscape).Bool("escape_climb_ok", ray && EscapeClimbOk(pts))
                    .Real("walk_us", double(r.Ns) / 1000.0).Emit();
            }
        }
        if (escape && mode == BotWalkValidator::Mode::Enforce)
        {
            tally.Escaped = true;
            if (sBotEventLog->Enabled())
                BotEvent("Travel", "steer", "walk_escape").Bot(bot).Str("caller", caller).Str("candidate", candidate)
                    .Str("reason", BotWalkValidator::ReasonName(r.Why)).UInt("segment", r.Segment)
                    .Real("at_x", r.X).Real("at_y", r.Y).Real("hit_z", r.HitZ).Real("ground_z", r.GroundZ).Emit();
        }
        return !enforce;
    }

    bool WalkOk(Player* bot, PathGenerator const& path, char const* caller, char const* candidate, WalkTally& tally, std::string* tries)
    {
        return WalkOk(bot, path.GetPath(), uint32(path.GetPathType()), caller, candidate, tally, tries);
    }
}

namespace
{
    // The open-world crossing of an authored traversal link (`characters.bot_nav_link`, verified = 1, the
    // rows the dungeon crossing reads). A navmesh can split one walkable floor into islands at a one-voxel
    // seam (the Forsaken ships' raised deck and the stair to their main deck and hold, map 654): PathGenerator then
    // answers INCOMPLETE toward every point past it and the walk validator refuses the straight tail off the rail.
    // A link's mouths are two on-mesh points either side of such a seam; the bot walks the mesh to the near mouth,
    // then crosses to the far one along a straight line the walk validator accepts.
    // A mouth this close (3D) to the bot is a candidate. a mouth serves its whole island - the walk to it is a
    // NORMAL navmesh path (PlanNavLink) - and the Stormwind flight master's platform reaches its stair foot link only
    // 50-78 yd from the platform's floor (Dungar Longdrink 352 stands 51 yd from it, the street below 47 yd from the far
    // mouth), past the earlier 40 yd.
    constexpr float NAV_LINK_CONSIDER_YD = 80.0f;
    // A one-way link's near mouth this close (3D) is also a candidate when its far mouth lies this close to the target:
    // a teleport pad on a tower's top floor serves a room below that nothing else reaches, and the pad stands farther
    // than NAV_LINK_CONSIDER_YD from the streets round the tower. The far side's path must still reach the target.
    // A `walk` link's near mouth this close is a candidate too, only as the complete way to the target or the way off a
    // closed island (NavLinkMouth::Far): the bot can stand at the far corner of the island the mouth serves.
    constexpr float NAV_LINK_FAR_CONSIDER_YD = 160.0f;
    constexpr float NAV_LINK_FLOOR_YD = 3.0f;       // a target this far above/below the bot is on another floor
    constexpr float NAV_LINK_GAIN_YD = 2.0f;        // the far side's path must end this much closer to the target
    constexpr uint32 NAV_LINK_COOLDOWN_MS = 10000;  // a crossed link is not crossed back within this
    // A `teleport` link's mouth A is a walk-on teleport pad (a static areatrigger spawn whose action teleports),
    // mouth B where it puts the bot. The approach stops this far short of the pad, outside its shape, so the
    // hop's own walk onto the pad is what steps on it.
    constexpr float NAV_LINK_PAD_STOP_YD = 4.5f;

    // One-way links: a drop, and a teleport pad.
    bool OneWayNavLink(BotNavLinks::Link const& link)
    {
        return link.Kind == "drop" || link.Kind == "teleport";
    }

    // A link as the bot crosses it: from the near mouth to the far one.
    struct NavLinkMouth
    {
        BotNavLinks::Link const* Link;
        float Nx, Ny, Nz, Fx, Fy, Fz;
        bool Far;                       // a `walk` link's near mouth past NAV_LINK_CONSIDER_YD
    };

    // The crossings of the open-world \a links the bot may take toward (x, y, z): a near mouth within reach of the bot, from
    // either side of a two-way link, from A only of a one-way one.
    std::vector<NavLinkMouth> NavLinkMouths(Player const* bot, BotNavLinks::Links const& links, float x, float y, float z)
    {
        std::vector<NavLinkMouth> mouths;
        for (BotNavLinks::Link const& link : links)
        {
            if (link.Kind != "walk" && link.Kind != "drop" && link.Kind != "teleport")
                continue;
            float const nearYd = bot->GetExactDist(link.Ax, link.Ay, link.Az);
            bool const oneWay = OneWayNavLink(link);
            if (nearYd <= NAV_LINK_CONSIDER_YD || (nearYd <= NAV_LINK_FAR_CONSIDER_YD
                && (!oneWay || G3D::Vector3(link.Bx - x, link.By - y, link.Bz - z).length() <= NAV_LINK_FAR_CONSIDER_YD)))
                mouths.push_back({ &link, link.Ax, link.Ay, link.Az, link.Bx, link.By, link.Bz, !oneWay && nearYd > NAV_LINK_CONSIDER_YD });
            if (float const backYd = bot->GetExactDist(link.Bx, link.By, link.Bz); link.Bidirectional && !oneWay && backYd <= NAV_LINK_FAR_CONSIDER_YD)
                mouths.push_back({ &link, link.Bx, link.By, link.Bz, link.Ax, link.Ay, link.Az, backYd > NAV_LINK_CONSIDER_YD });
        }
        return mouths;
    }

    // The point stopYd (along the path) before a path's end; its start when the path is shorter.
    G3D::Vector3 PathPointShortOfEnd(Movement::PointsArray const& pts, float stopYd)
    {
        if (pts.empty())
            return G3D::Vector3();
        float left = stopYd;
        for (size_t i = pts.size() - 1; i > 0; --i)
        {
            float const seg = (pts[i] - pts[i - 1]).length();
            if (seg >= left && seg > 0.0f)
                return pts[i] + (pts[i - 1] - pts[i]) * (left / seg);
            left -= seg;
        }
        return pts.front();
    }

    struct NavLinkCrossed
    {
        uint32 LinkId = 0;
        uint32 UntilMs = 0;
    };
    std::unordered_map<ObjectGuid, NavLinkCrossed> NavLinkCooldowns;   // under StateLock

    // A steer hop's outcome, an observation only (it changes no movement decision). The hop is remembered
    // here and judged on the bot's later MoveTo ticks: `crossed` once the bot is within NAV_LINK_ARRIVE_YD (3D) of
    // the far mouth (the dungeon crossing's arrive distance), `timed_out` once NAV_LINK_COOLDOWN_MS passed without it.
    // One Travel.navlink.cross row either way, then it is forgotten; Forget (logout) drops it.
    constexpr float NAV_LINK_ARRIVE_YD = 3.0f;
    struct NavLinkPending
    {
        uint32 LinkId = 0;
        std::string Kind;
        std::string Caller;
        float FromX = 0.0f, FromY = 0.0f, FromZ = 0.0f;
        float FarX = 0.0f, FarY = 0.0f, FarZ = 0.0f;
        uint32 HopMs = 0;
    };
    std::unordered_map<ObjectGuid, NavLinkPending> NavLinkPendingHops;   // under StateLock

    // A link approach the bot is walking, for one target. The street's way round to the Stormwind flight
    // master's stair foot leads away from Dungar Longdrink 352 (a corridor of more than the 74-polygon cap): part way,
    // the mesh's own INCOMPLETE path back to the ramp under the platform ends nearer the target than the bot stands,
    // and the direct check would turn the bot back there. While the approach holds (same map, the target within
    // NAV_LINK_APPROACH_TARGET_YD, until UntilMs), PlanNavLink asks the mouths without that check; a hop, a refusal
    // of every mouth or another target ends it.
    constexpr uint32 NAV_LINK_APPROACH_MS = 120000;
    constexpr float NAV_LINK_APPROACH_TARGET_YD = 2.0f;
    struct NavLinkApproach
    {
        uint32 MapId = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 UntilMs = 0;
    };
    std::unordered_map<ObjectGuid, NavLinkApproach> NavLinkApproaches;   // under StateLock

    BotEvent NavLinkCrossRow(Player const* bot, NavLinkPending const& p, char const* result, float distance)
    {
        BotEvent ev("Travel", "navlink", "cross");
        ev.Bot(bot).Str("via", "steer").UInt("link", p.LinkId).Str("kind", p.Kind).Str("caller", p.Caller).Str("result", result)
            .Real("from_x", p.FromX).Real("from_y", p.FromY).Real("from_z", p.FromZ)
            .Real("far_x", p.FarX).Real("far_y", p.FarY).Real("far_z", p.FarZ).Real("distance", distance);
        return ev;
    }

    // A NOPATH try's polygons and point path: appended to its Travel.steer.blocked entry.
    // A two-point line off the corridor (StraightTail) is marked [straight_tail].
    std::string NoPathNote(PathGenerator const& path)
    {
        if (StraightTail(path))
            return "[straight_tail]";
        return (path.GetPathType() & PATHFIND_NOPATH) ? "[" + path.DescribePolyDiag() + "]" : std::string();
    }

    // How far from the target a path's navmesh end lies. GetActualEndPosition, not the last point: when the target's
    // nearest polygon is the start's own (a target past a seam, within the search box of the bot's island),
    // PathGenerator answers a 2-point INCOMPLETE line whose last point is the target itself. When that target lies
    // within 7 yd of the start polygon, GetActualEndPosition is the target too: StraightTail tells that line apart.
    float PathGap(PathGenerator const& path, float x, float y, float z)
    {
        G3D::Vector3 const& end = path.GetActualEndPosition();
        return std::sqrt((end.x - x) * (end.x - x) + (end.y - y) * (end.y - y) + (end.z - z) * (end.z - z));
    }

    // The bot side of every steer gain test ("does this path end nearer the target than the bot stands"): the 3D distance
    // (BotTravelMgr::Distance3D). The nav link plan (its direct check and each far side) sets it against the path's
    // navmesh end (PathGap); the far leg's navmesh path prefix and the bearing legs against the path's last point
    // (EndGap3D), as they always did in 2D - so no two of them disagree about one target on another floor (a link mouth
    // and a path prefix taken in turn).
    float BotGap(Player const* bot, float x, float y, float z)
    {
        return BotTravelMgr::Distance3D(bot, x, y, z);
    }

    // How far from the target a path's last point lies (3D): the far leg's and the bearing legs' gain test (-1 when the
    // path has no point).
    float EndGap3D(Movement::PointsArray const& pts, float x, float y, float z)
    {
        return pts.empty() ? -1.0f : (pts.back() - G3D::Vector3(x, y, z)).length();
    }

    // A far leg's navmesh path cut at the polygon cap: Detour found a corridor longer than MAX_PATH_LENGTH and kept its
    // first polygons, so the path ends where the cap fell - which can lie farther from the target than the bot stands
    // when the way winds away first (out of Jangolode Mine at (-9845.1, 1393.1, 38.0) to Jimb "Candles" McHannigan 42498
    // the corridor is 106 polygons and 440 yd for 113 yd of distance; its first 74 end at the mine's mouth, 204 yd from
    // him, and every bearing leg's path ends there too). When a wider search of the same navmesh reaches the target's
    // polygon from the bot, that prefix is the way, and the far leg walks it. One answer is kept per target for
    // CAPPED_WAY_KEEP_MS within CAPPED_WAY_KEEP_YD of where it was asked.
    bool CappedWayReaches(Player* bot, PathGenerator const& direct, float x, float y, float z, SteerState& st, uint32 now)
    {
        PathType const type = direct.GetPathType();
        if (!(type & PATHFIND_INCOMPLETE) || (type & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH))
            || direct.GetPolyLength() < MAX_PATH_LENGTH)
            return false;
        if (!st.CapHas || getMSTimeDiff(st.CapMs, now) > CAPPED_WAY_KEEP_MS
            || bot->GetExactDist(st.CapX, st.CapY, st.CapZ) > CAPPED_WAY_KEEP_YD)
        {
            PathGenerator::LongPathResult const r = direct.SearchLongPath(
                G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()), G3D::Vector3(x, y, z),
                CAPPED_WAY_SEARCH_NODES, CAPPED_WAY_SEARCH_POLYS);
            st.CapHas = true;
            st.CapReached = r.Reached;
            st.CapX = bot->GetPositionX();
            st.CapY = bot->GetPositionY();
            st.CapZ = bot->GetPositionZ();
            st.CapMs = now;
            st.CapSearched = r.Searched;
        }
        return st.CapReached;
    }

    // A near target the production query cannot reach: its 1024-node search runs out before the corridor does
    // (the hill over Jangolode Mine at (-9839.7, 1399.0, 50.1), 12.8 yd above its floor at (-9839.7, 1399.0, 37.3): the way
    // in is 384 yd through the mine's mouth near (-9984, 1448), a corridor of 92 polygons). PathGenerator answers a
    // two-point line straight down (INCOMPLETE, StraightTail) and every floor probe at the target's (x, y) finds the hill.
    // The wider search (CappedWayReaches's budget) is asked once per CAPPED_WAY_KEEP_MS within CAPPED_WAY_KEEP_YD of where
    // it was asked; its corridor's straight path is kept when it reaches the target's polygon and ends on the target's floor
    // (BotTravelMgr::PointOnTargetFloor) within NEAR_LAND_GAP_YD of it in 2D - the moveto's arrival.
    Movement::PointsArray const& WideWay(Player* bot, PathGenerator const& direct, float x, float y, float z, SteerState& st,
        uint32 now, float arriveYd, bool& searched)
    {
        searched = false;
        // A kept way that reached the target is walked on while the bot stays within CAPPED_WAY_KEEP_YD of it
        // and the target within WIDE_KEEP_TARGET_YD of its end (re-searched every 5 yd walked, it ran one 8192-node search
        // per follower every second of a long walk); a way that did not reach keeps the search-point rule.
        bool onWay = false;
        if (st.WideHas && st.WidePath.size() >= 2
            && std::hypot(st.WidePath.back().x - x, st.WidePath.back().y - y) <= WIDE_KEEP_TARGET_YD
            && std::fabs(st.WidePath.back().z - z) <= WIDE_KEEP_TARGET_YD)
        {
            G3D::Vector3 const p(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
            for (size_t i = 1; i < st.WidePath.size() && !onWay; ++i)
            {
                G3D::Vector3 const a = st.WidePath[i - 1], ab = st.WidePath[i] - a;
                float const len2 = ab.squaredLength();
                float const f = len2 > 0.0f ? std::clamp((p - a).dot(ab) / len2, 0.0f, 1.0f) : 0.0f;
                onWay = (a + ab * f - p).length() <= CAPPED_WAY_KEEP_YD;
            }
        }
        if (!st.WideHas || getMSTimeDiff(st.WideMs, now) > CAPPED_WAY_KEEP_MS
            || (!onWay && bot->GetExactDist(st.WideX, st.WideY, st.WideZ) > CAPPED_WAY_KEEP_YD))
        {
            searched = true;
            Movement::PointsArray pts;
            G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()), to(x, y, z);
            PathGenerator::LongPathResult r = direct.SearchLongPath(from, to, CAPPED_WAY_SEARCH_NODES, CAPPED_WAY_SEARCH_POLYS, nullptr, 0, &pts);
            bool closed = false;
            if (!r.Reached && (r.OutOfNodes || r.BufferTooSmall))
            {
                pts.clear();
                // A target on a small part of its own is off every way: the longest search would only say so again.
                if (r.OutOfNodes && direct.EndIsCutOff(from, to))
                    closed = !r.UnloadedEdges && direct.OnClosedIsland(from, WIDE_WAY_LONG_NODES);
                else
                    r = direct.SearchLongPath(from, to, WIDE_WAY_LONG_NODES, WIDE_WAY_LONG_POLYS, nullptr, 0, &pts);
            }
            st.WideHas = true;
            st.WideX = bot->GetPositionX();
            st.WideY = bot->GetPositionY();
            st.WideZ = bot->GetPositionZ();
            st.WideMs = now;
            st.WideSearched = r.Searched;
            st.WideClosed = closed || r.OffIsland();
            st.WidePath.clear();
            if (r.Reached && pts.size() >= 2 && std::hypot(pts.back().x - x, pts.back().y - y) <= arriveYd
                && BotTravelMgr::PointOnTargetFloor(bot->GetMap(), bot->GetPhaseShift(), pts.back().z, x, y, z))
                st.WidePath = std::move(pts);
        }
        return st.WidePath;
    }

    struct NavLinkPlan
    {
        uint32 LinkId = 0;
        bool Hop = false;               // the bot is in the near mouth: the straight crossing to the far mouth
        float X = 0.0f, Y = 0.0f, Z = 0.0f;  // the leg point: the far mouth (hop) or the near mouth (approach)
        float FarX = 0.0f, FarY = 0.0f, FarZ = 0.0f;
        float BotGap = 0.0f;
        float FarGap = 0.0f;
        uint32 Points = 0;
        float PathLen = 0.0f;
        bool Capped = false;            // the approach walks a corridor cut at the polygon cap, to its end
        bool Approaching = false;       // an earlier approach to this target held: the direct check was not asked
        std::string Kind;
        Movement::PointsArray DropPath; // a `drop` hop's spline - over the edge at the bot's height, then down
        uint32 SlowFallObject = 0;      // a `drop` link's gameobject whose use grants the slow fall it needs
    };

    constexpr uint32 NAV_LINK_ISLAND_POLYS = 1024;      // a navmesh part of at most this many polygons is an island

    // Is a walk over a link from `from` to `farMouth` the way off a closed island toward `to`? The near side is closed, the far
    // side is not, and the mesh goes on from it to the target: a wide search reaches it, or stops at its budget or at an
    // unloaded tile with the target on no small part of its own.
    bool WalkLeavesIsland(PathGenerator const& mesh, G3D::Vector3 const& from, G3D::Vector3 const& farMouth, G3D::Vector3 const& to)
    {
        if (!mesh.OnClosedIsland(from, NAV_LINK_ISLAND_POLYS) || mesh.OnClosedIsland(farMouth, NAV_LINK_ISLAND_POLYS))
            return false;
        PathGenerator::LongPathResult const r = mesh.SearchLongPath(farMouth, to, CAPPED_WAY_SEARCH_NODES, CAPPED_WAY_SEARCH_POLYS);
        if (r.Reached)
            return true;
        // No polygon at a target this far away: its tile is not loaded.
        if (r.Fail)
            return (to - from).length() > NAV_LINK_FAR_CONSIDER_YD;
        return (r.OutOfNodes || r.BufferTooSmall || r.UnloadedEdges) && !mesh.EndIsCutOff(farMouth, to);
    }

    // Is the teleport pad the way off the island the bot stands on? The bot's side is closed, the pad's far side is not, and the
    // target is out of the one-way range or a wide search from the far side reaches it: a far side whose path to a distant target
    // is only cut at its length is a way there, and the open far side leads no bot back.
    bool PadLeavesIsland(Player* bot, BotNavLinks::Link const& link, PathGenerator const& farSide, float x, float y, float z, float botGap)
    {
        G3D::Vector3 const farMouth(link.Bx, link.By, link.Bz);
        if (link.Kind != "teleport"
            || !farSide.OnClosedIsland(G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()), NAV_LINK_ISLAND_POLYS)
            || farSide.OnClosedIsland(farMouth, NAV_LINK_ISLAND_POLYS))
            return false;
        return botGap > NAV_LINK_FAR_CONSIDER_YD
            || farSide.SearchLongPath(farMouth, G3D::Vector3(x, y, z), CAPPED_WAY_SEARCH_NODES, CAPPED_WAY_SEARCH_POLYS).Reached;
    }

    // `stalled`: the caller's walked candidates were all refused. Without it the mesh's own path to the target is
    // asked first, and a link is considered only when that path is not NORMAL and its navmesh end lies no closer to
    // the target than the bot (the bot stands at its island's edge). a path with a near-vertical step is no
    // progress, NORMAL or not, and for a target on another floor the path also has to end nearer the target's height.
    // An incomplete path that ends nearer the target gives way to a `walk` or `drop` link that is the complete way to it, or a
    // `walk` link that is the way off a closed island: it can end in the corner of an island nearest a target the island does
    // not hold, or be the first stretch of a way round that the jump down saves.
    bool PlanNavLink(Player* bot, float x, float y, float z, uint32 now, NavLinkPlan& plan, std::string& refused, bool stalled)
    {
        // The open world only, and only `walk`, `drop` and `teleport` links. An instance's links (climb/jump/drop) are crossed by
        // BotCrossOrders::TryCross alone, whose validator knows the jump; this straight hop does not.
        // And `drop` links, one way (from -> to): a hole in a floor the guide says to jump down ('Jump down
        // here' in the Defias Hideout cellar), which the navmesh has no polygon across. The hop steps over the edge at
        // the near mouth's height and drops to the far mouth (DropPath), judged as a deliberate drop.
        // And `teleport` links, one way (from -> to): a walk-on teleport pad at the near mouth that puts the bot at the
        // far mouth. The approach stops short of the pad, the hop walks the navmesh onto it, and the teleport crosses.
        if (bot->GetMap()->Instanceable())
            return false;
        std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(bot->GetMapId());
        std::vector<NavLinkMouth> const mouths = NavLinkMouths(bot, *links, x, y, z);
        if (mouths.empty())
            return false;

        float const bx = bot->GetPositionX();
        float const by = bot->GetPositionY();
        float const bz = bot->GetPositionZ();

        // A link helps when its far side's path ends closer to the target than the bot stands now (the gain measure, BotGap).
        float const botGap = BotGap(bot, x, y, z);
        bool approaching = false;
        {
            std::lock_guard<std::mutex> lock(StateLock);
            auto const it = NavLinkApproaches.find(bot->GetGUID());
            if (it != NavLinkApproaches.end())
            {
                NavLinkApproach const& a = it->second;
                approaching = a.MapId == bot->GetMapId() && now < a.UntilMs
                    && std::fabs(a.X - x) <= NAV_LINK_APPROACH_TARGET_YD && std::fabs(a.Y - y) <= NAV_LINK_APPROACH_TARGET_YD
                    && std::fabs(a.Z - z) <= NAV_LINK_APPROACH_TARGET_YD;
                if (!approaching)
                    NavLinkApproaches.erase(it);
            }
        }
        // A swimmer takes a link only when no walk leaves the water (from a pool's bed, a navmesh island, onto its bank), and
        // then keeps to it.
        if (bot->IsInWater() && !stalled && !approaching)
            return false;
        bool partial = false;           // the mesh's own path makes progress and does not reach the target
        if (!stalled && !approaching)
        {
            PathGenerator direct(bot);
            direct.CalculatePath(x, y, z, false);
            // The path is progress when (1) it has no near-vertical step - two consecutive points a floor
            // apart in height and steeper than 45 degrees, the line the mesh draws from the deck down past the seam,
            // which no walk follows; (2) it is NORMAL or its end lies nearer the target in 3D; and (3) for a target on
            // another floor, its end also lies nearer the target's height - a path to a point under the raised deck
            // ends on the deck right above it, NORMAL when the target snaps to that deck.
            bool vertical = false;
            Movement::PointsArray const& pts = direct.GetPath();
            for (size_t i = 1; i < pts.size() && !vertical; ++i)
            {
                float const dz = std::fabs(pts[i].z - pts[i - 1].z);
                vertical = dz > NAV_LINK_FLOOR_YD && dz > std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
            }
            // A two-point line off the corridor (StraightTail) ends on the target itself, so its PathGap is 0;
            // it is no path (Walkable refuses it), and the street below the Stormwind flight master reaches the platform
            // only through the stair's link.
            bool const reaches = !vertical && !StraightTail(direct)
                && (direct.GetPathType() == PATHFIND_NORMAL || PathGap(direct, x, y, z) < botGap - NAV_LINK_GAIN_YD);
            bool const sameFloor = std::fabs(bz - z) <= NAV_LINK_FLOOR_YD
                || std::fabs(direct.GetActualEndPosition().z - z) < std::fabs(bz - z) - NAV_LINK_GAIN_YD;
            if (reaches && sameFloor)
            {
                if (direct.GetPathType() == PATHFIND_NORMAL)
                    return false;
                partial = true;
            }
        }

        uint32 cooldownLink = 0;
        {
            std::lock_guard<std::mutex> lock(StateLock);
            auto const it = NavLinkCooldowns.find(bot->GetGUID());
            if (it != NavLinkCooldowns.end() && now < it->second.UntilMs)
                cooldownLink = it->second.LinkId;
        }

        bool found = false;
        for (NavLinkMouth const& m : mouths)
        {
            bool const walk = m.Link->Kind == "walk";
            if (m.Link->Id == cooldownLink || (partial && m.Link->Kind == "teleport"))
                continue;
            // The far side must reach the target, or end closer to it than the bot's own path does.
            PathGenerator farSide(bot);
            farSide.CalculatePath(m.Fx, m.Fy, m.Fz, x, y, z, false);
            bool const noPath = farSide.GetPathType() & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY_START | PATHFIND_NOT_USING_PATH);
            G3D::Vector3 const here(bx, by, bz), farMouth(m.Fx, m.Fy, m.Fz), target(x, y, z);
            bool const leavesIsland = farSide.GetPathType() != PATHFIND_NORMAL
                && (walk ? WalkLeavesIsland(farSide, here, farMouth, target) : PadLeavesIsland(bot, *m.Link, farSide, x, y, z, botGap));
            // The way off an island holds for a target too far for a path: its navmesh tile is not loaded.
            if (noPath && !(walk && leavesIsland))
            {
                refused += Trinity::StringFormat("{}link{}:far:{}", refused.empty() ? "" : " ", m.Link->Id, uint32(farSide.GetPathType()));
                continue;
            }
            // A drop is one way: taken only when its foot reaches the target (a NORMAL path). An INCOMPLETE far
            // side ending nearer in a straight line put a bot walking back up from the Deadmines portal cave down the ledge
            // again, over and over.
            if (OneWayNavLink(*m.Link) && farSide.GetPathType() != PATHFIND_NORMAL && !leavesIsland)
            {
                refused += Trinity::StringFormat("{}link{}:far_incomplete:{}", refused.empty() ? "" : " ", m.Link->Id, uint32(farSide.GetPathType()));
                continue;
            }
            float const farGap = noPath ? (target - farMouth).length() : PathGap(farSide, x, y, z);
            if ((partial || m.Far) && !leavesIsland && (farSide.GetPathType() != PATHFIND_NORMAL || farGap > BotSteer::WALK_END_YD))
                continue;
            // The way the bot would come back over at once: onto a closed island without the target, from the side that goes to it.
            if (walk && !leavesIsland && farSide.GetPathType() != PATHFIND_NORMAL && WalkLeavesIsland(farSide, farMouth, here, target))
            {
                refused += Trinity::StringFormat("{}link{}:island", refused.empty() ? "" : " ", m.Link->Id);
                continue;
            }
            // Of two links whose far sides end as near the target, the one with a whole walk to its mouth, then the shorter walk.
            constexpr float SAME_GAP_YD = 0.5f;
            bool const tie = found && std::fabs(farGap - plan.FarGap) <= SAME_GAP_YD;
            if ((!leavesIsland && farGap > botGap - NAV_LINK_GAIN_YD) || (found && !tie && farGap >= plan.FarGap))
            {
                if (!found)
                    refused += Trinity::StringFormat("{}link{}:gap:{:.1f}/{:.1f}", refused.empty() ? "" : " ", m.Link->Id, farGap, botGap);
                continue;
            }

            NavLinkPlan candidate;
            candidate.LinkId = m.Link->Id;
            candidate.Kind = m.Link->Kind;
            candidate.FarX = m.Fx;
            candidate.FarY = m.Fy;
            candidate.FarZ = m.Fz;
            candidate.BotGap = botGap;
            candidate.FarGap = farGap;
            bool const pad = m.Link->Kind == "teleport";
            if (pad && bot->GetExactDist(m.Nx, m.Ny, m.Nz) <= m.Link->Radius)
            {
                // At the pad: the hop is the navmesh walk onto it; the pad's teleport is the crossing.
                PathGenerator toPad(bot);
                toPad.CalculatePath(m.Nx, m.Ny, m.Nz, false);
                if (toPad.GetPathType() != PATHFIND_NORMAL)
                {
                    refused += Trinity::StringFormat("{}link{}:pad:{}", refused.empty() ? "" : " ", m.Link->Id, uint32(toPad.GetPathType()));
                    continue;
                }
                candidate.Hop = true;
                candidate.X = m.Nx;
                candidate.Y = m.Ny;
                candidate.Z = m.Nz;
                candidate.Points = uint32(toPad.GetPath().size());
                candidate.PathLen = BotSteer::PathLength(toPad.GetPath());
            }
            else if (bot->GetExactDist(m.Nx, m.Ny, m.Nz) <= m.Link->Radius)
            {
                // In the mouth: the straight crossing, judged by the client's ground rules like any walked leg. A drop
                // runs level to over the far mouth, then down to it: a deliberate drop (no ground under the line).
                bool const drop = m.Link->Kind == "drop";
                Movement::PointsArray const line = drop
                    ? Movement::PointsArray{ G3D::Vector3(bx, by, bz), G3D::Vector3(m.Fx, m.Fy, bz), G3D::Vector3(m.Fx, m.Fy, m.Fz) }
                    : Movement::PointsArray{ G3D::Vector3(bx, by, bz), G3D::Vector3(m.Fx, m.Fy, m.Fz) };
                if (BotWalkValidator::CurrentMode() == BotWalkValidator::Mode::Enforce && BotWalkValidator::AppliesTo(bot))
                {
                    BotWalkValidator::Options options;
                    options.DeliberateDrop = drop;
                    BotWalkValidator::Result const r = BotWalkValidator::Validate(bot, line, options);
                    if (r.Validated && !r.Ok())
                    {
                        refused += Trinity::StringFormat("{}link{}:hop:{}@{}", refused.empty() ? "" : " ", m.Link->Id,
                            BotWalkValidator::ReasonName(r.Why), r.Segment);
                        continue;
                    }
                }
                candidate.Hop = true;
                candidate.X = m.Fx;
                candidate.Y = m.Fy;
                candidate.Z = m.Fz;
                if (drop)
                {
                    candidate.DropPath = line;
                    candidate.SlowFallObject = m.Link->UseType == 1 ? m.Link->UseEntry : 0;
                }
                candidate.Points = uint32(line.size());
                candidate.PathLen = bot->GetExactDist(m.Fx, m.Fy, m.Fz);
            }
            else
            {
                // The walk to the near mouth: on the bot's own mesh island.
                PathGenerator toMouth(bot);
                toMouth.CalculatePath(m.Nx, m.Ny, m.Nz, false);
                // A corridor longer than PathGenerator's polygon cap comes back INCOMPLETE, cut to its first
                // MAX_PATH_LENGTH polygons (the ramp beside the Stormwind flight master's stair: the street's way round to
                // the stair foot's mouth is 69 points and more). Its end is the first stretch of that walk: the approach
                // walks there when it is nearer the mouth than the bot, and the next call plans from it.
                G3D::Vector3 const& toMouthEnd = toMouth.GetActualEndPosition();
                bool const capped = toMouth.GetPathType() == PATHFIND_INCOMPLETE && toMouth.GetPolyLength() >= MAX_PATH_LENGTH
                    && !StraightTail(toMouth)
                    && (toMouthEnd - G3D::Vector3(m.Nx, m.Ny, m.Nz)).length() < bot->GetExactDist(m.Nx, m.Ny, m.Nz) - NAV_LINK_GAIN_YD;
                if (toMouth.GetPathType() != PATHFIND_NORMAL && !capped)
                {
                    // Where the mesh's walk toward the mouth ends, its points and its polygons: an island apart from the
                    // mouth's, or a corridor cut at PathGenerator's polygon cap.
                    G3D::Vector3 const& end = toMouth.GetActualEndPosition();
                    refused += Trinity::StringFormat("{}link{}:mouth:{}@({:.1f},{:.1f},{:.1f})/{}/{}", refused.empty() ? "" : " ", m.Link->Id,
                        uint32(toMouth.GetPathType()), end.x, end.y, end.z, toMouth.GetPath().size(), toMouth.GetPolyLength());
                    continue;
                }
                if (BotWalkValidator::CurrentMode() == BotWalkValidator::Mode::Enforce && BotWalkValidator::AppliesTo(bot))
                {
                    BotWalkValidator::Result const r = BotWalkValidator::Validate(bot, toMouth.GetPath());
                    if (r.Validated && !r.Ok())
                    {
                        refused += Trinity::StringFormat("{}link{}:mouth:{}@{}", refused.empty() ? "" : " ", m.Link->Id,
                            BotWalkValidator::ReasonName(r.Why), r.Segment);
                        continue;
                    }
                }
                candidate.X = capped ? toMouthEnd.x : m.Nx;
                candidate.Y = capped ? toMouthEnd.y : m.Ny;
                candidate.Z = capped ? toMouthEnd.z : m.Nz;
                if (pad && !capped)
                {
                    G3D::Vector3 const stop = PathPointShortOfEnd(toMouth.GetPath(), NAV_LINK_PAD_STOP_YD);
                    candidate.X = stop.x;
                    candidate.Y = stop.y;
                    candidate.Z = stop.z;
                }
                candidate.Capped = capped;
                candidate.Points = uint32(toMouth.GetPath().size());
                candidate.PathLen = BotSteer::PathLength(toMouth.GetPath());
            }
            if (tie && (candidate.Capped != plan.Capped ? candidate.Capped : candidate.PathLen >= plan.PathLen))
                continue;
            plan = candidate;
            found = true;
        }
        {
            std::lock_guard<std::mutex> lock(StateLock);
            if (found && !plan.Hop)
            {
                // The deadline is set by the first approach to this target, not pushed on by each call.
                if (!approaching)
                    NavLinkApproaches[bot->GetGUID()] = { bot->GetMapId(), x, y, z, now + NAV_LINK_APPROACH_MS };
            }
            else
                NavLinkApproaches.erase(bot->GetGUID());
        }
        plan.Approaching = approaching;
        return found;
    }
}

namespace
{
    // A `drop` link that names a gameobject (use_type gameobject) needs the slow fall that object's use gives. The hop is
    // taken only with a feather fall aura on the bot: one already up; else the bot casts the feather fall spell of an
    // override bar it has; else it uses the object in reach, then casts the feather fall spell of the override bar that
    // use gives. False, with the reason, when no feather fall aura is up after that.
    constexpr float NAV_LINK_SLOW_FALL_OBJECT_YD = 10.0f;

    bool SlowFallSpellOnBar(Player* bot, uint32& spellId, uint32& overrideId)
    {
        for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
        {
            OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
            if (!data)
                continue;
            for (int32 id : data->Spells)
            {
                SpellInfo const* info = id > 0 ? sSpellMgr->GetSpellInfo(uint32(id), bot->GetMap()->GetDifficultyID()) : nullptr;
                if (info && info->HasAura(SPELL_AURA_FEATHER_FALL))
                {
                    spellId = uint32(id);
                    overrideId = uint32(aurEff->GetMiscValue());
                    return true;
                }
            }
        }
        return false;
    }

    // A target within NAV_LINK_FOOT_YD (3D) of a one-way `drop` link's far mouth, with the bot past NAV_LINK_CONSIDER_YD
    // of both the target and the link's near mouth, and no walk to the target on the bot's navmesh (the path is neither
    // NORMAL nor cut at the polygon cap): the walk aims at the link's near mouth, where PlanNavLink takes the drop. A
    // target the bot walks to keeps its own walk. The path is asked only once a link matched.
    constexpr float NAV_LINK_FOOT_YD = 8.0f;

    bool AimAtDropMouth(Player* bot, float& x, float& y, float& z)
    {
        if (bot->GetMap()->Instanceable() || bot->GetExactDist(x, y, z) <= NAV_LINK_CONSIDER_YD)
            return false;
        for (BotNavLinks::Link const& link : BotNavLinks::Copy(bot->GetMapId()))
        {
            if (link.Kind != "drop" || G3D::Vector3(link.Bx - x, link.By - y, link.Bz - z).length() > NAV_LINK_FOOT_YD
                || bot->GetExactDist(link.Ax, link.Ay, link.Az) <= NAV_LINK_CONSIDER_YD)
                continue;
            PathGenerator walk(bot);
            walk.CalculatePath(x, y, z, false);
            PathType const type = walk.GetPathType();
            if (type == PATHFIND_NORMAL || (type == PATHFIND_INCOMPLETE && walk.GetPolyLength() >= MAX_PATH_LENGTH))
                return false;
            x = link.Ax;
            y = link.Ay;
            z = link.Az;
            return true;
        }
        return false;
    }

    bool PrepareSlowFall(Player* bot, uint32 objectEntry, std::string& how)
    {
        if (bot->HasAuraType(SPELL_AURA_FEATHER_FALL))
        {
            how = "aura_up";
            return true;
        }
        uint32 spellId = 0, overrideId = 0;
        if (!SlowFallSpellOnBar(bot, spellId, overrideId))
        {
            GameObject* go = bot->FindNearestGameObject(objectEntry, NAV_LINK_SLOW_FALL_OBJECT_YD);
            if (!go)
            {
                how = Trinity::StringFormat("no_object:{}", objectEntry);
                return false;
            }
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            go->Use(bot);
            if (!SlowFallSpellOnBar(bot, spellId, overrideId))
            {
                how = Trinity::StringFormat("used:{}:no_override", objectEntry);
                return false;
            }
            how = Trinity::StringFormat("used:{}+", objectEntry);
        }
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        SpellCastResult const result = bot->CastSpell(bot, spellId, CastSpellExtraArgs(TRIGGERED_NONE));
        how += Trinity::StringFormat("cast:{}:override:{}:result:{}", spellId, overrideId, uint32(result));
        return bot->HasAuraType(SPELL_AURA_FEATHER_FALL);
    }
}

namespace
{
    // The teleport triggers (an AreaTrigger.db2 entry with an areatrigger_teleport row) whose shape holds a point,
    // by Player::IsInAreaTrigger's test (BotMgr::FindAreaTriggersAt), at the body (TRIGGER_BODY_YD up).
    constexpr float TRIGGER_BODY_YD = 1.0f;
    constexpr float TRIGGER_SAMPLE_YD = 1.0f;       // the leg's samples, about this apart (2D)
    constexpr float TRIGGER_CLEAR_YD = 1.5f;         // a detour point lies this far outside the shape
    constexpr float TRIGGER_DETOUR_MAX_YD = 14.0f;   // the farthest a detour point is set aside from the leg
    constexpr float TRIGGER_MIN_LEG_YD = 1.0f;       // a stopped leg shorter than this gains nothing: the call is blocked

    void TeleportTriggersAt(Player const* bot, float x, float y, float z, std::vector<uint32>& out)
    {
        std::vector<AreaTriggerEntry const*> found;
        sBotMgr->FindAreaTriggersAt(bot, bot->GetMapId(), x, y, z + TRIGGER_BODY_YD, found);
        for (AreaTriggerEntry const* at : found)
            if (sObjectMgr->GetAreaTrigger(at->ID))
                out.push_back(at->ID);
    }

    bool InAvoidedTrigger(Player const* bot, float x, float y, float z, std::vector<uint32> const& allowed, uint32& id)
    {
        std::vector<uint32> here;
        TeleportTriggersAt(bot, x, y, z, here);
        for (uint32 t : here)
            if (std::find(allowed.begin(), allowed.end(), t) == allowed.end())
            {
                id = t;
                return true;
            }
        return false;
    }

    /// A walking leg kept out of every teleport trigger it would cross, unless the trigger holds the steer's
    /// target (the route step or travel edge is that trigger: the hop walks to its centre) or the bot itself. Each sample
    /// of the leg inside such a shape is set aside, perpendicular to the leg, to the nearest side clear of every such
    /// shape (TRIGGER_CLEAR_YD outside it), on the ground there. True when the leg crossed a trigger; \a path is then the
    /// detour, or, when no side is clear, the leg up to its last sample outside (\a stopped).
    bool AvoidTeleportTriggers(Player* bot, float tx, float ty, float tz, Movement::PointsArray& path, uint32& triggerId,
        uint32& moved, bool& stopped)
    {
        triggerId = 0;
        moved = 0;
        stopped = false;
        if (path.size() < 2)
            return false;
        std::vector<uint32> allowed;
        TeleportTriggersAt(bot, tx, ty, tz, allowed);
        TeleportTriggersAt(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), allowed);
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        Movement::PointsArray out;
        out.push_back(path.front());
        bool crossed = false;
        for (size_t i = 1; i < path.size(); ++i)
        {
            G3D::Vector3 const a = path[i - 1], b = path[i];
            float const segLen = std::hypot(b.x - a.x, b.y - a.y);
            uint32 const n = std::max<uint32>(1, uint32(std::ceil(segLen / TRIGGER_SAMPLE_YD)));
            float const ux = segLen > 0.01f ? (b.x - a.x) / segLen : 0.0f, uy = segLen > 0.01f ? (b.y - a.y) / segLen : 0.0f;
            bool segInside = false;
            for (uint32 k = 1; k <= n; ++k)
            {
                float const f = float(k) / float(n);
                G3D::Vector3 const p = a + (b - a) * f;
                uint32 id = 0;
                if (!InAvoidedTrigger(bot, p.x, p.y, p.z, allowed, id))
                {
                    if (segInside || k == n)
                        out.push_back(p);
                    segInside = false;
                    continue;
                }
                crossed = true;
                segInside = true;
                if (!triggerId)
                    triggerId = id;
                // Set aside: the perpendicular offsets, both sides, nearest first, until clear of every avoided trigger.
                bool placed = false;
                for (float off = TRIGGER_CLEAR_YD; off <= TRIGGER_DETOUR_MAX_YD && !placed; off += 1.0f)
                    for (float side : { 1.0f, -1.0f })
                    {
                        float const qx = p.x - uy * off * side, qy = p.y + ux * off * side;
                        float const qz = map->GetHeight(ps, qx, qy, p.z + 3.0f, true, 10.0f);
                        if (!(qz > INVALID_HEIGHT))
                            continue;
                        uint32 other = 0;
                        if (InAvoidedTrigger(bot, qx, qy, qz, allowed, other)
                            || InAvoidedTrigger(bot, qx - uy * TRIGGER_CLEAR_YD * side, qy + ux * TRIGGER_CLEAR_YD * side, qz, allowed, other))
                            continue;
                        out.push_back(G3D::Vector3(qx, qy, qz));
                        ++moved;
                        placed = true;
                        break;
                    }
                if (!placed)
                {
                    stopped = true;
                    path = out;
                    return true;
                }
            }
        }
        if (crossed)
            path = out;
        return crossed;
    }
}

namespace
{
    // The air leg of a flying bot. PathGenerator has no polygon under a bot in the air (NOPATH) and grants a
    // player only its unchecked two-point line near the ground, so a flying bot steers on a spline of its own: the
    // direct line to the leg end when it is clear, else BotTravelMgr::PlanFlightLine's climb/cruise/descend.
    constexpr float AIR_SAMPLE_YD = 5.0f;           // the clearance samples along a leg, about this apart (3D)
    constexpr float AIR_CLEARANCE_YD = 5.0f;        // a direct leg's samples keep this above the top-down ground
    constexpr float AIR_DESCENT_YD = 20.0f;         // within this (2D) of a ground target the clearance is not asked
    constexpr float AIR_UNDER_YD = 0.5f;            // no sample lies more than this under the ground or the water
    constexpr float AIR_LAND_YD = 2.0f;             // a leg end this close above the ground/water is a landing
    constexpr float AIR_FLARE_YD = 8.0f;            // the leg's last stretch (2D) runs level at the target's height
    constexpr float AIR_START_YD = 3.0f;            // a cruise leg's samples this close (3D) to the bot are not judged
    constexpr float NEAR_LAND_DZ_YD = 8.0f;          // a landing point this far above or under the target is another level
    constexpr float NEAR_LAND_GAP_YD = 5.0f;         // an INCOMPLETE walk's end this close (2D) to the target, on its floor, is a walk to it (the moveto arrival)
    constexpr float LAST_LEG_GAP_YD = 2.5f;         // a leg's end this close (3D) to the target is at the target
    constexpr uint32 NEAR_LAND_PATH_CALLS = 24;     // PathGenerator calls per landing-near search
    constexpr float AIR_LOS_LIFT_YD = 1.0f;         // line of sight from the body (the moveto sampler's lift)

    struct NearLanding
    {
        bool Searched = false, Found = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, Ring = 0.0f, WalkLen = 0.0f;
        uint32 Judged = 0;
        std::string Refusals;
    };

    // The top-down surface at (x, y) for a leg at height z: the ground (BotSteer::TopSurface) or the liquid surface where
    // it is higher. INVALID_HEIGHT when neither is known.
    float AirSurface(Map* map, PhaseShift const& ps, float x, float y, float z)
    {
        float surface = BotSteer::TopSurface(map, ps, x, y, z);
        LiquidData liquid;
        if (map->GetLiquidStatus(ps, x, y, surface > INVALID_HEIGHT ? surface : 0.0f, {}, &liquid) != LIQUID_MAP_NO_WATER
            && liquid.level > surface)
            surface = liquid.level;
        return surface;
    }

    // The surface a sample at (x, y, z) must stay above: the terrain (the .map height, whether the sample is above or
    // under it), the floor below the sample (terrain or a model, found from just above it) or the liquid surface,
    // whichever is highest. A model above the sample (a roof, a tree canopy, a bridge) is not counted: the line of
    // sight between the path's points refuses a leg that passes through one. INVALID_HEIGHT when none is known.
    float AirSurfaceBelow(Map* map, PhaseShift const& ps, float x, float y, float z)
    {
        float surface = std::max(map->GetGridHeight(ps, x, y), map->GetHeight(ps, x, y, z + AIR_UNDER_YD, true, MAX_FALL_DISTANCE));
        LiquidData liquid;
        if (map->GetLiquidStatus(ps, x, y, surface > INVALID_HEIGHT ? surface : z, {}, &liquid) != LIQUID_MAP_NO_WATER
            && liquid.level > surface)
            surface = liquid.level;
        return surface;
    }

    // (x, y, z) lies on the ground (a floor found from just above it) or on the water surface, within AIR_LAND_YD.
    bool AirOnSurface(Map* map, PhaseShift const& ps, float x, float y, float z)
    {
        float const floor = map->GetHeight(ps, x, y, z + AIR_LAND_YD, true, 50.0f);
        if (floor > INVALID_HEIGHT && z - floor <= AIR_LAND_YD)
            return true;
        LiquidData liquid;
        return map->GetLiquidStatus(ps, x, y, z, {}, &liquid) != LIQUID_MAP_NO_WATER && std::fabs(z - liquid.level) <= AIR_LAND_YD;
    }

    // The refusal of an air path (empty when it may be flown): `los` a model between two points, `ground` a sample
    // under the required height, `nofly` a sample in an area without flying mounts. `clearance` asks AIR_CLEARANCE_YD
    // above the surface (the direct leg); without it only "not under the surface" (the cruise, whose height
    // PlanFlightLine set). Samples within AIR_DESCENT_YD (2D) of a ground target (`descentX/Y`) are exempt from the
    // clearance, never from line of sight or the surface itself. `minClear` gets the lowest sample's height above it.
    std::string AirRefusal(Player const* bot, Movement::PointsArray const& path, bool clearance, bool groundTarget,
        float descentX, float descentY, float& minClear)
    {
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        G3D::Vector3 const& start = path.front();
        minClear = 100000.0f;
        for (size_t i = 1; i < path.size(); ++i)
        {
            G3D::Vector3 const& a = path[i - 1];
            G3D::Vector3 const& b = path[i];
            if (!map->isInLineOfSight(ps, a.x, a.y, a.z + AIR_LOS_LIFT_YD, b.x, b.y, b.z + AIR_LOS_LIFT_YD,
                    LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                return Trinity::StringFormat("los@{}", i);
            uint32 const n = std::max<uint32>(1, uint32(std::ceil((b - a).length() / AIR_SAMPLE_YD)));
            for (uint32 k = 1; k <= n; ++k)
            {
                G3D::Vector3 const p = a + (b - a) * (float(k) / float(n));
                if (!clearance && (p - start).length() <= AIR_START_YD)
                    continue;
                if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(map->GetAreaId(ps, p.x, p.y, p.z)))
                    if (!area->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts))
                        return Trinity::StringFormat("nofly@{:.0f},{:.0f}", p.x, p.y);
                float const surface = AirSurfaceBelow(map, ps, p.x, p.y, p.z);
                if (!(surface > INVALID_HEIGHT))
                    continue;
                bool const descent = groundTarget && std::hypot(p.x - descentX, p.y - descentY) <= AIR_DESCENT_YD;
                float const need = (clearance && !descent) ? surface + AIR_CLEARANCE_YD : surface - AIR_UNDER_YD;
                if (p.z < need)
                    return Trinity::StringFormat("ground@{:.0f},{:.0f},{:.1f}<{:.1f}", p.x, p.y, p.z, need);
                minClear = std::min(minClear, p.z - surface);
            }
        }
        return std::string();
    }

    // The last stretch of a leg that ends at the target runs level at the target's height (a ground target: half a yard
    // above the floor), so the bot reaches the target's height before the caller's 2D arrival range: the point
    // AIR_FLARE_YD (2D) short of the target on the line from `from`. False when the line is too short for it.
    bool AirFlare(Player const* bot, G3D::Vector3 const& from, float x, float y, float z, bool groundTarget, G3D::Vector3& flare)
    {
        float const dx = x - from.x, dy = y - from.y;
        float const len = std::hypot(dx, dy);
        if (len <= AIR_FLARE_YD + 2.0f)
            return false;
        flare = G3D::Vector3(x - dx / len * AIR_FLARE_YD, y - dy / len * AIR_FLARE_YD, z);
        if (groundTarget)
        {
            float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), flare.x, flare.y, z + 5.0f, true, 20.0f);
            flare.z = std::max(z, floor > INVALID_HEIGHT ? floor : z) + AIR_UNDER_YD;
        }
        return true;
    }
}

namespace
{
    // A bot standing on a floor the navmesh has no polygon on (the indoor floor of Lion's Rest's hall in
    // Stormwind, wmo group 27400 at z 115.5, whose nearest polygon is the hall floor 17.5 yd below) gets no walk: every
    // navmesh path starts at that polygon under the floor (FARFROMPOLY_START) and the walk validator refuses it
    // below_ground, the flight leg refuses a start inside a building, and no mount is allowed indoors. A player there walks
    // the floor itself: along it to where the navmesh is, or to its edge and down a drop he survives. When every candidate
    // was refused and no polygon lies within FLOOR_EXIT_OFF_BOX_YD x FLOOR_EXIT_OFF_VERT_YD of the bot, the floor is walked
    // along FLOOR_EXIT_BEARINGS bearings (the target's first, then alternately either side of it), each judged by the walk
    // validator on the probed ground (FollowGround) up to FLOOR_EXIT_REACH_YD. A bearing's walked part is searched every
    // FLOOR_EXIT_SAMPLE_YD for a point on the navmesh (a polygon within FLOOR_EXIT_ON_BOX_YD x FLOOR_EXIT_ON_VERT_YD); a
    // bearing that ends at a ledge (the validator's Fall) gives a drop of at most FLOOR_EXIT_DROP_MAX_YD whose landing is
    // on the navmesh, or lies FLOOR_EXIT_GAIN_YD nearer a polygon than the bot does (the next call walks on from there). The
    // first point on the navmesh in bearing order is walked, else the landing nearest a polygon; the leg is an away leg
    // (Issue::AwayLeg) for the walk watchdogs. A bot on the navmesh, or with any accepted candidate, never reaches this.
    constexpr float FLOOR_EXIT_OFF_BOX_YD = 3.0f;
    // A polygon further below or above the bot than the walk validator's line tolerance (its Z_TOL_BELOW_YD) is another
    // floor's: the ledge round Lion's Rest's hall at z 103.8 has the hall floor's polygon 4.8 yd under it.
    constexpr float FLOOR_EXIT_OFF_VERT_YD = 2.5f;
    // The bot stands off the navmesh, though a polygon lies within the box above, when that polygon's closest point lies
    // more than FLOOR_EXIT_BESIDE_YD beside it (past the navmesh's erosion at a wall's foot) and more than
    // FLOOR_EXIT_LEDGE_YD (a step-up) below it.
    constexpr float FLOOR_EXIT_BESIDE_YD = 1.0f;
    constexpr float FLOOR_EXIT_LEDGE_YD = 1.0f;
    constexpr float FLOOR_EXIT_ON_BOX_YD = 1.5f;
    constexpr float FLOOR_EXIT_ON_VERT_YD = 2.0f;
    constexpr uint32 FLOOR_EXIT_BEARINGS = 16;
    constexpr float FLOOR_EXIT_REACH_YD = 40.0f;
    constexpr float FLOOR_EXIT_SAMPLE_YD = 2.0f;
    // A player's fall takes damage from 14.57 yd (Player::HandleFall); the drop stays under it.
    constexpr float FLOOR_EXIT_DROP_MAX_YD = 12.0f;
    // A bot on a closed navmesh island the target is off (the wider search covered it, SteerState::WideClosed) takes a
    // drop up to FLOOR_EXIT_ISLAND_DROP_MAX_YD (a fall from it costs a player about a fifth of its health) while its
    // health is at least FLOOR_EXIT_ISLAND_DROP_HP_PCT: the 98-polygon rock ledge at (3092.5, -1854.1, 35.7) over the
    // Restless Wetlands is left by a 15 yd drop to the ground the target stands on; the other way off it is the Hearthstone.
    constexpr float FLOOR_EXIT_ISLAND_DROP_MAX_YD = 25.0f;
    constexpr float FLOOR_EXIT_ISLAND_DROP_HP_PCT = 50.0f;
    // A landing (or a floor walk's point) on navmesh whose whole island (flooded up to this many polygons) does not hold
    // the target's polygon is a pit: the drops and walks off the Windyfin cliff top at (3084, -1850, 48) toward a Windyfin Windbringer 187432 land on the
    // 98-polygon rock ledge at (3080, -1854.6, 33.7) under the rock arch, with no walk off it.
    constexpr uint32 FLOOR_EXIT_PIT_POLYS = 512;
    constexpr float FLOOR_EXIT_GAIN_YD = 2.0f;
    constexpr float FLOOR_EXIT_ISLAND_YD = 20.0f;
    constexpr int FLOOR_EXIT_ISLAND_POLYS = 6;
    constexpr float FLOOR_EXIT_CLOSED_YD = 80.0f;    // the closed-island search's reach (FloorExitMesh)
    constexpr int FLOOR_EXIT_CLOSED_POLYS = 256;
    constexpr float LIQUID_POLY_STAND_YD = 4.0f;     // a bot within this of a navmesh liquid polygon stands in it
    constexpr float FLOOR_EXIT_LAND_PAST_YD = 0.5f;  // the landing is taken this far past the ledge (clear of its edge)
    // A closed island's drop lands where the navmesh reaches the target itself: its way ends this near it (3D).
    constexpr float FLOOR_EXIT_LAND_REACH_YD = 7.0f;
    constexpr float FLOOR_EXIT_NO_POLY_YD = 1000.0f; // the polygon distance of a point with none in the search box
    constexpr uint32 FLOOR_EXIT_RETRY_MS = 10000;    // a refused plan is not searched again sooner at the same spot
    constexpr float FLOOR_EXIT_RETRY_YD = 2.0f;
    // A bot on the bare terrain (the ADT grid) under a model floor on the navmesh no more than this far above
    // it stands inside the model (Shadowfang Keep: the terrain at (-146.6, 2177.85, 98.0) under the keep's floor at
    // 100.65): it rises onto that floor.
    constexpr float FLOOR_EXIT_RISE_YD = 3.0f;
    constexpr float FLOOR_EXIT_RISE_MIN_YD = 0.5f;
    constexpr float FLOOR_EXIT_TERRAIN_EPS_YD = 0.1f;

    struct FloorExitRefusal
    {
        uint32 MapId = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 UntilMs = 0;
    };
    std::unordered_map<ObjectGuid, FloorExitRefusal> FloorExitRefusals;   // under StateLock

    struct FloorExitPlan
    {
        Movement::PointsArray Path;     // the spline: the bot, the floor walk, and for a drop the ledge, over it, the landing
        char const* Kind = "";          // `walk` (a point on the navmesh on the floor) or `drop`
        bool OnMesh = false;            // the leg ends on the navmesh
        float PolyDist = FLOOR_EXIT_NO_POLY_YD;     // the leg end's distance to its nearest polygon
        int32 BearingDeg = 0;           // the bearing walked, relative to the target's
        float DropYd = 0.0f;
    };

    // The distance from (x, y, z) to the nearest polygon, growing box 3/10/25 yd (25 yd vertical); FLOOR_EXIT_NO_POLY_YD
    // when none.
    float FloorExitPolyDist(dtNavMeshQuery const* query, float x, float y, float z)
    {
        BotSteer::PolyHit const hit = BotSteer::NearestPoly(query, x, y, z, { 3.0f, 10.0f, 25.0f }, 25.0f);
        return hit.Found ? hit.Dist : FLOOR_EXIT_NO_POLY_YD;
    }

    // What the navmesh offers at (x, y, z): no polygon within box x vert, a polygon whose island is a scrap (fewer than
    // FLOOR_EXIT_ISLAND_POLYS polygons within FLOOR_EXIT_ISLAND_YD along the mesh, none of them FLOOR_EXIT_ISLAND_YD / 2
    // of walk away: the single polygon on the ledge round Lion's Rest's hall at z 105, which the watchdog's island
    // search reads as 1 node), or a polygon on a navmesh that goes on (usable).
    enum class FloorMesh { None, Island, Usable };
    FloorMesh FloorExitMesh(dtNavMeshQuery const* query, float x, float y, float z, float box, float vert, G3D::Vector3* nearest = nullptr)
    {
        dtQueryFilter filter;
        float const point[3] = { y, z, x };
        float const extents[3] = { box, vert, box };
        float closest[3] = { 0.0f, 0.0f, 0.0f };
        dtPolyRef ref = 0;
        if (!dtStatusSucceed(query->findNearestPoly(point, extents, &filter, &ref, closest)) || !ref)
            return FloorMesh::None;
        if (nearest)
            *nearest = G3D::Vector3(closest[2], closest[0], closest[1]);
        // Detour admits a polygon by its bounds; its closest point can lie further below than `vert` (the
        // polygon 4.7 yd under the bot on a slab of the Okril'lon camp, Blasted Lands): that polygon is another floor's.
        if (std::fabs(closest[1] - z) > vert)
            return FloorMesh::None;
        dtPolyRef polys[FLOOR_EXIT_ISLAND_POLYS];
        float cost[FLOOR_EXIT_ISLAND_POLYS];
        int count = 0;
        if (!dtStatusSucceed(query->findPolysAroundCircle(ref, closest, FLOOR_EXIT_ISLAND_YD, &filter, polys, nullptr, cost, &count, FLOOR_EXIT_ISLAND_POLYS)))
            return FloorMesh::Island;
        bool goesOn = count >= FLOOR_EXIT_ISLAND_POLYS;
        for (int i = 0; i < count && !goesOn; ++i)
            goesOn = cost[i] >= FLOOR_EXIT_ISLAND_YD * 0.5f;
        if (!goesOn)
            return FloorMesh::Island;
        // A closed piece of navmesh: every polygon it links to lies within FLOOR_EXIT_CLOSED_YD / 2 of walk though
        // the search may go out to FLOOR_EXIT_CLOSED_YD (the 17 polygons of the stair landing at (2754.6, -2486.9, 88.9) by
        // the Plaguewood building in Eastern Plaguelands, cut from the floor it runs on to: every path from it ends on it).
        std::vector<dtPolyRef> wide(FLOOR_EXIT_CLOSED_POLYS);
        std::vector<float> wideCost(FLOOR_EXIT_CLOSED_POLYS);
        int wideCount = 0;
        if (!dtStatusSucceed(query->findPolysAroundCircle(ref, closest, FLOOR_EXIT_CLOSED_YD, &filter, wide.data(), nullptr, wideCost.data(),
            &wideCount, FLOOR_EXIT_CLOSED_POLYS)) || wideCount >= FLOOR_EXIT_CLOSED_POLYS)
            return FloorMesh::Usable;
        for (int i = 0; i < wideCount; ++i)
            if (wideCost[i] >= FLOOR_EXIT_CLOSED_YD * 0.5f)
                return FloorMesh::Usable;
        return FloorMesh::Island;
    }

    bool FloorExitOnMesh(dtNavMeshQuery const* query, float x, float y, float z)
    {
        return FloorExitMesh(query, x, y, z, FLOOR_EXIT_ON_BOX_YD, FLOOR_EXIT_ON_VERT_YD) == FloorMesh::Usable;
    }

    // The bot stands off the navmesh (no polygon within FLOOR_EXIT_OFF_BOX_YD x FLOOR_EXIT_OFF_VERT_YD), on a scrap of it
    // (FloorExitMesh's Island), or - \a closedIsland - on a closed island the target is off, whatever its size.
    bool FloorExitApplies(Player* bot, dtNavMeshQuery const*& query, bool& onIsland, bool closedIsland)
    {
        if (bot->GetTransport() || bot->GetVehicle() || bot->IsFlying() || bot->IsInWater()
            || BotWalkValidator::CurrentMode() != BotWalkValidator::Mode::Enforce || !BotWalkValidator::AppliesTo(bot))
            return false;
        query = BotSteer::NavQuery(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY());
        if (!query)
            return false;
        float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
        G3D::Vector3 nearest;
        FloorMesh const mesh = FloorExitMesh(query, bx, by, bz, FLOOR_EXIT_OFF_BOX_YD, FLOOR_EXIT_OFF_VERT_YD, &nearest);
        // A bot on a ledge the navmesh does not have (the foot of a wall, a pedestal's rim) finds the floor's polygon
        // beside it and below it: it stands off the navmesh, and the way onto it is the drop off that ledge.
        if (mesh == FloorMesh::Usable && !closedIsland && std::hypot(nearest.x - bx, nearest.y - by) > FLOOR_EXIT_BESIDE_YD
            && bz - nearest.z > FLOOR_EXIT_LEDGE_YD)
        {
            onIsland = false;
            return true;
        }
        onIsland = mesh == FloorMesh::Island || (mesh == FloorMesh::Usable && closedIsland);
        return mesh != FloorMesh::Usable || closedIsland;
    }

    // DestNormal - the navmesh path from the bot to (x, y, z) was PATHFIND_NORMAL (the bot's own floor reaches the
    // destination; only the walk validator refused its line). A drop is then taken only when the path from its landing to
    // (x, y, z) is NORMAL too: the drop off the z 99.9 floor of Shadowfang Keep at (-146.6, 2177.85) toward the guide
    // point (-158.66, 2176.63, 102.19) lands on the z 91.9 floor below, whose every path toward the next point is
    // INCOMPLETE. Off a floor the navmesh has no polygon on every
    // landing is judged as before.
    // ClosedIsland - the bot stands on a closed navmesh island the target is off (SteerState::WideClosed): no walk along
    // it leaves it, so only a drop is planned, of up to FLOOR_EXIT_ISLAND_DROP_MAX_YD, onto the navmesh, and only to a
    // landing whose navmesh connects to (x, y, z).
    bool PlanFloorExit(Player* bot, dtNavMeshQuery const* query, bool onIsland, float x, float y, float z, bool destNormal, FloorExitPlan& plan,
        float& botPolyDist, std::string& tries, bool closedIsland)
    {
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
        botPolyDist = FloorExitPolyDist(query, bx, by, bz);
        // Buried under a model floor - the bot stands on the terrain grid with a model surface on the navmesh
        // within FLOOR_EXIT_RISE_YD over it (no walk leaves it: the floor's lip is at head height on every bearing).
        {
            float const grid = map->GetGridHeight(ps, bx, by);
            float const above = map->GetHeight(ps, bx, by, bz + FLOOR_EXIT_RISE_YD, true, FLOOR_EXIT_RISE_YD);
            if (std::fabs(bz - grid) <= FLOOR_EXIT_TERRAIN_EPS_YD && above > INVALID_HEIGHT && above - bz >= FLOOR_EXIT_RISE_MIN_YD
                && above - bz <= FLOOR_EXIT_RISE_YD && FloorExitOnMesh(query, bx, by, above))
            {
                plan.Path = { G3D::Vector3(bx, by, bz), G3D::Vector3(bx, by, above) };
                plan.Kind = "rise";
                plan.OnMesh = true;
                plan.PolyDist = 0.0f;
                plan.BearingDeg = 0;
                tries += Trinity::StringFormat("rise:{:.2f}", above - bz);
                return true;
            }
        }
        float const toTarget = std::atan2(y - by, x - bx);
        float const dropMax = closedIsland && bot->GetHealthPct() >= FLOOR_EXIT_ISLAND_DROP_HP_PCT
            ? FLOOR_EXIT_ISLAND_DROP_MAX_YD : FLOOR_EXIT_DROP_MAX_YD;
        // A point on navmesh whose whole island (up to FLOOR_EXIT_PIT_POLYS) does not hold the target's polygon.
        uint64 targetPoly = 0;
        bool targetPolyRead = false;
        auto pitPolys = [&](float px, float py, float pz) -> size_t
        {
            PathGenerator pit(bot);
            PathGenerator::IslandFlood const flood = pit.FloodIsland(G3D::Vector3(px, py, pz), FLOOR_EXIT_PIT_POLYS);
            if (!flood.Ran || !flood.Complete)
                return 0;
            if (!targetPolyRead)
            {
                targetPoly = pit.PolyOf(G3D::Vector3(x, y, z));
                targetPolyRead = true;
            }
            // In an instance the target's own closed part is a way only from its level: a ledge the target stranded itself on is not.
            if (flood.Polys.count(targetPoly) && (!map->IsDungeon()
                || BotFloorRules::ExitOntoPart(true, flood.Polys.count(pit.PolyOf(G3D::Vector3(bx, by, bz))) != 0, pz - bz)))
                return 0;
            return flood.Polys.size();
        };
        bool found = false;
        FloorExitPlan best;
        for (uint32 k = 0; k < FLOOR_EXIT_BEARINGS; ++k)
        {
            // 0, +1, -1, +2, -2, ... sectors from the target's bearing.
            int32 const sector = (k % 2) ? int32(k + 1) / 2 : -int32(k / 2);
            int32 const deg = sector * int32(360 / FLOOR_EXIT_BEARINGS);
            float const a = toTarget + float(deg) * float(M_PI) / 180.0f;
            float const ca = std::cos(a), sa = std::sin(a);
            BotWalkValidator::Options follow;
            follow.FollowGround = true;
            BotWalkValidator::Result const r = BotWalkValidator::Validate(bot,
                { G3D::Vector3(bx, by, bz), G3D::Vector3(bx + ca * FLOOR_EXIT_REACH_YD, by + sa * FLOOR_EXIT_REACH_YD, bz) }, follow);
            if (!r.Validated)
            {
                tries += Trinity::StringFormat("{}{}:unjudged", tries.empty() ? "" : " ", deg);
                return false;   // no ground under the bot that matches it (a hover): the fall handles it
            }
            float const walked = std::hypot(r.EndX - bx, r.EndY - by);
            tries += Trinity::StringFormat("{}{}:{}@{:.1f}", tries.empty() ? "" : " ", deg, BotWalkValidator::ReasonName(r.Why), walked);

            // A point of the walked part on the navmesh. On a closed island the points of the island itself are walked
            // past: the ground goes on where the navmesh does not join (a chase or a fight carried the bot onto the island
            // over that seam), and the first point on navmesh that reaches the target ends the walk.
            for (float s = FLOOR_EXIT_SAMPLE_YD; s <= walked + 0.01f; s += FLOOR_EXIT_SAMPLE_YD)
            {
                float const f = std::min(s, walked) / std::max(walked, 0.01f);
                float const px = bx + (r.EndX - bx) * f, py = by + (r.EndY - by) * f;
                float const lineZ = bz + (r.EndZ - bz) * f;
                float const pz = map->GetHeight(ps, px, py, lineZ + 1.5f, true, 5.0f);
                if (!(pz > INVALID_HEIGHT) || !FloorExitOnMesh(query, px, py, pz))
                    continue;
                if (size_t const pit = pitPolys(px, py, pz))
                {
                    if (closedIsland)
                        continue;
                    tries += Trinity::StringFormat("[mesh@{:.0f}:pit:{}]", s, pit);
                    break;
                }
                Movement::PointsArray const line = { G3D::Vector3(bx, by, bz), G3D::Vector3(px, py, pz) };
                BotWalkValidator::Result const w = BotWalkValidator::Validate(bot, line);
                if (w.Validated && !w.Ok())
                {
                    tries += Trinity::StringFormat("[walk@{:.0f}:{}]", s, BotWalkValidator::ReasonName(w.Why));
                    break;
                }
                plan.Path = line;
                plan.Kind = "walk";
                plan.OnMesh = true;
                plan.PolyDist = 0.0f;
                plan.BearingDeg = deg;
                tries += Trinity::StringFormat("[mesh@{:.0f}]", s);
                return true;
            }

            if (r.Why != BotWalkValidator::Reason::Fall)
                continue;
            // A ledge: the drop to the floor below, landed FLOOR_EXIT_LAND_PAST_YD past the edge when that floor goes on.
            float lx = r.X + ca * FLOOR_EXIT_LAND_PAST_YD, ly = r.Y + sa * FLOOR_EXIT_LAND_PAST_YD;
            float lz = map->GetHeight(ps, lx, ly, r.GroundZ + 1.0f, true, 3.0f);
            if (!(lz > INVALID_HEIGHT) || std::fabs(lz - r.GroundZ) > 1.0f)
            {
                lx = r.X;
                ly = r.Y;
                lz = r.GroundZ;
            }
            float const drop = r.EndZ - lz;
            if (drop > dropMax)
            {
                tries += Trinity::StringFormat("[drop:{:.1f}]", drop);
                continue;
            }
            // A landing on a scrap of navmesh is never taken: the ledge round Lion's Rest's hall at (-8789, 851, 105.6) is one
            // polygon walled in at knee height, a pit no bearing walks out of.
            FloorMesh const landMesh = FloorExitMesh(query, lx, ly, lz, FLOOR_EXIT_ON_BOX_YD, FLOOR_EXIT_ON_VERT_YD);
            if (landMesh == FloorMesh::Island)
            {
                tries += "[land:island]";
                continue;
            }
            bool const onMesh = landMesh == FloorMesh::Usable;
            if (closedIsland && !onMesh)
            {
                tries += "[land:off_mesh]";
                continue;
            }
            // Off the navmesh, the landing's own nearest polygon (PolyOf) is where the next floor exit leads.
            if (size_t const pit = pitPolys(lx, ly, lz))
            {
                tries += Trinity::StringFormat("[land:pit:{}]", pit);
                continue;
            }
            float const landDist = onMesh ? 0.0f : FloorExitPolyDist(query, lx, ly, lz);
            // Off the navmesh, a landing off it too is progress when it lies nearer a polygon; from a scrap of navmesh any
            // drop is (each one lands lower), the landing nearest a polygon first.
            if (!onMesh && !onIsland && !(landDist < botPolyDist - FLOOR_EXIT_GAIN_YD))
            {
                tries += Trinity::StringFormat("[land:{:.1f}/{:.1f}]", landDist, botPolyDist);
                continue;
            }
            // The walk to the ledge is the floor walk itself, judged again the same way (on the probed ground, along its
            // bearing: the walker's last point may lie a slide to the side) and launched on the floor's surface
            // (BuildSurfacePath). A line from the bot's z judged against the ground reads the floor's own lip as a wall (the
            // pit at (-8789, 848.5, 106.9) round Lion's Rest's hall: ledge_walk knee_hit on the one bearing out). The drop
            // leaves the ground, as a jump does: its line (over the edge at the floor's height, then straight down) must
            // clear the geometry at knee and head height - the walker's own rays would run from the ledge's lip to the
            // landing's ground through it.
            G3D::Vector3 const ledge(bx + ca * r.WalkedYd, by + sa * r.WalkedYd, r.EndZ);
            BotWalkValidator::Result const w = BotWalkValidator::Validate(bot, { G3D::Vector3(bx, by, bz), ledge }, follow);
            if (w.Validated && !w.Ok())
            {
                tries += Trinity::StringFormat("[ledge_walk:{}]", BotWalkValidator::ReasonName(w.Why));
                continue;
            }
            BotWalkValidator::Options jump;
            jump.FromPath = true;
            jump.Jump = true;
            BotWalkValidator::Result const j = BotWalkValidator::Validate(bot, { ledge, G3D::Vector3(lx, ly, r.EndZ), G3D::Vector3(lx, ly, lz) }, jump);
            if (j.Validated && !j.Ok())
            {
                tries += Trinity::StringFormat("[drop_line:{}@{}]", BotWalkValidator::ReasonName(j.Why), j.Segment);
                continue;
            }
            if (closedIsland)
            {
                // The landing lies on navmesh that reaches the target: not a lower part of the same island, nor another one.
                // The way's end lies at the target too (FLOOR_EXIT_LAND_REACH_YD): a target whose nearest allowed polygon is
                // another floor (the one under a pool its boss stands in) is "reached" on that floor, and a drop there
                // brings the bot no nearer the target than it stands.
                PathGenerator landPath(bot);
                landPath.CalculatePath(lx, ly, lz, x, y, z, false);
                if (landPath.GetPathType() != PATHFIND_NORMAL)
                {
                    Movement::PointsArray landWay;
                    PathGenerator::LongPathResult const lr = landPath.SearchLongPath(G3D::Vector3(lx, ly, lz), G3D::Vector3(x, y, z),
                        WIDE_WAY_LONG_NODES, WIDE_WAY_LONG_POLYS, nullptr, 0, &landWay);
                    if (!lr.Reached)
                    {
                        tries += Trinity::StringFormat("[land_unreached:{}:{:.1f}]", lr.Searched, drop);
                        continue;
                    }
                    float const landGap = landWay.empty() ? FLOOR_EXIT_NO_POLY_YD
                        : (landWay.back() - G3D::Vector3(x, y, z)).length();
                    if (landGap > FLOOR_EXIT_LAND_REACH_YD)
                    {
                        tries += Trinity::StringFormat("[land_no_gain:{:.1f}:{:.1f}]", landGap, drop);
                        continue;
                    }
                }
            }
            else if (destNormal)
            {
                PathGenerator landPath(bot);
                landPath.CalculatePath(lx, ly, lz, x, y, z, false);
                if (landPath.GetPathType() != PATHFIND_NORMAL)
                {
                    tries += Trinity::StringFormat("[land_path:{}:{:.1f}]", uint32(landPath.GetPathType()), drop);
                    continue;
                }
            }
            Movement::PointsArray line;
            BotSteer::BuildSurfacePath(map, ps, { G3D::Vector3(bx, by, bz), ledge }, line);
            if (line.size() < 2)
                line = { G3D::Vector3(bx, by, bz), ledge };
            line.push_back(G3D::Vector3(lx, ly, r.EndZ));
            line.push_back(G3D::Vector3(lx, ly, lz));
            tries += Trinity::StringFormat("[drop:{:.1f}:land:{:.1f}]", drop, landDist);
            if (found && !(landDist < best.PolyDist))
                continue;
            found = true;
            best.Path = line;
            best.Kind = "drop";
            best.OnMesh = onMesh;
            best.PolyDist = landDist;
            best.BearingDeg = deg;
            best.DropYd = drop;
            if (onMesh)
                break;  // the first landing on the navmesh in bearing order
        }
        if (found)
            plan = best;
        return found;
    }
}

uint32 BotSteer::LiftSnappedPathPoints(Map* map, PhaseShift const& phaseShift, Movement::PointsArray& pts)
{
    uint32 lifted = 0;
    for (size_t i = 1; i + 1 < pts.size(); ++i)
    {
        G3D::Vector3& p = pts[i];
        float const lineZ = 0.5f * (pts[i - 1].z + pts[i + 1].z);
        float const navZ = NavFloorZ(map, phaseShift, p.x, p.y, std::max(lineZ, p.z), 0.5f, 6.0f);
        if (!std::isfinite(navZ) || p.z >= navZ - SURFACE_STEP_UP_YD)
            continue;
        float const ground = map->GetHeight(phaseShift, p.x, p.y, navZ + 3.0f, true, 6.0f);
        p.z = (ground > INVALID_HEIGHT && std::fabs(ground - navZ) <= 3.0f) ? ground : navZ;
        ++lifted;
    }
    return lifted;
}

namespace
{
    /// The walk of a leg along \a way. A spline keeps the pace it was launched with: when the bot's run speed changes, what is left of the way
    /// is launched again at the new one.
    class LegGenerator : public GenericMovementGenerator
    {
        public:
            /// \a row: the leg's door-cut row, which lives as long as the leg can still be launched.
            LegGenerator(std::shared_ptr<Movement::PointsArray> way, std::shared_ptr<PendingDoorCut> row)
                : GenericMovementGenerator([way, row](Movement::MoveSplineInit& init) { init.MovebyPath(*way); }, POINT_MOTION_TYPE, 0), _way(way) { }

            void UnitSpeedChanged() override { AddFlag(MOVEMENTGENERATOR_FLAG_SPEED_UPDATE_PENDING); }

            bool Update(Unit* owner, uint32 diff) override
            {
                if (!owner || HasFlag(MOVEMENTGENERATOR_FLAG_FINALIZED) || !HasFlag(MOVEMENTGENERATOR_FLAG_SPEED_UPDATE_PENDING)
                    || owner->HasUnitState(UNIT_STATE_NOT_MOVE))
                    return GenericMovementGenerator::Update(owner, diff);
                RemoveFlag(MOVEMENTGENERATOR_FLAG_SPEED_UPDATE_PENDING);
                Movement::MoveSpline const& spline = *owner->movespline;
                constexpr float SAME_PACE_YD = 0.05f;
                if (spline.Finalized() || std::fabs(spline.Velocity() - owner->GetSpeed(MOVE_RUN)) < SAME_PACE_YD)
                    return GenericMovementGenerator::Update(owner, diff);
                Movement::Location const here = spline.ComputePosition();
                Movement::PointsArray rest = { G3D::Vector3(here.x, here.y, here.z) };
                for (std::size_t i = std::size_t(spline._currentSplineIdx()) + 1; i < spline.GetPathPoints().size(); ++i)
                    rest.push_back(spline.GetPathPoints()[i]);
                DropShortSegments(rest);
                if (rest.size() < 2 || (rest.size() == 2 && (rest[1] - rest[0]).length() < SPLINE_MIN_SEGMENT_YD))
                    return GenericMovementGenerator::Update(owner, diff);
                *_way = std::move(rest);
                return GenericMovementGenerator::Initialize(owner);
            }

        private:
            std::shared_ptr<Movement::PointsArray> _way;
    };
}

// BotSteer::MoveTo: the strategies it runs in order. Each stage returns true to end the call (Done sets the call's result)
// and false to continue with the next; the locals the stages share are the members of SteerRun and SteerPlan.
namespace BotSteer
{
namespace
{
struct SteerRun
{
    SteerRun(Player* b, float px_, float py_, float pz_, char const* c, BotSteer::Issue* i, float s, bool sp)
        : bot(b), x(px_), y(py_), z(pz_), caller(c), issue(i), sameTargetYd(s), straightPath(sp) { }

    Player* bot;
    float x, y, z;
    char const* caller;
    BotSteer::Issue* issue;
    float sameTargetYd;
    bool straightPath;
    bool result = false;
    ObjectGuid guid;
    SteerState st;
    uint32 now = 0;
    bool events = false;
    MotionMaster* motion = nullptr;
    bool pointRunning = false;
    bool sameTarget = false;
    bool airRunning = false;
    float bx = 0.0f, by = 0.0f, bz = 0.0f, d2 = 0.0f;

    bool Done(bool r)
    {
        result = r;
        return true;
    }

    bool HoldTaxi()
    {
        // IsInFlight is the taxi ride (UNIT_STATE_IN_FLIGHT, set only by FlightPathMovementGenerator), not the
        // bot's own flying mount (IsFlying, MOVEMENTFLAG_FLYING), which steers as usual. The taxi moves the bot: nothing
        // is issued and no steer state is touched, so the first call after landing plans fresh from where the bot stands.
        if (bot->IsInFlight())
        {
            bool first;
            {
                std::lock_guard<std::mutex> lock(StateLock);
                first = InFlightHeld.insert(bot->GetGUID()).second;
            }
            if (first && sBotEventLog->Enabled())
                BotEvent("Travel", "steer", "hold").Bot(bot).Str("caller", caller)
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Str("why", "in_flight").Emit();
            return Done(false);
        }
        {
            std::lock_guard<std::mutex> lock(StateLock);
            if (!InFlightHeld.empty())
                InFlightHeld.erase(bot->GetGUID());
        }
        return false;
    }

    bool HoldSpellFlight()
    {
        // A spell-driven flight (a knockback's arc, a vehicle's seat or exit move: an EFFECT_MOTION_TYPE generator
        // at MOTION_PRIORITY_HIGHEST) moves the bot as the client would; nothing is issued under it. A leg issued mid-air is
        // queued behind the flight and runs when it ends: the Ultrasafe Personnel Launcher's 77393 arc passed 27 yd over the
        // slope, the hover fall to (-5466, -646) was queued, and the bot fell back 360 yd to the launcher after landing.
        // A charge or a rush (a POINT_MOTION_TYPE generator with UNIT_STATE_CHARGING) is the same: a leg planned as it sets out would lead
        // the bot from where it lands back to the leg's first corner.
        if (MovementGenerator const* const top = bot->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            top && top->Priority == MOTION_PRIORITY_HIGHEST && (top->GetMovementGeneratorType() == EFFECT_MOTION_TYPE
                || (top->BaseUnitState & UNIT_STATE_CHARGING)) && !top->HasFlag(MOVEMENTGENERATOR_FLAG_FINALIZED))
            return Done(false);
        return false;
    }

    bool LoadState()
    {
        // A finished landing air leg clears FLYING before this call decides how to steer.
        NoteAirLanding(bot);

        // A walk across an engaged encounter's no-go disk goes round it.
        BotEncounter::DetourFor(bot, x, y, z);

        guid = bot->GetGUID();
        {
            std::lock_guard<std::mutex> lock(StateLock);
            st = States[guid];
        }
        // A far walk to a drop link's foot aims at the link's near mouth; a flight to the foot (an air leg, a flying bot) keeps
        // its own target.
        if (!st.AirLeg && !bot->IsFlying())
            AimAtDropMouth(bot, x, y, z);

        now = getMSTime();
        events = sBotEventLog->Enabled();
        motion = bot->GetMotionMaster();

        // Judge a pending steer nav-link hop (NavLinkPendingHops), one outcome row, then forget it.
        {
            NavLinkPending done;
            char const* result = nullptr;
            float distance = 0.0f;
            {
                std::lock_guard<std::mutex> lock(StateLock);
                auto const it = NavLinkPendingHops.find(guid);
                if (it != NavLinkPendingHops.end())
                {
                    distance = bot->GetExactDist(it->second.FarX, it->second.FarY, it->second.FarZ);
                    if (distance <= NAV_LINK_ARRIVE_YD)
                        result = "crossed";
                    else if (getMSTimeDiff(it->second.HopMs, now) >= NAV_LINK_COOLDOWN_MS)
                        result = "timed_out";
                    if (result)
                    {
                        done = std::move(it->second);
                        NavLinkPendingHops.erase(it);
                    }
                }
            }
            if (result && events)
                NavLinkCrossRow(bot, done, result, distance).Emit();
        }
        pointRunning = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
            && !bot->movespline->Finalized();
        // The same target: within sameTargetYd horizontally and on the same floor (BotTravelMgr::SameTarget) - the same x, y
        // re-aimed to another floor's z is a new target, planned afresh.
        sameTarget = st.Has && BotTravelMgr::SameTarget(st.DstX, st.DstY, st.DstZ, x, y, z, sameTargetYd);
        // An air leg is a launched spline (EFFECT_MOTION_TYPE), held to the same-target rule as a point movement.
        airRunning = st.AirLeg && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == EFFECT_MOTION_TYPE
            && !bot->movespline->Finalized();
        return false;
    }

    bool BreakTurningRoot()
    {
        // A root that breaks when the character turns (the NPE ship's "Attention!", cast by the
        // tutorial start) is broken the way a player breaks it: by turning toward where it goes.
        // A bot has no client sending facing changes, and no walk launches while it is rooted.
        if (bot->HasUnitState(UNIT_STATE_ROOT) && bot->HasInterruptFlag(SpellAuraInterruptFlags::Turning))
        {
            if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FACE_MOTION_TYPE && !bot->movespline->Finalized())
                return Done(false);
            float facing = bot->GetAbsoluteAngle(x, y);
            float const turn = Position::NormalizeOrientation(facing - bot->GetOrientation());   // [0, 2pi)
            if (turn < 0.1f || turn > 2.0f * float(M_PI) - 0.1f)
                facing = Position::NormalizeOrientation(facing + 0.5f);   // already facing it: any turn breaks the root
            motion->MoveFace(facing);
            if (events)
                BotEvent("Travel", "steer", "turn").Bot(bot).Str("caller", caller)
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("from_o", bot->GetOrientation()).Real("to_o", facing)
                    .Str("why", "root_breaks_on_turning").Emit();
            return Done(false);
        }
        return false;
    }

    bool WalkTransportDeck()
    {
        // A bot riding a transport walks the deck in a straight line: the navmesh under a moving
        // ship is the sea (no path starts there), and the spline is launched in the transport's
        // frame, so the target is compared as a transport-local offset (its world position moves
        // with the ship every tick).
        if (TransportBase const* const transport = bot->GetTransport())
        {
            Position const local = transport->GetPositionOffsetTo(Position(x, y, z));
            bool const sameDeckTarget = st.Has && st.OnDeck && std::hypot(st.DstX - local.GetPositionX(), st.DstY - local.GetPositionY()) <= 1.0f;
            if (sameDeckTarget && pointRunning)
                return Done(false);
            st = SteerState();
            st.Has = true;
            st.OnDeck = true;
            st.DstX = local.GetPositionX();
            st.DstY = local.GetPositionY();
            st.DstZ = local.GetPositionZ();
            st.DstShortcut = "transport_deck";
            ++st.Legs;
            {
                // The straight move ends before a closed door it would cross.
                float cx = x, cy = y, cz = z;
                if (BotDoorRows::CutBotPoint(bot, cx, cy, cz, "transport_deck") != 2)
                    motion->MovePoint(0, cx, cy, cz, false);
            }
            if (events)
                BotEvent("Travel", "steer", "leg").Bot(bot).Str("caller", caller)
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
                    .Real("leg_x", x).Real("leg_y", y).Real("leg_z", z)
                    .Int("turn_deg", 0).UInt("leg", st.Legs).Bool("far", false).Real("d2", bot->GetExactDist2d(x, y))
                    .UInt("path_type", uint32(PATHFIND_NOT_USING_PATH)).UInt("points", 2).Real("path_len", bot->GetExactDist(x, y, z))
                    .Str("leg_cause", "transport_deck").Str("dst_shortcut", "transport_deck")
                    .Real("local_x", local.GetPositionX()).Real("local_y", local.GetPositionY()).Real("local_z", local.GetPositionZ())
                    .Bool("same_target", sameDeckTarget).Bool("point_was_running", pointRunning)
                    .Bool("spline_launched", !bot->movespline->Finalized()).Bool("rooted", bot->HasUnitState(UNIT_STATE_ROOT))
                    .Bool("not_move", bot->HasUnitState(UNIT_STATE_NOT_MOVE)).Emit();
            if (issue)
            {
                issue->Issued = true;
                issue->X = x;
                issue->Y = y;
                issue->Z = z;
                issue->DstShortcut = "transport_deck";
            }
            {
                std::lock_guard<std::mutex> lock(StateLock);
                BlockedRuns.erase(guid);
                States[guid] = st;
            }
            return Done(true);
        }
        return false;
    }

    bool HoldFall()
    {
        // The fall launched below runs until the bot lands; nothing steers from mid-air.
        if (st.Falling)
        {
            if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == EFFECT_MOTION_TYPE && !bot->movespline->Finalized())
                return Done(false);
            st.Falling = false;
        }
        return false;
    }

    bool Retarget()
    {
        if (sameTarget)
        {
            if (issue)
                issue->DstShortcut = st.DstShortcut ? st.DstShortcut : "none";
            // A direct walk is never re-issued while it runs (the MoveToArriving rule); a horizon leg
            // hands over to the next one when it ended or the bot is within LEG_REPLAN_YD of its point.
            // A point walk held by a cast (the PointMovementGenerator waits, its spline Finalized) is not re-issued:
            // the generator relaunches the walk on its first update after the hold, and a MovePoint every update restarts it.
            if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && bot->movespline->Finalized()
                && (bot->HasUnitState(UNIT_STATE_NOT_MOVE) || bot->IsMovementPreventedByCasting()))
                return Done(false);
            // A bot standing within 0.5 yd of the target it was already steering to has arrived; with no walk running,
            // a leg of no length is not planned again every update (follow_stop_anchor re-issued one per tick at the anchor's spot).
            if (!pointRunning && !airRunning && bot->GetExactDist2d(x, y) <= 0.5f && std::fabs(bot->GetPositionZ() - z) <= 3.0f)
                return Done(false);
            bool const shortLegDue = !st.LegIsFar && (st.LegPathType & PATHFIND_SHORT) && getMSTimeDiff(st.LegIssuedMs, now) >= SHORT_LEG_REPLAN_MS;
            if ((pointRunning || airRunning) && !shortLegDue && (!st.LegIsFar || bot->GetExactDist2d(st.LegX, st.LegY) > LEG_REPLAN_YD))
                return Done(false);
            // A watched leg that has ended with the bot still where it was launched never ran (the core refused its
            // spline, or the walk did not start); re-planned at once it is launched again every tick, without end. The next
            // leg is the navmesh walk (MovePoint); when that one did not run either, the target is blocked for
            // BLOCKED_RETRY_MS (one Travel.steer.blocked per BLOCKED_EMIT_MS). The leg is judged only once its generator is gone:
            // a point generator still on top is waiting for the MotionMaster's next update to initialize (a second call in the
            // same tick) or held by a cast, not dead.
            if (st.LegWatch && !pointRunning && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
            {
                st.LegWatch = false;
                if (bot->GetExactDist(st.LegFromX, st.LegFromY, st.LegFromZ) <= DEAD_LEG_YD
                    && std::hypot(st.LegX - st.LegFromX, st.LegY - st.LegFromY) > DEAD_LEG_YD)
                {
                    if (++st.DeadLegs >= 2)
                    {
                        if (issue)
                            issue->Blocked = true;
                        st.BlockedUntilMs = now + BLOCKED_RETRY_MS;
                        if (BlockedEmitDue(bot->GetGUID(), now))
                        {
                            if (events)
                                BotEvent("Travel", "steer", "blocked").Bot(bot).Str("caller", caller)
                                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("d2", bot->GetExactDist2d(x, y)).UInt("legs", st.Legs)
                                    .Str("tries", "dead_leg").UInt("dead_legs", st.DeadLegs)
                                    .Real("leg_x", st.LegX).Real("leg_y", st.LegY).Real("leg_z", st.LegZ)
                                    .Bool("flying", bot->IsFlying()).Bool("can_fly", bot->CanFly()).Bool("swimming", bot->IsInWater()).Emit();
                        }
                        std::lock_guard<std::mutex> lock(StateLock);
                        States[guid] = st;
                        return Done(false);
                    }
                }
                else
                    st.DeadLegs = 0;
            }
            if (st.BlockedUntilMs && now < st.BlockedUntilMs)
                return Done(false);
        }
        else
        {
            // A target that moved a few yards (a follower's anchor walking in its mouth) keeps the wider search's
            // way: re-searched every tick, its 8192-node search ran once per update for each follower.
            SteerState const old = st;
            st = SteerState();
            st.Has = true;
            if (old.Has && old.WideHas && std::hypot(old.DstX - x, old.DstY - y) <= WIDE_KEEP_TARGET_YD
                && std::fabs(old.DstZ - z) <= WIDE_KEEP_TARGET_YD)
            {
                st.WideHas = old.WideHas;
                st.WideActive = old.WideActive;
                st.WideX = old.WideX;
                st.WideY = old.WideY;
                st.WideZ = old.WideZ;
                st.WideMs = old.WideMs;
                st.WideSearched = old.WideSearched;
                st.WideClosed = old.WideClosed;
                st.WidePath = old.WidePath;
            }
            if (old.Has && !old.AvoidPolys.empty() && old.AvoidMapId == bot->GetMapId()
                && std::hypot(old.DstX - x, old.DstY - y) <= WIDE_KEEP_TARGET_YD && std::fabs(old.DstZ - z) <= WIDE_KEEP_TARGET_YD)
            {
                st.AvoidMapId = old.AvoidMapId;
                st.AvoidPolys = old.AvoidPolys;
            }
        }
        // A moving chase target keeps its steering state but steers to where the target is now.
        st.DstX = x;
        st.DstY = y;
        st.DstZ = z;

        bx = bot->GetPositionX();
        by = bot->GetPositionY();
        bz = bot->GetPositionZ();
        d2 = std::hypot(x - bx, y - by);
        return false;
    }

    bool AirLeg()
    {
        // A flying bot (no transport, no vehicle) steers on an air leg, before any PathGenerator call: PathGenerator
        // answers NOPATH for a player with no polygon under it, and near the ground its two-point line is not checked
        // against the terrain. The leg ends at the target, or STEER_HORIZON_YD (2D) along the line to it, kept
        // AIR_CLEARANCE_YD above the surface there. The direct line is flown when it is clear (AirRefusal), else
        // PlanFlightLine's climb/cruise/descend; a horizon leg of the cruise ends at the cruise height.
        if (bot->IsFlying() && !bot->GetTransport() && !bot->GetVehicle())
        {
            Map* const map = bot->GetMap();
            PhaseShift const& ps = bot->GetPhaseShift();
            if (!st.DstShortcut)
                st.DstShortcut = "air";
            bool const far = d2 > STEER_HORIZON_YD;
            float ex = x, ey = y, ez = z;
            if (far)
            {
                float const f = STEER_HORIZON_YD / d2;
                ex = bx + (x - bx) * f;
                ey = by + (y - by) * f;
                ez = bz + (z - bz) * f;
                float const surface = AirSurface(map, ps, ex, ey, ez);
                if (surface > INVALID_HEIGHT)
                    ez = std::max(ez, surface + AIR_CLEARANCE_YD + 1.0f);
            }
            bool const groundTarget = !far && AirOnSurface(map, ps, x, y, z);
            G3D::Vector3 const from(bx, by, bz);
            // One air try to the leg end (lx, ly, lz): the direct line (AirFlare, clearance) else the cruise. lz is the cruise
            // height after a far cruise. Returns the leg cause, empty `outPath` and a refusal in `triesOut` when neither holds.
            auto const tryAir = [&](float lx, float ly, float& lz, bool gt, bool farLeg, std::string& triesOut, float& clearOut,
                Movement::PointsArray& outPath) -> char const*
            {
                // No air leg lands inside a building or on top of one (a roof over a room, a doorway's arch).
                if (gt && IndoorColumn(map, ps, lx, ly, lz))
                {
                    triesOut += "air:indoors";
                    return nullptr;
                }
                {
                    Movement::PointsArray line = { from };
                    G3D::Vector3 flare;
                    if (!farLeg && AirFlare(bot, from, lx, ly, lz, gt, flare))
                        line.push_back(flare);
                    line.emplace_back(lx, ly, lz);
                    std::string const why = AirRefusal(bot, line, true, gt, lx, ly, clearOut);
                    if (why.empty())
                    {
                        outPath = std::move(line);
                        return "air";
                    }
                    triesOut += "air:" + why;
                }
                if (std::hypot(lx - bx, ly - by) < 1.0f)
                {
                    triesOut += " cruise:vertical";
                    return nullptr;
                }
                BotTravelMgr::FlightPlan const plan = sBotTravelMgr->PlanFlightLine(bot, lx, ly, lz);
                if (!plan.Ok)
                {
                    triesOut += " cruise:" + plan.Refusal;
                    return nullptr;
                }
                Movement::PointsArray line(plan.Path.begin(), plan.Path.end());
                if (farLeg)
                {
                    // The next leg starts at the cruise height, not after a descent to the horizon point.
                    line = { line[0], line[1], G3D::Vector3(lx, ly, plan.Cruise) };
                    lz = plan.Cruise;
                }
                else
                {
                    G3D::Vector3 flare;
                    if (AirFlare(bot, line[line.size() - 2], lx, ly, lz, gt, flare))
                        line.insert(line.end() - 1, flare);
                }
                std::string const why = AirRefusal(bot, line, false, gt, lx, ly, clearOut);
                if (why.empty())
                {
                    outPath = std::move(line);
                    return "air_cruise";
                }
                triesOut += " cruise:" + why;
                return nullptr;
            };

            std::string tries;
            float minClear = 0.0f;
            Movement::PointsArray path;
            char const* legCause = tryAir(ex, ey, ez, groundTarget, far, tries, minClear, path);

            // A ground target under a model (a roof, a porch, a canopy) is refused on its last stretch both ways.
            // Land in the open near it and walk in: rings of candidates, the bot's side first, each open from above at the
            // target's level, with a NORMAL walk to the target (or an INCOMPLETE one ending within NEAR_LAND_GAP_YD of it),
            // then flown the same two ways.
            NearLanding near;
            if (!legCause && !far && groundTarget)
            {
                near.Searched = true;
                float const toBot = std::atan2(by - y, bx - x);
                struct Cand { float Ring, Off, Angle; };
                std::vector<Cand> cands;
                for (float ring : { 6.0f, 10.0f, 15.0f, 20.0f, 30.0f, 40.0f })
                    for (int i = 0; i < 12; ++i)
                    {
                        float const ang = toBot + float(i) * float(M_PI) / 6.0f;
                        float off = std::fmod(float(i) * float(M_PI) / 6.0f, 2.0f * float(M_PI));
                        if (off > float(M_PI))
                            off = 2.0f * float(M_PI) - off;
                        cands.push_back({ ring, off, ang });
                    }
                std::stable_sort(cands.begin(), cands.end(), [](Cand const& l, Cand const& r)
                {
                    return l.Ring != r.Ring ? l.Ring < r.Ring : l.Off < r.Off;
                });
                uint32 pathCalls = 0;
                std::map<std::string, uint32> refused;
                for (Cand const& c : cands)
                {
                    ++near.Judged;
                    float const cx = x + std::cos(c.Angle) * c.Ring;
                    float const cy = y + std::sin(c.Angle) * c.Ring;
                    float const top = TopSurface(map, ps, cx, cy, z);
                    if (!(top > INVALID_HEIGHT))
                    {
                        ++refused["nosurface"];
                        continue;
                    }
                    float const floor = map->GetHeight(ps, cx, cy, top + AIR_LAND_YD, true, MAX_FALL_DISTANCE);
                    if (!(floor > INVALID_HEIGHT) || std::fabs(top - floor) > 1.0f)
                    {
                        ++refused["roof"];
                        continue;
                    }
                    LiquidData liquid;
                    if (map->GetLiquidStatus(ps, cx, cy, top, {}, &liquid) != LIQUID_MAP_NO_WATER)
                    {
                        ++refused["water"];
                        continue;
                    }
                    float const cz = top + AIR_UNDER_YD;
                    if (std::fabs(cz - z) > NEAR_LAND_DZ_YD)
                    {
                        ++refused["height"];   // a neighbouring roof or a hill, not the target's own level
                        continue;
                    }
                    if (IndoorColumn(map, ps, cx, cy, cz))
                    {
                        ++refused["indoors"];  // a building's roof or ledge over a room
                        continue;
                    }
                    if (!NearestPoly(NavQuery(map, ps, cx, cy), cx, cy, cz, { 2.0f }, 3.0f).Found)
                    {
                        ++refused["nopoly"];
                        continue;
                    }
                    if (pathCalls >= NEAR_LAND_PATH_CALLS)
                    {
                        ++refused["budget"];
                        continue;
                    }
                    ++pathCalls;
                    PathGenerator walk(bot);
                    walk.CalculatePath(cx, cy, cz, x, y, z, false);
                    uint32 const type = walk.GetPathType();
                    // A NORMAL walk, or an INCOMPLETE one the ground branch walks too: a target on a poly the mesh joins only
                    // a few yards off (a porch's lower step) ends its corridor there. Never a shortcut or a straight tail.
                    bool const incomplete = (type & PATHFIND_INCOMPLETE) != 0;
                    if ((!(type & PATHFIND_NORMAL) && !incomplete) || (type & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH | PATHFIND_FARFROMPOLY))
                        || StraightTail(walk))
                    {
                        ++refused[Trinity::StringFormat("path{:x}", uint32(type))];
                        continue;
                    }
                    // An INCOMPLETE walk reaches the target the way the moveto arrives (BotTravelMgr::InReach): its end
                    // within NEAR_LAND_GAP_YD in 2D and on the target's floor (PointOnTargetFloor), never 3D alone.
                    G3D::Vector3 const walkEnd = walk.GetPath().empty() ? G3D::Vector3(cx, cy, cz) : walk.GetPath().back();
                    bool const reaches = incomplete
                        ? std::hypot(walkEnd.x - x, walkEnd.y - y) <= NEAR_LAND_GAP_YD && BotTravelMgr::PointOnTargetFloor(map, ps, walkEnd.z, x, y, z)
                        : PathGap(walk, x, y, z) <= 2.0f;
                    if (!reaches)
                    {
                        ++refused["gap"];
                        continue;
                    }
                    float const walkLen = walk.GetPathLength();
                    if (walkLen > 2.0f * c.Ring + 20.0f)
                    {
                        ++refused["long"];
                        continue;
                    }
                    std::string candTries;
                    float candClear = 0.0f;
                    float lz = cz;
                    Movement::PointsArray candPath;
                    if (char const* cause = tryAir(cx, cy, lz, true, false, candTries, candClear, candPath))
                    {
                        legCause = "air_land_near";
                        (void)cause;
                        path = std::move(candPath);
                        minClear = candClear;
                        tries += " near:" + candTries;
                        near.Found = true;
                        near.X = cx;
                        near.Y = cy;
                        near.Z = cz;
                        near.Ring = c.Ring;
                        near.WalkLen = walkLen;
                        break;
                    }
                    ++refused["fly"];
                }
                for (auto const& [reason, count] : refused)
                    near.Refusals += (near.Refusals.empty() ? "" : ",") + reason + "=" + std::to_string(count);
                if (!near.Found)
                    tries += " near:" + (near.Refusals.empty() ? std::string("none") : near.Refusals);
            }
            if (issue)
                issue->DstShortcut = st.DstShortcut;

            if (!legCause)
            {
                st.BlockedUntilMs = now + BLOCKED_RETRY_MS;
                if (BlockedEmitDue(bot->GetGUID(), now))
                {
                    if (events)
                        BotEvent("Travel", "steer", "blocked").Bot(bot).Str("caller", caller)
                            .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("d2", d2)
                            .UInt("legs", st.Legs).Str("dst_shortcut", st.DstShortcut).Str("tries", tries)
                            .UInt("walk_judged", 0).UInt("walk_rejected", 0).Real("walk_us", 0.0)
                            .Real("leg_x", ex).Real("leg_y", ey).Real("leg_z", ez).Real("x", bx).Real("y", by).Real("z", bz)
                            .Bool("flying", true).Bool("can_fly", bot->CanFly()).Bool("swimming", bot->IsInWater()).Emit();
                }
                std::lock_guard<std::mutex> lock(StateLock);
                States[guid] = st;
                return Done(false);
            }

            G3D::Vector3 const end = path.back();
            bool const land = AirOnSurface(map, ps, end.x, end.y, end.z);
            float const flySpeed = std::max(sBotConfig->Travel.Flight.Speed, 0.5f);
            float const pathLen = BotSteer::PathLength(path);
            uint32 const points = uint32(path.size());
            // The air leg ends before a closed door it would cross.
            Movement::PointsArray airPath = path;
            // And keeps no segment the core's spline check refuses.
            if (BotDoorRows::CutBotMove(bot, airPath, "air_leg") != 2)
            {
                DropShortSegments(airPath);
                motion->LaunchMoveSpline([airPath, flySpeed](Movement::MoveSplineInit& init)
                {
                    init.MovebyPath(airPath);
                    init.SetFly();
                    init.SetVelocity(flySpeed);
                }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
            }

            st.BlockedUntilMs = 0;
            st.LegIsFar = far;
            st.LegX = end.x;
            st.LegY = end.y;
            st.LegZ = end.z;
            st.TurnDeg = 0;
            st.LegPathType = 0;
            st.LegIssuedMs = now;
            st.LegWatch = false;
            st.AirLeg = true;
            st.AirLand = land;
            st.AirEndX = end.x;
            st.AirEndY = end.y;
            st.AirEndZ = end.z;
            ++st.Legs;

            if (events)
            {
                BotEvent ev("Travel", "steer", "leg");
                ev.Bot(bot).Str("caller", caller)
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
                    .Real("leg_x", end.x).Real("leg_y", end.y).Real("leg_z", end.z)
                    .Int("turn_deg", 0).UInt("leg", st.Legs).Bool("far", far).Real("d2", d2)
                    .UInt("path_type", 0).UInt("points", points).Real("path_len", pathLen)
                    .Str("leg_cause", legCause).Str("dst_shortcut", st.DstShortcut)
                    .Str("walk", "skip").UInt("walk_judged", 0).UInt("walk_rejected", 0).Real("walk_us", 0.0)
                    .Str("air_tries", tries).Real("min_clearance", minClear).Bool("land", land).Bool("ground_target", groundTarget)
                    .Real("speed", flySpeed).Real("x", bx).Real("y", by).Real("z", bz)
                    .Bool("can_fly", bot->CanFly()).Bool("flying", true)
                    .Bool("in_water", bot->IsInWater()).Bool("swimming", bot->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING));
                if (near.Found)
                    ev.Real("near_x", near.X).Real("near_y", near.Y).Real("near_z", near.Z).Real("near_ring", near.Ring)
                        .Real("near_walk_len", near.WalkLen).UInt("near_judged", near.Judged).Str("near_refused", near.Refusals);
                ev.Emit();
            }

            if (issue)
            {
                issue->Issued = true;
                issue->X = end.x;
                issue->Y = end.y;
                issue->Z = end.z;
                issue->Leg = far || near.Found;   // a landing point near the target is a leg point, not the target
            }

            std::lock_guard<std::mutex> lock(StateLock);
            BlockedRuns.erase(guid);
            if (land)
                AirLandings[guid] = end;
            else
                AirLandings.erase(guid);
            PendingAirLandings.store(AirLandings.size(), std::memory_order_relaxed);
            States[guid] = st;
            return Done(true);
        }
        return false;
    }

    bool FallToGround()
    {
        // A bot has no client to apply gravity: one saved or left in mid-air (a dismount, a flight that ended
        // above ground, CAN_FLY without FLYING) hovers there, off the navmesh, so no path starts from it. It
        // falls first, as a player would, and steers from the ground. The probe starts FALL_PROBE_LIFT_YD above the
        // bot: on a ramp the bot's (navmesh) z lies under the collision surface, and a ray from there passes through
        // the ramp to the floor below it.
        // A bot standing on a navmesh liquid polygon the server reads no liquid under (LiquidPolyAt: the venom surface of The
        // Twin Fangs' pool over a collision floor 22 yd lower) stands on that surface and does not fall.
        if (!bot->GetTransport() && !bot->IsFlying() && !bot->IsInWater()
            && !LiquidPolyAt(bot->GetMap(), bot->GetPhaseShift(), bx, by, bz, LIQUID_POLY_STAND_YD))
        {
            float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bx, by, bz + FALL_PROBE_LIFT_YD, true, MAX_FALL_DISTANCE);
            // Over water the fall ends on the surface, as a player's does (he floats and swims): a bot standing on
            // the surface (liquid status WATER_WALK, which IsInWater() does not count) is not dropped to the bed,
            // from where a straight leg climbs the bank through the terrain.
            LiquidData liquid;
            ZLiquidStatus const liquidStatus = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bx, by, bz, {}, &liquid,
                bot->GetCollisionHeight());
            bool const overWater = liquidStatus != LIQUID_MAP_NO_WATER && ground > INVALID_HEIGHT && liquid.level > ground;
            float const land = overWater ? liquid.level : ground;
            // A hover between FALL_OFFMESH_MIN_YD and FALL_MIN_YD falls when no walk starts from there: PathGenerator flags
            // FARFROMPOLY_START (the nearest polygon is more than 7 yd away), which Walkable refuses. Closer to the mesh the
            // path starts from the polygon below and the walk carries the bot down; a bot on a ramp, bridge or model surface
            // reads that surface as its ground and stays. Asked only inside that height band.
            bool offMesh = false;
            // A floor a body's width away holds the bot whichever fall would be next: every kind asks it first.
            bool const above = ground > INVALID_HEIGHT && bz - land > (overWater ? WATER_HOVER_YD : FALL_OFFMESH_MIN_YD);
            bool const held = above && OnFloorSeam(bot->GetMap(), bot->GetPhaseShift(), bx, by, bz, overWater ? liquid.level : INVALID_HEIGHT);
            bool const hover = above && !held && bz - land > FALL_MIN_YD;
            // Over water nothing holds the bot above the liquid (the ground under it lies below the surface): a bot left
            // higher than WATER_HOVER_YD (a knockback that ended over a lake) falls to the surface, where it can dive. The
            // surface polygon lies within PathGenerator's 7 yd, so the off-mesh probe does not see this hover.
            bool const waterHover = !hover && !held && overWater && bz - land > WATER_HOVER_YD;
            if (above && !held && !hover && !waterHover && bz - land > FALL_OFFMESH_MIN_YD)
            {
                PathGenerator probe(bot);
                probe.CalculatePath(x, y, z, false);
                offMesh = (probe.GetPathType() & PATHFIND_FARFROMPOLY_START) != 0;
            }
            // Feet on a surface the bot cannot stand on (the underside of a floor slab, the inside of a model: the
            // revive point at (-11058.65, -3488.50, 69.81) under a slab of the Okril'lon camp, Blasted Lands, 4.86 yd over the
            // navmesh) with the navmesh's floor under it and none at its own height. The probe above starts over the slab and
            // reads its top as the ground, and every path starts on the polygon below, whose first segment the walk validator
            // refuses as a fall: the bot falls to that floor first, as a player would. A bot on the navmesh (a ramp, a stair
            // whose treads lie over the mesh) never reaches the vmap probes.
            float unstood = std::numeric_limits<float>::quiet_NaN();
            if (!hover && !offMesh && !waterHover)
            {
                BotSteer::PolyHit const below = NearestPoly(NavQuery(bot->GetMap(), bot->GetPhaseShift(), bx, by), bx, by, bz,
                    { UNSTOOD_POLY_BOX_YD }, UNSTOOD_DROP_MAX_YD);
                if (below.Found && bz - below.Z > UNSTOOD_OFF_MESH_YD)
                {
                    float const floor = UnstoodDropFloor(bot->GetMap(), bot->GetPhaseShift(), bx, by, bz, UNSTOOD_DROP_MAX_YD);
                    if (!std::isnan(floor) && bz - floor > FALL_OFFMESH_MIN_YD && std::fabs(floor - below.Z) <= UNSTOOD_LAND_MESH_YD)
                        unstood = floor;
                }
            }
            // Under a standable, meshed surface within FALL_LIFT_REACH_YD (a bridge deck the spline's line sagged
            // under): the bot is put on it instead of falling through it. A dismount or flight hover has no such surface over
            // it, and the unstood case (its navmesh floor below) is not asked.
            if (hover || offMesh)
            {
                float const top = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bx, by, bz + FALL_LIFT_REACH_YD, true, FALL_LIFT_REACH_YD);
                float const mesh = top > bz + SURFACE_EPS_YD
                    ? NavFloorZ(bot->GetMap(), bot->GetPhaseShift(), bx, by, top, FALL_LIFT_MESH_BOX_YD, FALL_LIFT_MESH_YD)
                    : std::numeric_limits<float>::quiet_NaN();
                if (!std::isnan(mesh) && HasHeadroom(bot->GetMap(), bot->GetPhaseShift(), bx, by, top))
                {
                    if (events)
                        BotEvent("Travel", "steer", "lift").Bot(bot).Str("caller", caller)
                            .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("ground_z", ground).Real("surface_z", top)
                            .Real("mesh_z", mesh).Real("lift", top - bz).Real("drop", bz - land)
                            .Str("instead_of", hover ? "hover" : "off_mesh")
                            .Real("x", bx).Real("y", by).Real("z", bz).Emit();
                    TC_LOG_INFO("bots", "Bot '{}' Travel.steer.lift caller={} from={:.2f},{:.2f},{:.2f} surface_z={:.2f} mesh_z={:.2f} instead_of={} ground_z={:.2f}",
                        bot->GetName(), caller ? caller : "", bx, by, bz, top, mesh, hover ? "hover" : "off_mesh", ground);
                    bot->StopMoving();
                    TeleportToSafeSpot(bot, WorldLocation(bot->GetMapId(), bx, by, top, bot->GetOrientation()));
                    if (issue)
                    {
                        issue->Issued = true;
                        issue->X = bx;
                        issue->Y = by;
                        issue->Z = top;
                        issue->Leg = true;
                    }
                    return Done(true);
                }
            }
            if (hover || offMesh || waterHover || !std::isnan(unstood))
            {
                if (events && !st.DstShortcut)
                {
                    PathGenerator direct(bot);
                    direct.CalculatePath(x, y, z, false);
                    st.DstShortcut = ShortcutCause(direct);
                }
                st.Falling = true;
                {
                    std::lock_guard<std::mutex> lock(StateLock);
                    BlockedRuns.erase(guid);
                }
                float const fallTo = (hover || offMesh || waterHover) ? land : unstood;
                motion->LaunchMoveSpline([bx = bx, by = by, fallTo](Movement::MoveSplineInit& init)
                {
                    init.MoveTo(bx, by, fallTo, false);
                    init.SetFall();
                }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
                if (events)
                    BotEvent("Travel", "steer", "fall").Bot(bot).Str("caller", caller)
                        .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("ground_z", ground).Real("land_z", fallTo).Bool("over_water", overWater).Real("drop", bz - fallTo)
                        .Str("why", hover ? "hover" : offMesh ? "off_mesh" : waterHover ? "water_hover" : "unstood")
                        .Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none")
                        .Real("x", bx).Real("y", by).Real("z", bz).Bool("flying", bot->IsFlying())
                        .Bool("in_water", bot->IsInWater()).Bool("swimming", bot->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING)).Emit();
                {
                    std::lock_guard<std::mutex> lock(StateLock);
                    States[guid] = st;
                }
                if (issue)
                {
                    issue->Issued = true;
                    issue->X = bx;
                    issue->Y = by;
                    issue->Z = fallTo;
                    issue->Leg = true;
                }
                return Done(true);
            }
        }
        return false;
    }

    // A target past a navmesh seam an authored link crosses (PlanNavLink): asked before the walked candidates
    // (the mesh's own path makes no progress) and again when every candidate was refused.
    bool CrossNavLink(bool stalled, std::string const& triesSoFar)
    {
            if (bot->GetTransport() || bot->GetVehicle() || bot->IsFlying())
                return false;
            NavLinkPlan plan;
            std::string refused;
            if (!PlanNavLink(bot, x, y, z, now, plan, refused, stalled))
            {
                // A link was in reach and every mouth was refused - the reasons, so a link that never crosses says why.
                if (events && !refused.empty())
                    BotEvent("Travel", "steer", "nav_link_refused").Bot(bot).Str("caller", caller).Bool("stalled", stalled)
                        .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Str("refused", refused).Emit();
                return false;
            }
            std::string slowFall;
            if (plan.Hop && plan.SlowFallObject && !PrepareSlowFall(bot, plan.SlowFallObject, slowFall))
            {
                if (events)
                    BotEvent("Travel", "steer", "nav_link_refused").Bot(bot).Str("caller", caller).Bool("stalled", stalled)
                        .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
                        .Str("refused", Trinity::StringFormat("link{}:slow_fall:{}", plan.LinkId, slowFall)).Emit();
                return false;
            }
            NavLinkPending hop;
            if (plan.Hop)
            {
                hop.LinkId = plan.LinkId;
                hop.Kind = plan.Kind;
                hop.Caller = caller ? caller : "";
                hop.FromX = bx;
                hop.FromY = by;
                hop.FromZ = bz;
                hop.FarX = plan.FarX;
                hop.FarY = plan.FarY;
                hop.FarZ = plan.FarZ;
                hop.HopMs = now;
            }
            {
                std::lock_guard<std::mutex> lock(StateLock);
                BlockedRuns.erase(guid);
                if (plan.Hop)
                {
                    NavLinkCooldowns[guid] = { plan.LinkId, now + NAV_LINK_COOLDOWN_MS };
                    NavLinkPendingHops[guid] = hop;
                }
            }
            st.BlockedUntilMs = 0;
            st.LegIsFar = false;        // neither leg is re-issued while it runs
            st.LegX = plan.X;
            st.LegY = plan.Y;
            st.LegZ = plan.Z;
            st.TurnDeg = 0;
            st.LegPathType = plan.Hop ? uint32(PATHFIND_NOT_USING_PATH) : uint32(PATHFIND_NORMAL);
            st.LegIssuedMs = now;
            st.LegWatch = false;
            ++st.Legs;
            // The hop is the straight no-pathfind spline (generatePath = false), the approach a navmesh walk. a drop
            // hop is its two-segment spline (over the edge, then down), a point movement like the walk's surface legs.
            // A hop (no PathGenerator) ends before a closed door it would cross.
            if (plan.Hop && plan.DropPath.size() >= 3)
            {
                Movement::PointsArray dropPath = plan.DropPath;
                if (BotDoorRows::CutBotMove(bot, dropPath, "nav_link_drop") != 2)
                {
                    // No segment the core's spline check refuses.
                    DropShortSegments(dropPath);
                    motion->LaunchMoveSpline([dropPath](Movement::MoveSplineInit& init)
                    {
                        init.MovebyPath(dropPath);
                    }, 0, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
                }
            }
            else if (plan.Hop && plan.Kind == "teleport")
                motion->MovePoint(0, plan.X, plan.Y, plan.Z, true);
            else if (plan.Hop)
            {
                float hx = plan.X, hy = plan.Y, hz = plan.Z;
                if (BotDoorRows::CutBotPoint(bot, hx, hy, hz, "nav_link_hop") != 2)
                    motion->MovePoint(0, hx, hy, hz, false);
            }
            else
                motion->MovePoint(0, plan.X, plan.Y, plan.Z, true);
            if (events)
            {
                if (plan.Hop)
                    NavLinkCrossRow(bot, hop, "hop", bot->GetExactDist(plan.FarX, plan.FarY, plan.FarZ)).Emit();
                BotEvent("Travel", "steer", "nav_link").Bot(bot).Str("caller", caller).UInt("link", plan.LinkId)
                    .Str("phase", plan.Hop ? "hop" : "approach").Str("kind", plan.Kind)
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
                    .Real("leg_x", plan.X).Real("leg_y", plan.Y).Real("leg_z", plan.Z)
                    .Real("far_x", plan.FarX).Real("far_y", plan.FarY).Real("far_z", plan.FarZ)
                    .Real("bot_gap", plan.BotGap).Real("far_gap", plan.FarGap).Bool("capped", plan.Capped)
                    .Bool("approaching", plan.Approaching).Str("slow_fall", slowFall)
                    .Str("tries", triesSoFar).Str("refused", refused).Emit();
                BotEvent("Travel", "steer", "leg").Bot(bot).Str("caller", caller)
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
                    .Real("leg_x", plan.X).Real("leg_y", plan.Y).Real("leg_z", plan.Z)
                    .Int("turn_deg", 0).UInt("leg", st.Legs).Bool("far", false).Real("d2", d2)
                    .UInt("path_type", st.LegPathType).UInt("points", plan.Points).Real("path_len", plan.PathLen)
                    .Str("leg_cause", plan.Hop ? "nav_link_hop" : "nav_link_mouth")
                    .Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none").Emit();
            }
            if (issue)
            {
                issue->Issued = true;
                issue->X = plan.X;
                issue->Y = plan.Y;
                issue->Z = plan.Z;
                issue->Leg = true;
                issue->NavLink = true;
                issue->AwayLeg = true;
                issue->DstShortcut = st.DstShortcut ? st.DstShortcut : "none";
            }
            std::lock_guard<std::mutex> lock(StateLock);
            States[guid] = st;
            return true;
    }

    bool NavLinkFirst()
    {
        if (CrossNavLink(false, std::string()))
            return Done(true);
        return false;
    }

};

struct SteerPlan : SteerRun
{
    using SteerRun::SteerRun;

    float px = 0.0f, py = 0.0f, pz = 0.0f;
    int32 turn = 0;
    bool far = false;
    PathType pathType = PATHFIND_BLANK;
    char const* legCause = "none";
    size_t points = 0;
    float pathLen = 0.0f;
    bool accepted = false;
    float endToDst = -1.0f;     // 2D from the issued leg's path end to the target (an event field)
    char const* farPlan = "";   // a far leg's plan, `path` (the navmesh path's prefix), `capped_path` (its polygon-capped prefix that ends no nearer, CappedWayReaches), `bearing` or the wider search's way
    bool awayLeg = false;       // the leg is a `capped_path` one (Issue::AwayLeg)
    std::string tries;
    WalkTally walk;             // the walk validator's verdicts on this call's candidates
    std::string walkTries;      // its refusals, appended to tries
    Movement::PointsArray legPath;  // the accepted candidate's points, launched along the surface
    PendingDoorCut legRow;          // that candidate's door-cut row (a path closed door cut), written when the leg is launched; a probe otherwise
    bool arrived = false;
    bool endsHere = false;     // the navmesh reaches (x, y, z), but its smoothed path gives out where the bot stands
    uint32 directType = 0;     // the navmesh path type from the bot to (x, y, z), for the floor exit's drop test (PlanFloorExit)

    float pathEndGap(Movement::PointsArray const& pts)
    {
        return pts.empty() ? -1.0f : std::hypot(x - pts.back().x, y - pts.back().y);
    }
    // The direct path's gap for the caller's blocked-walk test is 3D: a path that ends on the ground under a cliff-top
    // target is 1 yd from it in 2D and 170 yd short.
    float pathEndGap3D(Movement::PointsArray const& pts)
    {
        return pts.empty() ? -1.0f : (pts.back() - G3D::Vector3(x, y, z)).length();
    }
    bool hereLeg(Movement::PointsArray const& pts, float ex, float ey, float ez)
    {
            G3D::Vector3 const end = pts.empty() ? G3D::Vector3(ex, ey, ez) : pts.back();
            // A floating bot stands on no floor: the bed under it is a dive away.
            if (std::fabs(end.z - bz) > BotTravelMgr::FLOOR_YD && (bot->IsInWater() || BotWalkValidator::OnSwimmableSurface(bot)))
                return false;
            // A short last leg that ends at the target from outside its reach is a way, however near the bot its end lies.
            if (!pts.empty() && std::hypot(x - bx, y - by) > NEAR_LAND_GAP_YD && pathEndGap3D(pts) <= LAST_LEG_GAP_YD)
                return false;
            return !arrived && std::hypot(end.x - bx, end.y - by) <= NEAR_LAND_GAP_YD
                && BotTravelMgr::PointOnTargetFloor(bot->GetMap(), bot->GetPhaseShift(), end.z, bx, by, bz);
    }

    void tryWide(PathGenerator const& path)
    {
            bool searched = false;
            Movement::PointsArray const& wide = WideWay(bot, path, x, y, z, st, now, NEAR_LAND_GAP_YD, searched);
            char const* refusal = nullptr;
            Movement::PointsArray prefix;
            if (wide.size() < 2)
                refusal = "unreached";
            else
            {
                prefix.push_back(G3D::Vector3(bx, by, bz));
                float left = STEER_HORIZON_YD;
                for (size_t i = 1; i < wide.size(); ++i)
                {
                    float const seg = (wide[i] - wide[i - 1]).length();
                    if (seg <= left)
                    {
                        prefix.push_back(wide[i]);
                        left -= seg;
                        continue;
                    }
                    if (left >= 1.0f || prefix.size() < 2)
                        prefix.push_back(wide[i - 1] + (wide[i] - wide[i - 1]) * (left / seg));
                    break;
                }
                if (hereLeg(prefix, x, y, z))
                    refusal = "here";
                else if (!WalkOk(bot, prefix, uint32(PATHFIND_NORMAL), caller, "wide", walk, &walkTries))
                    refusal = "walk";
            }
            if (refusal)
            {
                if (events)
                    tries += Trinity::StringFormat("{}wide:{}:searched={}{}", tries.empty() ? "" : " ", refusal, st.WideSearched, searched ? "" : ":kept");
                return;
            }
            // The accepted way's search size, for the cost of the search per call (`:kept` when no search ran).
            if (events)
                tries += Trinity::StringFormat("{}wide:ok:searched={}{}", tries.empty() ? "" : " ", st.WideSearched, searched ? "" : ":kept");
            accepted = true;
            st.WideActive = true;
            far = (prefix.back() - wide.back()).length() > 1.0f;
            legPath = prefix;
            farPlan = "wide_path";
            awayLeg = true;
            turn = 0;
            px = prefix.back().x;
            py = prefix.back().y;
            pz = prefix.back().z;
            pathType = PATHFIND_NORMAL;
            legCause = "wide_path";
            points = prefix.size();
            pathLen = BotSteer::PathLength(prefix);
            endToDst = pathEndGap(prefix);
    }

    // The straight path along the corridor whose smoothed path ends where the bot stands (endsHere): PathGenerator's smoothing stops
    // short of the end without a word at some starts, and the bot would stand there for as long as it is sent on.
    void tryStraightOn()
    {
        PathGenerator straight(bot);
        straight.SetUseStraightPath(true);
        straight.CalculatePath(x, y, z, false);
        if (straight.GetPathType() != PATHFIND_NORMAL || straight.GetPath().size() < 2)
            return;
        Movement::PointsArray full = straight.GetPath();
        LiftSnappedPathPoints(bot->GetMap(), bot->GetPhaseShift(), full);
        Movement::PointsArray prefix{ full.front() };
        float left = STEER_HORIZON_YD;
        for (size_t i = 1; i < full.size() && left > 0.0f; ++i)
        {
            float const seg = (full[i] - full[i - 1]).length();
            prefix.push_back(seg <= left ? full[i] : full[i - 1] + (full[i] - full[i - 1]) * (left / seg));
            left -= seg;
        }
        char const* const refusal = hereLeg(prefix, x, y, z) ? "here"
            : !WalkOk(bot, prefix, uint32(PATHFIND_NORMAL), caller, "straight_on", walk, &walkTries) ? "walk" : nullptr;
        if (refusal)
        {
            if (events)
                tries += Trinity::StringFormat(" straight_on:{}", refusal);
            return;
        }
        accepted = true;
        far = (prefix.back() - full.back()).length() > 1.0f;
        legPath = prefix;
        legRow = straight.TakeDoorCutRow();
        farPlan = "straight_on";
        awayLeg = false;
        turn = 0;
        px = prefix.back().x;
        py = prefix.back().y;
        pz = prefix.back().z;
        pathType = PATHFIND_NORMAL;
        legCause = ShortcutCause(straight);
        points = prefix.size();
        pathLen = BotSteer::PathLength(prefix);
        endToDst = pathEndGap(prefix);
    }

    void tryAvoid(PathGenerator const& path, BotWalkValidator::Result const& refusal)
    {
            if (BotWalkValidator::CurrentMode() != BotWalkValidator::Mode::Enforce)
                return;
            if (st.AvoidMapId != bot->GetMapId())
            {
                st.AvoidPolys.clear();
                st.AvoidMapId = bot->GetMapId();
            }
            auto addPoly = [&](BotWalkValidator::Result const& r)
            {
                uint64 const poly = path.PolyOf(G3D::Vector3(r.X, r.Y, r.LineZ));
                if (!poly || st.AvoidPolys.size() >= AVOID_MAX_POLYS
                    || std::find(st.AvoidPolys.begin(), st.AvoidPolys.end(), poly) != st.AvoidPolys.end())
                    return false;
                st.AvoidPolys.push_back(poly);
                return true;
            };
            addPoly(refusal);
            if (st.AvoidPolys.empty())
                return;
            G3D::Vector3 const from(bx, by, bz), to(x, y, z);
            for (uint32 round = 0; round < AVOID_ROUNDS; ++round)
            {
                Movement::PointsArray way;
                PathGenerator::LongPathResult const r = path.SearchLongPath(from, to, CAPPED_WAY_SEARCH_NODES, CAPPED_WAY_SEARCH_POLYS,
                    nullptr, 0, &way, &st.AvoidPolys);
                char const* fail = nullptr;
                Movement::PointsArray prefix;
                if (!r.Reached || way.size() < 2 || std::hypot(way.back().x - x, way.back().y - y) > NEAR_LAND_GAP_YD
                    || !BotTravelMgr::PointOnTargetFloor(bot->GetMap(), bot->GetPhaseShift(), way.back().z, x, y, z))
                    fail = "unreached";
                else
                {
                    prefix.push_back(G3D::Vector3(bx, by, bz));
                    float left = STEER_HORIZON_YD;
                    for (size_t i = 1; i < way.size(); ++i)
                    {
                        float const seg = (way[i] - way[i - 1]).length();
                        if (seg <= left)
                        {
                            prefix.push_back(way[i]);
                            left -= seg;
                            continue;
                        }
                        if (left >= 1.0f || prefix.size() < 2)
                            prefix.push_back(way[i - 1] + (way[i] - way[i - 1]) * (left / seg));
                        break;
                    }
                    uint32 const rejected = walk.Rejected;
                    if (hereLeg(prefix, x, y, z))
                        fail = "here";
                    else if (!WalkOk(bot, prefix, uint32(PATHFIND_NORMAL), caller, "avoid", walk, &walkTries))
                    {
                        if (walk.Rejected > rejected && addPoly(walk.Last))
                        {
                            if (events)
                                tries += Trinity::StringFormat(" avoid:walk:round={}:polys={}", round, st.AvoidPolys.size());
                            continue;
                        }
                        fail = "walk";
                    }
                }
                if (events)
                    tries += Trinity::StringFormat(" avoid:{}:round={}:polys={}:searched={}", fail ? fail : "ok", round, st.AvoidPolys.size(), r.Searched);
                if (fail)
                    return;
                accepted = true;
                far = (prefix.back() - way.back()).length() > 1.0f;
                legPath = prefix;
                farPlan = "avoid_path";
                awayLeg = true;
                turn = 0;
                px = prefix.back().x;
                py = prefix.back().y;
                pz = prefix.back().z;
                pathType = PATHFIND_NORMAL;
                legCause = "avoid_path";
                points = prefix.size();
                pathLen = BotSteer::PathLength(prefix);
                endToDst = pathEndGap(prefix);
                return;
            }
    }

    // The candidates' state: the planning locals start here, and the walk's escape arming is read.
    bool PlanInit()
    {
        px = x;
        py = y;
        pz = z;
        {
            std::lock_guard<std::mutex> lock(StateLock);
            auto const it = WalkEscapeRuns.find(guid);
            walk.AllowEscape = it != WalkEscapeRuns.end() && it->second.Calls >= WALK_ESCAPE_CALLS
                && it->second.MapId == bot->GetMapId() && bot->GetExactDist(it->second.X, it->second.Y, it->second.Z) <= WALK_ESCAPE_SPOT_YD;
        }
        // A leg that ends where the bot already stands - its walk's last point within NEAR_LAND_GAP_YD (the moveto
        // arrival) of the bot in 2D and on the bot's floor (BotTravelMgr::PointOnTargetFloor) - while the bot has not arrived
        // (BotTravelMgr::InReach of the target, the same tolerance). Such a leg ends at once and is issued again on the next
        // tick (the floor probe's hill over Jangolode Mine, re-issued 14,043 times): it is refused, and the next candidate or
        // the blocked fallback runs.
        arrived = BotTravelMgr::InReach(bot, x, y, z, NEAR_LAND_GAP_YD);
        return false;
    }

    // Inside the horizon: the target itself, when the navmesh has a path to it (and its floors).
    void PlanNearTarget()
    {
            // Inside the horizon: the target itself, when the navmesh has a path to it. A target whose z is
            // off the mesh (a guide point under or over the ground) is walked to the ground under it instead:
            // TrinityCore answers either with a straight line (PATHFIND_NOT_USING_PATH / NOPATH) that walks
            // the bot into the terrain.
            PathGenerator path(bot);
            path.CalculatePath(x, y, z, false);
            directType = uint32(path.GetPathType());
            if (!st.DstShortcut)
                st.DstShortcut = ShortcutCause(path);
            if (issue)
            {
                issue->DirectType = uint32(path.GetPathType());
                issue->DirectGap = pathEndGap3D(path.GetPath());
            }
            // On a target the wider search's way already leads to (st.WideActive), a direct path that does not reach
            // the target (not NORMAL) is the production query's partial answer again - the hill over the mine - and the way
            // goes on instead.
            bool const wideHeld = st.WideActive && path.GetPathType() != PATHFIND_NORMAL;
            if (wideHeld)
                tryWide(path);
            // A partial direct path whose end lies on another floor than the target (the ground over a cave) is walkable, and
            // accepted it walks the bot to and fro above or below the target: the wider search's way is asked before it.
            else if ((path.GetPathType() & PATHFIND_INCOMPLETE) && !(path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH))
                && !BotTravelMgr::PointOnTargetFloor(bot->GetMap(), bot->GetPhaseShift(), path.GetActualEndPosition().z, x, y, z))
                tryWide(path);
            // The corridor's straight path first, its snapped points lifted back onto the surface (LiftSnappedPathPoints).
            if (straightPath && !accepted && !wideHeld)
            {
                PathGenerator straight(bot);
                straight.SetUseStraightPath(true);
                straight.CalculatePath(x, y, z, false);
                if (straight.GetPathType() == PATHFIND_NORMAL && straight.GetPath().size() >= 2 && !hereLeg(straight.GetPath(), x, y, z))
                {
                    Movement::PointsArray pts = straight.GetPath();
                    uint32 const lifted = LiftSnappedPathPoints(bot->GetMap(), bot->GetPhaseShift(), pts);
                    if (WalkOk(bot, pts, uint32(straight.GetPathType()), caller, lifted ? "straight_lifted" : "straight", walk, &walkTries))
                    {
                        accepted = true;
                        legPath = pts;
                        legRow = straight.TakeDoorCutRow();
                        endToDst = pathEndGap(pts);
                        pathType = straight.GetPathType();
                        legCause = ShortcutCause(straight);
                        points = pts.size();
                        pathLen = BotSteer::PathLength(pts);
                    }
                    else
                        tries += Trinity::StringFormat("{}straight:{}:lifted{}", tries.empty() ? "" : " ", uint32(straight.GetPathType()), lifted);
                }
            }
            bool const directHere = Walkable(bot, path) && hereLeg(path.GetPath(), x, y, z);
            endsHere = directHere && path.GetPathType() == PATHFIND_NORMAL;
            bool directOk = false;
            bool directRefused = false;             // the walk validator refused the direct path (tryAvoid's first polygon)
            BotWalkValidator::Result directRefusal;
            if (!accepted && Walkable(bot, path) && !directHere)
            {
                uint32 const rejected = walk.Rejected;
                directOk = WalkOk(bot, path, caller, "direct", walk, &walkTries);
                if (!directOk && walk.Rejected > rejected)
                {
                    directRefused = true;
                    directRefusal = walk.Last;
                }
            }
            if (directOk)
            {
                accepted = true;
                legPath = path.GetPath();
                endToDst = pathEndGap(path.GetPath());
                legRow = path.TakeDoorCutRow();
                pathType = path.GetPathType();
                legCause = ShortcutCause(path);
                points = path.GetPath().size();
                pathLen = BotSteer::PathLength(path.GetPath());
            }
            else if (!accepted && !wideHeld)
            {
                tries += Trinity::StringFormat("{}direct:{}:{:.1f}:{}", tries.empty() ? "" : " ", uint32(path.GetPathType()), z,
                    (path.GetPathType() & PATHFIND_NOT_USING_PATH) ? path.GetShortcutCause() : "-");
                tries += NoPathNote(path) + (directHere ? "[here]" : "");
                // The target's (x, y) on another floor: first the floor near the bot's own height (a guide z
                // on an overhang above the bot's floor), then the top-down ground. Each candidate within
                // 0.5 yd of a z already tried is skipped.
                Map* const map = bot->GetMap();
                float tried[5] = { z, 0.0f, 0.0f, 0.0f, 0.0f };
                uint32 nTried = 1;
                auto probe = [&](char const* label, float gz)
                {
                    if (accepted || !(gz > INVALID_HEIGHT))
                        return;
                    for (uint32 i = 0; i < nTried; ++i)
                        if (std::fabs(gz - tried[i]) <= 0.5f)
                            return;
                    tried[nTried++] = gz;
                    PathGenerator ground(bot);
                    ground.CalculatePath(x, y, gz, false);
                    bool const here = Walkable(bot, ground) && hereLeg(ground.GetPath(), x, y, gz);
                    if (Walkable(bot, ground) && !here && WalkOk(bot, ground, caller, label, walk, &walkTries))
                    {
                        accepted = true;
                        legPath = ground.GetPath();
                        legRow = ground.TakeDoorCutRow();
                        endToDst = pathEndGap(ground.GetPath());
                        pz = gz;
                        pathType = ground.GetPathType();
                        legCause = ShortcutCause(ground);
                        points = ground.GetPath().size();
                        pathLen = BotSteer::PathLength(ground.GetPath());
                    }
                    else
                    {
                        tries += Trinity::StringFormat(" {}:{}:{:.1f}:{}", label, uint32(ground.GetPathType()), gz,
                            (ground.GetPathType() & PATHFIND_NOT_USING_PATH) ? ground.GetShortcutCause() : "-");
                        tries += NoPathNote(ground) + (here ? "[here]" : "");
                    }
                };
                // A dry bot's way to a target under water leads over the water's surface, where the navmesh has its polygon:
                // the bot swims to the point above the target and dives from there (Walkable's swim shortcut).
                LiquidData water;
                if ((map->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, map_liquidHeaderTypeFlags::Water | map_liquidHeaderTypeFlags::Ocean, &water,
                    bot->GetCollisionHeight()) & LIQUID_MAP_UNDER_WATER) && !bot->IsInWater())
                    probe("surface", water.level);
                probe("floor", map->GetHeight(bot->GetPhaseShift(), x, y, bz + 5.0f, true, 100.0f));
                // Floors stacked closer than 5 yd (a house's ground floor under its upper floor): the floor at
                // the bot's own level, within a step-up and a half of it.
                if (BotWalkValidator::CurrentMode() != BotWalkValidator::Mode::Off)
                    probe("near", map->GetHeight(bot->GetPhaseShift(), x, y, bz + 1.5f, true, 100.0f));
                float gz = map->GetHeight(bot->GetPhaseShift(), x, y, std::max(z, bz) + 50.0f, true, MAX_FALL_DISTANCE);
                if (!(gz > INVALID_HEIGHT))
                    gz = TopSurface(map, bot->GetPhaseShift(), x, y, std::max(z, bz));
                probe("ground", gz);

                // The production query's corridor search ran out before it reached the target (an INCOMPLETE answer,
                // no shortcut line): the wider search's way (tryWide).
                if (!accepted && (path.GetPathType() & PATHFIND_INCOMPLETE) && !(path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH)))
                    tryWide(path);

                // The direct path the walk validator refused: the navmesh's way round the refused polygon.
                if (!accepted && directRefused)
                    tryAvoid(path, directRefusal);
            }
    }

    // Past the horizon: the navmesh path's prefix, the wider search's way, the bearings.
    void PlanFarTarget()
    {
        static char const* const turnLabels[] = { "turn0", "turn30", "turn-30", "turn60", "turn-60" };
            far = true;
            float const botGap = BotGap(bot, x, y, z);  // the gain measure's bot side, for the path prefix and the bearings

            // The navmesh path to the target first. When it reaches the target, or its last point lies nearer it
            // than the bot stands (EndGap3D against BotGap, 3D both sides), the leg walks its prefix up to STEER_HORIZON_YD
            // of path length: the bearing points below take their z from the top of whatever lies there (a Stormwind
            // rooftop over the street), and two such legs whose partial paths end at two spots by the wall flip the bot
            // between them. A path cut at the polygon cap whose end lies no nearer is walked too when the navmesh connects
            // the bot to the target (CappedWayReaches: the way out of a mine that winds away first). A target in a tile with
            // no navmesh loaded is a NOT_USING_PATH line Walkable refuses, and the bearings plan it as before.
            PathGenerator direct(bot);
            direct.CalculatePath(x, y, z, false);
            directType = uint32(direct.GetPathType());
            if (!st.DstShortcut)
                st.DstShortcut = ShortcutCause(direct);
            if (issue)
            {
                issue->DirectType = uint32(direct.GetPathType());
                issue->DirectGap = pathEndGap3D(direct.GetPath());
            }
            // The wider search's way goes on past the horizon (its partial direct path leads back up the hill).
            // A refused way is blocked: the partial path and the bearings lead back up the hill (the flip between them and the
            // way), and the caller's watchdog decides (a mounted bot's head hits the mine's mouth: walk:wide:head_hit).
            bool const wideHeld = st.WideActive && direct.GetPathType() != PATHFIND_NORMAL;
            if (wideHeld)
                tryWide(direct);
            // In an instance, a far leg whose production path is INCOMPLETE (its 1024-node search ran out, or its
            // corridor was cut at MAX_PATH_LENGTH) walks the wider search's way when that reaches the target: the production
            // query's partial corridor ends at the explored polygon nearest the target, which in Den of Nalorakk is a ridge
            // above the snow (4443, -5166, 151) or a dead end (4364, -5147, 115), not the way round the south valley and the
            // tunnel; its capped prefix walked there and stopped. A target off the bot's island (unreached) plans as before.
            PathType const farType = direct.GetPathType();
            if (!accepted && !wideHeld && bot->GetMap()->IsDungeon() && (farType & PATHFIND_INCOMPLETE)
                && !(farType & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH)))
                tryWide(direct);
            bool farRefused = false;                // the walk validator refused the far leg's path prefix (tryAvoid's first polygon)
            BotWalkValidator::Result farRefusal;
            if (!accepted && !wideHeld)
            {
                Movement::PointsArray const& full = direct.GetPath();
                PathType const directType = direct.GetPathType();
                float const directGap = EndGap3D(full, x, y, z);
                char const* refusal = nullptr;
                bool capped = false;
                if (!Walkable(bot, direct) || (directType & PATHFIND_NOT_USING_PATH) || full.size() < 2)
                    refusal = "walkable";
                else if (directType != PATHFIND_NORMAL && !(directGap < botGap - FAR_PATH_GAIN_YD))
                {
                    capped = CappedWayReaches(bot, direct, x, y, z, st, now);
                    if (!capped)
                        refusal = "no_gain";
                }
                if (!refusal)
                {
                    Movement::PointsArray prefix;
                    prefix.push_back(full.front());
                    float left = STEER_HORIZON_YD;
                    for (size_t i = 1; i < full.size(); ++i)
                    {
                        float const seg = (full[i] - full[i - 1]).length();
                        if (seg <= left)
                        {
                            prefix.push_back(full[i]);
                            left -= seg;
                            continue;
                        }
                        // The horizon falls inside this segment: a point on it, unless the cut lies within a yard of
                        // the previous point (the leg then ends there).
                        if (left >= 1.0f || prefix.size() < 2)
                            prefix.push_back(full[i - 1] + (full[i] - full[i - 1]) * (left / seg));
                        break;
                    }
                    uint32 const rejected = walk.Rejected;
                    bool const prefixOk = WalkOk(bot, prefix, uint32(directType), caller, "path", walk, &walkTries);
                    if (!prefixOk && walk.Rejected > rejected)
                    {
                        farRefused = true;
                        farRefusal = walk.Last;
                    }
                    if (prefixOk)
                    {
                        accepted = true;
                        legPath = prefix;
                        farPlan = capped ? "capped_path" : "path";
                        awayLeg = capped;
                        px = prefix.back().x;
                        py = prefix.back().y;
                        pz = prefix.back().z;
                        turn = 0;
                        pathType = directType;
                        legCause = ShortcutCause(direct);
                        points = prefix.size();
                        pathLen = BotSteer::PathLength(prefix);
                        endToDst = pathEndGap(prefix);
                    }
                    else
                        refusal = "walk";
                }
                if (refusal && events)
                    tries += Trinity::StringFormat("path:{}:{}:{:.1f}", uint32(directType), refusal, directGap) + NoPathNote(direct)
                        + (st.CapHas ? Trinity::StringFormat("[capped:polys={}:reached={}:searched={}]", direct.GetPolyLength(),
                            uint32(st.CapReached), st.CapSearched) : std::string());
            }

            // The path prefix the walk validator refused: the navmesh's way round the refused polygon, before the bearings
            // (whose straight legs lead back to the same refusal).
            if (!accepted && !wideHeld && farRefused)
                tryAvoid(direct, farRefusal);

            // Each refused bearing, for Travel.steer.blocked: turn:path_type:leg z:shortcut cause.

            float const bearing = std::atan2(y - by, x - bx);
            for (int32 t : TURNS_DEG)
            {
                if (accepted || wideHeld)
                    break;
                float const a = bearing + float(t) * float(M_PI) / 180.0f;
                float const lx = bx + STEER_HORIZON_YD * std::cos(a);
                float const ly = by + STEER_HORIZON_YD * std::sin(a);
                float lz = bot->GetMap()->GetHeight(bot->GetPhaseShift(), lx, ly, bz + 50.0f, true, MAX_FALL_DISTANCE);
                // Ground rising more than 50 yd above the bot within the leg: probe from the top instead.
                if (!(lz > INVALID_HEIGHT))
                    lz = TopSurface(bot->GetMap(), bot->GetPhaseShift(), lx, ly, bz);
                if (!(lz > INVALID_HEIGHT))
                    lz = bz;
                // A leg point over water deeper than the bot is tall is the water's surface, where the navmesh
                // has its polygon (the mmaps generator keeps the liquid surface, not the bed under it). The bed's z lies
                // more than PathGenerator's 7 yd from that polygon: it answers a swim shortcut (NOT_USING_PATH |
                // FARFROMPOLY_END, path_type 145) that Walkable refuses for a dry bot, so a bot on a shore whose every
                // bearing crosses a strait (the Echo Isles ledge at (-1341, -5399) toward Kijara 37969) was blocked.
                {
                    LiquidData liquid;
                    ZLiquidStatus const water = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), lx, ly, lz, {}, &liquid,
                        bot->GetCollisionHeight());
                    if ((water & LIQUID_MAP_UNDER_WATER) && liquid.level > lz)
                        lz = liquid.level;
                }

                PathGenerator path(bot);
                path.CalculatePath(lx, ly, lz, false);
                // A bearing leg whose path ends no closer to the target than the bot stands (its last point,
                // EndGap3D against BotGap, 3D both sides) is no progress: the next call's bearing from that end leads back
                // (the flip between two partial paths' ends).
                float const gap = EndGap3D(path.GetPath(), x, y, z);
                bool const walkable = Walkable(bot, path);
                bool const gain = walkable && gap >= 0.0f && gap < botGap;
                // A bearing leg that ends where the bot stands (hereLeg) is refused here, so the next bearing and the
                // wider search's way after the bearings are still asked: accepted and then dropped by the hereLeg check
                // below, it ended the call with no leg (a dead end in a cave whose bearing path ends a step lower, 3D nearer).
                bool const here = walkable && gain && hereLeg(path.GetPath(), lx, ly, lz);
                if (!walkable || !gain || here || !WalkOk(bot, path, caller, turnLabels[t == 0 ? 0 : t == 30 ? 1 : t == -30 ? 2 : t == 60 ? 3 : 4], walk, &walkTries))
                {
                    if (events)
                        tries += Trinity::StringFormat("{}{}:{}:{:.1f}:{}", tries.empty() ? "" : " ", t, uint32(path.GetPathType()), lz,
                            (path.GetPathType() & PATHFIND_NOT_USING_PATH) ? path.GetShortcutCause() : "-") + NoPathNote(path)
                            + (walkable && !gain ? Trinity::StringFormat("[no_gain:{:.1f}]", gap) : std::string())
                            + (here ? "[here]" : "");
                    continue;
                }

                accepted = true;
                legPath = path.GetPath();
                farPlan = "bearing";
                legRow = path.TakeDoorCutRow();
                px = lx;
                py = ly;
                pz = lz;
                turn = t;
                pathType = path.GetPathType();
                legCause = ShortcutCause(path);
                points = path.GetPath().size();
                pathLen = BotSteer::PathLength(path.GetPath());
                endToDst = pathEndGap(path.GetPath());
                break;
            }

            // On any map, a far leg whose production path is INCOMPLETE and whose bearings are all refused walks the
            // wider search's way when that reaches the target. Inside the Wailing Caverns' outdoor cave under the Barrens
            // (-595.7, -2018.7, 60.9; area 6511) the production query's path is a straight tail and every bearing's z is the
            // surface above the cave (z 93-96): the way out through the cave mouth was searched only in an instance.
            // Asked after the bearings, so an open-world far walk whose path or bearing is accepted never pays for the search.
            if (!accepted && !wideHeld && !bot->GetMap()->IsDungeon() && (farType & PATHFIND_INCOMPLETE)
                && !(farType & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH)))
                tryWide(direct);
    }

    bool PlanLeg()
    {
        if (d2 <= STEER_HORIZON_YD)
            PlanNearTarget();
        else
            PlanFarTarget();
        return false;
    }

    bool NoteHereAndEscape()
    {
        if (issue)
            issue->DstShortcut = st.DstShortcut ? st.DstShortcut : "none";

        // A way out of a danger is a few steps: one that leads this far round goes back through it.
        constexpr float ESCAPE_ROUND_RATIO = 3.0f;
        constexpr float ESCAPE_ROUND_YD = 6.0f;
        if (accepted && caller && std::string_view(caller) == "hazard" && BotSteer::PathLength(legPath) > d2 * ESCAPE_ROUND_RATIO + ESCAPE_ROUND_YD)
        {
            accepted = false;
            if (events)
                tries += Trinity::StringFormat(" {}:round:{:.1f}", *farPlan ? farPlan : "direct", BotSteer::PathLength(legPath));
        }

        // Whatever candidate was accepted, a leg that ends where the bot stands is never issued (hereLeg).
        if (accepted && hereLeg(legPath, px, py, pz))
        {
            accepted = false;
            // PATHFIND_SHORT on a complete corridor: only the smoothed points ran out, the straight path holds the whole way.
            endsHere = (directType & ~uint32(PATHFIND_SHORT)) == uint32(PATHFIND_NORMAL);
            if (events)
                tries += Trinity::StringFormat(" {}:here", *farPlan ? farPlan : "direct");
        }
        if (!accepted && endsHere)
            tryStraightOn();

        if (walk.Escaped)
        {
            // The escape stays armed at its spot: a leg the rays refuse again within WALK_ESCAPE_SPOT_YD of it (a descent
            // whose navmesh line runs above the collision floor, the escaped leg cut short a few yards on) launches at once
            // instead of standing WALK_ESCAPE_CALLS calls more at every step of the same descent.
            std::lock_guard<std::mutex> lock(StateLock);
            WalkEscapeRun& run = WalkEscapeRuns[guid];
            run.MapId = bot->GetMapId();
            run.X = bx;
            run.Y = by;
            run.Z = bz;
            run.Calls = WALK_ESCAPE_CALLS;
        }
        else if (walk.FirstRayRefused)
        {
            std::lock_guard<std::mutex> lock(StateLock);
            WalkEscapeRun& run = WalkEscapeRuns[guid];
            if (run.Calls && (run.MapId != bot->GetMapId() || bot->GetExactDist(run.X, run.Y, run.Z) > WALK_ESCAPE_SPOT_YD))
                run.Calls = 0;
            if (!run.Calls)
            {
                run.MapId = bot->GetMapId();
                run.X = bx;
                run.Y = by;
                run.Z = bz;
            }
            ++run.Calls;
        }
        return false;
    }

    bool NavLinkStalled()
    {
        if (!accepted && CrossNavLink(true, tries + walkTries))
            return Done(true);
        return false;
    }

    bool FloorExit()
    {
        // Off the navmesh with every candidate refused - the floor the bot stands on is walked to the navmesh
        // (PlanFloorExit).
        dtNavMeshQuery const* floorQuery = nullptr;
        bool floorIsland = false;
        // This call's wider search (or the one kept from where the bot stands) covered the bot's whole island without
        // reaching the target.
        bool const closedIsland = st.WideHas && st.WideClosed && st.WidePath.empty()
            && bot->GetExactDist(st.WideX, st.WideY, st.WideZ) <= CAPPED_WAY_KEEP_YD;
        // A cast that movement would break holds the exit, as it holds a walk (point_held): the spline would break it.
        if (!accepted && !bot->HasUnitState(UNIT_STATE_NOT_MOVE) && !bot->IsMovementPreventedByCasting()
            && FloorExitApplies(bot, floorQuery, floorIsland, closedIsland))
        {
            bool retryHeld = false;
            {
                std::lock_guard<std::mutex> lock(StateLock);
                auto const it = FloorExitRefusals.find(guid);
                if (it != FloorExitRefusals.end())
                {
                    if (it->second.MapId == bot->GetMapId() && now < it->second.UntilMs
                        && bot->GetExactDist(it->second.X, it->second.Y, it->second.Z) <= FLOOR_EXIT_RETRY_YD)
                        retryHeld = true;
                    else
                        FloorExitRefusals.erase(it);
                }
            }
            FloorExitPlan plan;
            float botPolyDist = FLOOR_EXIT_NO_POLY_YD;
            std::string exitTries;
            uint32 const planStart = getMSTime();
            bool const planned = !retryHeld && PlanFloorExit(bot, floorQuery, floorIsland, x, y, z, directType == uint32(PATHFIND_NORMAL), plan,
                botPolyDist, exitTries, closedIsland);
            uint32 const planMs = getMSTimeDiff(planStart, getMSTime());
            if (!retryHeld && events)
                BotEvent("Travel", "steer", "floor_exit").Bot(bot).Str("caller", caller).Str("result", planned ? plan.Kind : "refused")
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("x", bx).Real("y", by).Real("z", bz)
                    .Bool("on_island", floorIsland).Bool("closed_island", closedIsland).Real("poly_dist", botPolyDist).Real("end_poly_dist", planned ? plan.PolyDist : -1.0f).Bool("on_mesh", planned && plan.OnMesh)
                    .Int("bearing_deg", planned ? plan.BearingDeg : 0).Real("drop", planned ? plan.DropYd : 0.0f)
                    .Real("end_x", planned ? plan.Path.back().x : 0.0f).Real("end_y", planned ? plan.Path.back().y : 0.0f)
                    .Real("end_z", planned ? plan.Path.back().z : 0.0f).UInt("points", planned ? uint32(plan.Path.size()) : 0)
                    .UInt("plan_ms", planMs).UInt("direct_type", directType).Str("tries", exitTries).Emit();
            if (!planned && !retryHeld)
            {
                std::lock_guard<std::mutex> lock(StateLock);
                FloorExitRefusals[guid] = { bot->GetMapId(), bx, by, bz, now + FLOOR_EXIT_RETRY_MS };
            }
            if (planned)
            {
                G3D::Vector3 const end = plan.Path.back();
                {
                    std::lock_guard<std::mutex> lock(StateLock);
                    BlockedRuns.erase(guid);
                    FloorExitRefusals.erase(guid);
                }
                st.BlockedUntilMs = 0;
                st.LegIsFar = false;        // the leg is not re-issued while it runs
                st.LegX = end.x;
                st.LegY = end.y;
                st.LegZ = end.z;
                st.TurnDeg = 0;
                st.LegPathType = uint32(PATHFIND_NOT_USING_PATH);
                st.LegIssuedMs = now;
                st.LegWatch = false;
                st.AirLeg = false;
                st.AirLand = false;
                ++st.Legs;
                Movement::PointsArray exitPath = plan.Path;
                DropShortSegments(exitPath);
                motion->LaunchMoveSpline([exitPath](Movement::MoveSplineInit& init)
                {
                    init.MovebyPath(exitPath);
                }, 0, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
                if (events)
                    BotEvent("Travel", "steer", "leg").Bot(bot).Str("caller", caller).Str("surface_leg", "floor_exit")
                        .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
                        .Real("leg_x", end.x).Real("leg_y", end.y).Real("leg_z", end.z)
                        .Int("turn_deg", plan.BearingDeg).UInt("leg", st.Legs).Bool("far", false).Real("d2", d2)
                        .UInt("path_type", st.LegPathType).UInt("points", uint32(plan.Path.size())).Real("path_len", BotSteer::PathLength(plan.Path))
                        .Str("leg_cause", !std::strcmp(plan.Kind, "drop") ? "floor_exit_drop" : !std::strcmp(plan.Kind, "rise") ? "floor_exit_rise" : "floor_exit_walk")
                        .Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none").Str("tries", tries + walkTries).Emit();
                if (issue)
                {
                    issue->Issued = true;
                    issue->X = end.x;
                    issue->Y = end.y;
                    issue->Z = end.z;
                    issue->Leg = true;
                    issue->AwayLeg = true;
                    issue->Blocked = false;
                }
                std::lock_guard<std::mutex> lock(StateLock);
                States[guid] = st;
                return Done(true);
            }
        }
        return false;
    }

    bool Blocked()
    {
        if (!accepted)
        {
            if (issue)
                issue->Blocked = true;
            st.BlockedUntilMs = now + BLOCKED_RETRY_MS;
            bool probeUnderworld = false;
            if (BlockedEmitDue(bot->GetGUID(), now))
            {
                if (events)
                    BotEvent("Travel", "steer", "blocked").Bot(bot).Str("caller", caller)
                        .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("d2", d2)
                        .UInt("legs", st.Legs).Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none").Str("tries", tries + walkTries)
                        .UInt("walk_judged", walk.Judged).UInt("walk_rejected", walk.Rejected).Real("walk_us", double(walk.Ns) / 1000.0)
                        .Bool("flying", bot->IsFlying()).Bool("can_fly", bot->CanFly()).Bool("swimming", bot->IsInWater()).Emit();

                // The travel trigger: UNDERWORLD_BLOCKED_RUNS of these at one spot run the under-the-world probe.
                std::lock_guard<std::mutex> lock(StateLock);
                BlockedRun& run = BlockedRuns[guid];
                if (run.Count && (run.MapId != bot->GetMapId() || bot->GetExactDist(run.X, run.Y, run.Z) > UNDERWORLD_SPOT_YD))
                    run.Count = 0;
                if (!run.Count)
                {
                    run.MapId = bot->GetMapId();
                    run.X = bx;
                    run.Y = by;
                    run.Z = bz;
                }
                if (++run.Count >= UNDERWORLD_BLOCKED_RUNS)
                {
                    run.Count = 0;
                    probeUnderworld = true;
                }
            }
            {
                std::lock_guard<std::mutex> lock(StateLock);
                States[guid] = st;
            }
            if (probeUnderworld)
                CheckUnderworld(bot, "travel");
            return Done(false);
        }
        return false;
    }

    bool Launch()
    {
        {
            std::lock_guard<std::mutex> lock(StateLock);
            BlockedRuns.erase(guid);
        }

        st.BlockedUntilMs = 0;
        // A far leg whose point is already within LEG_REPLAN_YD of the bot is not a hand-over leg: marked far it was
        // replanned every update (the hand-over test is true at once); it runs as a direct leg and is replanned when it ends.
        st.LegIsFar = far && std::hypot(px - bx, py - by) > LEG_REPLAN_YD;
        st.LegX = px;
        st.LegY = py;
        st.LegZ = pz;
        st.TurnDeg = turn;
        st.LegPathType = uint32(pathType);
        st.LegIssuedMs = now;
        st.LegWatch = false;
        st.LegFromX = bx;
        st.LegFromY = by;
        st.LegFromZ = bz;
        st.AirLeg = false;
        st.AirLand = false;
        ++st.Legs;

        float const loopYd = CutLoops(legPath);

        // The leg is kept out of a teleport trigger it would cross by accident (AvoidTeleportTriggers): the Deadmines'
        // exit trigger 119 lies 8 yd from where a bot enters the instance. A leg with no side clear stops before the shape.
        uint32 avoidedTrigger = 0, avoidMoved = 0;
        bool avoidStopped = false;
        // No leg the trigger allows: the call is blocked as an unwalkable target is (the BLOCKED_RETRY_MS gate, issue->Blocked
        // for the caller's own give-up), with one Travel.steer.blocked per BLOCKED_EMIT_MS, never a hold re-issued each tick.
        auto triggerBlocked = [&](char const* why) -> bool
        {
            if (issue)
                issue->Blocked = true;
            st.BlockedUntilMs = now + BLOCKED_RETRY_MS;
            if (BlockedEmitDue(bot->GetGUID(), now))
            {
                if (events)
                    BotEvent("Travel", "steer", "blocked").Bot(bot).Str("caller", caller)
                        .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("d2", d2).UInt("legs", st.Legs)
                        .Str("tries", Trinity::StringFormat("trigger:{}:{}", avoidedTrigger, why)).UInt("trigger", avoidedTrigger)
                        .UInt("moved", avoidMoved).Bool("flying", bot->IsFlying()).Bool("can_fly", bot->CanFly()).Bool("swimming", bot->IsInWater()).Emit();
            }
            std::lock_guard<std::mutex> lock(StateLock);
            States[guid] = st;
            return false;
        };
        if (legPath.size() >= 2 && !bot->GetTransport()
            && AvoidTeleportTriggers(bot, x, y, z, legPath, avoidedTrigger, avoidMoved, avoidStopped))
        {
            if (legPath.size() < 2)
                legPath = { G3D::Vector3(bx, by, bz), G3D::Vector3(bx, by, bz) };
            px = legPath.back().x;
            py = legPath.back().y;
            pz = legPath.back().z;
            // A stop with no ground gained before the shape: the target lies across the trigger with no side clear.
            if (avoidStopped && std::hypot(px - bx, py - by) < TRIGGER_MIN_LEG_YD)
                return Done(triggerBlocked("stopped"));
        }

        // The leg is launched on the accepted candidate's own points made to follow the standable surface
        // (BuildSurfacePath), judged again by the walk validator; a refused surface line, or no points, is the navmesh
        // walk as before (MovePoint).
        uint32 surfaceAdded = 0;
        char const* surfaceLeg = "point";
        // The points the core's spline check would refuse (DropShortSegments) and the launched points' shortest
        // segment after that, for the leg row.
        uint32 segDropped = 0;
        float segMin = -1.0f;
        {
            Movement::PointsArray surface;
            // A cast that movement would break (a mount's cast time) holds the walk: MovePoint's generator waits for it
            // (PointMovementGenerator checks IsMovementPreventedByCasting) where a launched spline would move at once and
            // interrupt the cast.
            if (bot->HasUnitState(UNIT_STATE_NOT_MOVE) || bot->IsMovementPreventedByCasting())
                surfaceLeg = "point_held";
            // The last spline leg to this target did not run: the navmesh walk instead.
            else if (st.DeadLegs)
                surfaceLeg = "spline_dead";
            else if (legPath.size() >= 2)
            {
                surfaceAdded = BuildSurfacePath(bot->GetMap(), bot->GetPhaseShift(), legPath, surface);
                bool ok = true;
                if (surfaceAdded && BotWalkValidator::CurrentMode() == BotWalkValidator::Mode::Enforce && BotWalkValidator::AppliesTo(bot))
                    ok = BotWalkValidator::Validate(bot, surface).Ok();
                if (ok)
                {
                    surface.front() = G3D::Vector3(bx, by, bz);
                    // The surface line ends before a closed door it would cross.
                    if (BotDoorRows::CutBotMove(bot, surface, "surface") != 2)
                    {
                        segDropped = DropShortSegments(surface);
                        for (size_t i = 1; i + 1 < surface.size(); ++i)
                        {
                            float const seg = (surface[i + 1] - surface[i]).length();
                            if (segMin < 0.0f || seg < segMin)
                                segMin = seg;
                        }
                        // The generator launches the spline on the bot's next movement update, after this call returns:
                        // the leg's door-cut row travels with the launch (MoveSplineInit::Launch writes it `launched` 1 through
                        // PendingDoorCut::NoteLaunch); a generator dropped before its launch writes it as a probe.
                        std::shared_ptr<PendingDoorCut> const launchRow = std::make_shared<PendingDoorCut>(std::move(legRow));
                        motion->Add(new LegGenerator(std::make_shared<Movement::PointsArray>(surface), launchRow));
                        st.LegWatch = true;
                    }
                    surfaceLeg = surfaceAdded ? "surface" : "path";
                }
                else
                    surfaceLeg = "surface_refused";
            }
            if (!std::strcmp(surfaceLeg, "point") || !std::strcmp(surfaceLeg, "point_held") || !std::strcmp(surfaceLeg, "surface_refused")
                || !std::strcmp(surfaceLeg, "spline_dead"))
            {
                // A leg set aside from a teleport trigger whose surface line was refused is blocked (the walk
                // validator refused the detour; MovePoint's own path would cross the trigger).
                if (avoidedTrigger && (!std::strcmp(surfaceLeg, "surface_refused") || !std::strcmp(surfaceLeg, "spline_dead")))
                    return Done(triggerBlocked("detour_refused"));
                motion->MovePoint(0, px, py, pz);
                st.LegWatch = !std::strcmp(surfaceLeg, "spline_dead");
            }
        }

        // A launched leg kept out of a teleport trigger (a blocked one is Travel.steer.blocked above).
        if (avoidedTrigger && events)
            BotEvent("Travel", "steer", "trigger_avoid").Bot(bot).Str("caller", caller).UInt("trigger", avoidedTrigger)
                .Str("result", avoidStopped ? "stopped" : "detour").UInt("moved", avoidMoved).UInt("points", uint32(legPath.size()))
                .Str("surface_leg", surfaceLeg).Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("leg_x", px).Real("leg_y", py).Real("leg_z", pz)
                .Real("x", bx).Real("y", by).Real("z", bz).Emit();

        if (events)
            BotEvent("Travel", "steer", "leg").Bot(bot).Str("caller", caller).Str("surface_leg", surfaceLeg).UInt("surface_added", surfaceAdded).Real("loop_yd", loopYd)
                .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
                .Real("leg_x", px).Real("leg_y", py).Real("leg_z", pz)
                .Int("turn_deg", turn).UInt("leg", st.Legs).Bool("far", far).Real("d2", d2)
                .UInt("path_type", uint32(pathType)).UInt("points", points).Real("path_len", pathLen)
                .Str("leg_cause", legCause ? legCause : "none")
                .Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none")
                .Str("walk", !walk.LastRan ? (walk.Hover ? "hover" : "skip") : BotWalkValidator::ReasonName(walk.Last.Why))
                .UInt("walk_judged", walk.Judged).UInt("walk_rejected", walk.Rejected).Real("walk_us", double(walk.Ns) / 1000.0)
                .UInt("walk_steps", walk.Last.Steps).Bool("walk_enclosed", walk.Last.Enclosed).Bool("walk_escape", walk.Escaped).Real("walk_max_below", walk.Last.MaxBelow).Real("walk_max_above", walk.Last.MaxAbove)
                .Str("walk_tries", walkTries).Str("far_plan", farPlan).Real("end_to_dst", endToDst).Str("tries", tries)
                .Bool("can_fly", bot->CanFly()).Bool("flying", bot->IsFlying())
                .Bool("in_water", bot->IsInWater()).Bool("swimming", bot->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING))
                .UInt("seg_dropped", segDropped).Real("seg_min", segMin).UInt("dead_legs", st.DeadLegs).Emit();

        if (issue)
        {
            issue->Issued = true;
            issue->X = px;
            issue->Y = py;
            issue->Z = pz;
            issue->Leg = far;
            issue->AwayLeg = awayLeg;
        }

        std::lock_guard<std::mutex> lock(StateLock);
        States[guid] = st;
        return Done(true);
    }

    bool Run()
    {
        using Stage = bool (SteerPlan::*)();
        static constexpr Stage stages[] = {
            &SteerPlan::HoldTaxi,
            &SteerPlan::HoldSpellFlight,
            &SteerPlan::LoadState,
            &SteerPlan::BreakTurningRoot,
            &SteerPlan::WalkTransportDeck,
            &SteerPlan::HoldFall,
            &SteerPlan::Retarget,
            &SteerPlan::AirLeg,
            &SteerPlan::FallToGround,
            &SteerPlan::NavLinkFirst,
            &SteerPlan::PlanInit,
            &SteerPlan::PlanLeg,
            &SteerPlan::NoteHereAndEscape,
            &SteerPlan::NavLinkStalled,
            &SteerPlan::FloorExit,
            &SteerPlan::Blocked,
            &SteerPlan::Launch,
        };
        for (Stage const stage : stages)
            if ((this->*stage)())
                return result;
        return result;
    }
};
}
}

bool BotSteer::MoveTo(Player* bot, float x, float y, float z, char const* caller, Issue* issue, float sameTargetYd, bool straightPath)
{
    if (issue)
        *issue = Issue();

    SteerPlan run(bot, x, y, z, caller, issue, sameTargetYd, straightPath);
    return run.Run();
}

bool BotSteer::GetLegStats(ObjectGuid guid, LegStats& out)
{
    std::lock_guard<std::mutex> lock(StateLock);
    auto itr = States.find(guid);
    if (itr == States.end())
        return false;
    out.Legs = itr->second.Legs;
    out.LegPathType = itr->second.LegPathType;
    return true;
}

bool BotSteer::GetWalkTarget(ObjectGuid guid, G3D::Vector3 const& splineEnd, float& x, float& y, float& z)
{
    std::lock_guard<std::mutex> lock(StateLock);
    auto itr = States.find(guid);
    if (itr == States.end())
        return false;
    SteerState const& st = itr->second;
    if (!st.Has || st.OnDeck)
        return false;
    bool const onLeg = std::hypot(splineEnd.x - st.LegX, splineEnd.y - st.LegY) < 1.5f;
    bool const onDst = std::hypot(splineEnd.x - st.DstX, splineEnd.y - st.DstY) < 1.5f;
    if (!onLeg && !onDst)
        return false;
    x = st.DstX;
    y = st.DstY;
    z = st.DstZ;
    return true;
}

bool BotSteer::SteerBeyondHorizon(Player* bot, Unit const* target, char const* caller)
{
    if (!target || target->GetMap() != bot->GetMap() || bot->GetExactDist2d(target) <= STEER_HORIZON_YD)
        return false;

    // A chase target moves: the same steering state holds while it stays within 30 yd of where it was.
    MoveTo(bot, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), caller, nullptr, 30.0f);
    return true;
}

BotSteer::PolyHit BotSteer::NearestPoly(dtNavMeshQuery const* query, float x, float y, float z, std::initializer_list<float> boxes, float vert)
{
    PolyHit hit;
    if (!query)
        return hit;

    dtQueryFilter filter;
    float const point[3] = { y, z, x };
    for (float r : boxes)
    {
        float const extents[3] = { r, vert, r };
        float closest[3] = { 0.0f, 0.0f, 0.0f };
        dtPolyRef ref = 0;
        if (dtStatusSucceed(query->findNearestPoly(point, extents, &filter, &ref, closest)) && ref)
        {
            hit.Found = true;
            hit.X = closest[2];
            hit.Y = closest[0];
            hit.Z = closest[1];
            hit.Dist = dtVdist(closest, point);
            hit.Box = r;
            break;
        }
    }
    return hit;
}

dtNavMeshQuery const* BotSteer::NavQuery(Map* map, PhaseShift const& phaseShift, float x, float y, uint32* meshMapId)
{
    uint32 const meshId = PhasingHandler::GetTerrainMapId(phaseShift, map->GetId(), map->GetTerrain(), x, y);
    if (meshMapId)
        *meshMapId = meshId;
    return MMAP::MMapManager::instance()->GetNavMeshQuery(meshId, map->GetId(), map->GetInstanceId());
}

namespace
{
    // The tests shared by the online and the saved-position probe: `map` gives the heights (static + dynamic)
    // and the navmesh; the caller has already excluded dead / flying / swimming / transport.
    BotSteer::UnderworldProbe ProbeAt(Map* map, PhaseShift const& phaseShift, float x, float y, float z)
    {
        using namespace BotSteer;
        UnderworldProbe probe;
        probe.FloorBelow = map->GetHeight(phaseShift, x, y, z + FALL_PROBE_LIFT_YD, true, DEFAULT_HEIGHT_SEARCH);
        probe.GroundZ = map->GetHeight(phaseShift, x, y, MAX_HEIGHT, true, MAX_FALL_DISTANCE);

        dtNavMeshQuery const* query = NavQuery(map, phaseShift, x, y);
        if (!query)
        {
            probe.Skip = "no_navmesh";
            return probe;
        }

        probe.Checked = true;
        probe.Nearest = NearestPoly(query, x, y, z, { 3.0f, 10.0f, 25.0f, 50.0f }, 50.0f);
        // The closest poly in 3D over the same boxes. The first box's hit is the nearest poly within 3 yd
        // horizontally at any height: in the Den of Nalorakk pit (4218.8, -5567.5, 49.2) that is a floor 49 yd below,
        // while the floor the bot fell from lies 9-13 yd away.
        for (float r : { 3.0f, 10.0f, 25.0f, 50.0f })
        {
            PolyHit const hit = NearestPoly(query, x, y, z, { r }, 50.0f);
            if (hit.Found && (!probe.Closest.Found || hit.Dist < probe.Closest.Dist))
                probe.Closest = hit;
        }
        PolyHit const close = NearestPoly(query, x, y, z, { UNDERWORLD_POLY_YD }, UNDERWORLD_POLY_YD);
        if (close.Found && close.Dist <= UNDERWORLD_POLY_YD)
            probe.NearPolyDist = close.Dist;

        bool const noFloor = !(probe.FloorBelow > INVALID_HEIGHT) || z - probe.FloorBelow > UNDERWORLD_FLOOR_YD;
        bool const groundAbove = probe.GroundZ > INVALID_HEIGHT && probe.GroundZ - z > UNDERWORLD_GROUND_ABOVE_YD;
        bool const offMesh = probe.NearPolyDist < 0.0f;
        probe.Under = noFloor && groundAbove && offMesh;
        // Stranded above the navmesh - off it, and the nearest poly well below. The ground is not read: a
        // model surface under the bot (which keeps the fall-first rule from dropping it) does not make it walkable.
        probe.Above = !probe.Under && !groundAbove && offMesh && probe.Nearest.Found && z - probe.Nearest.Z > UNDERWORLD_ABOVE_YD;
        // Below the navmesh - off it, standing on a floor (an unmeshed pit: Den of Nalorakk, the tank that fell
        // from (4237.6, -5546.6, 59.4) to the floor at z 46.6 with the closest poly 12 yd above), the closest poly above.
        // Independent of `Above` (the travel trigger's recovery prefers it).
        probe.Below = !probe.Under && offMesh && !noFloor && probe.Closest.Found && probe.Closest.Z - z > UNDERWORLD_BELOW_YD;
        return probe;
    }
}

BotSteer::UnderworldProbe BotSteer::ProbeUnderworld(Player* bot)
{
    UnderworldProbe probe;
    if (!bot->IsInWorld())
        probe.Skip = "not_in_world";
    else if (!bot->IsAlive())
        probe.Skip = "dead";
    else if (bot->IsFlying() || bot->IsInFlight())
        probe.Skip = "flying";
    else if (bot->IsInWater())
        probe.Skip = "swimming";
    else if (bot->GetTransport())
        probe.Skip = "transport";
    else
        probe = ProbeAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    return probe;
}

BotSteer::UnderworldProbe BotSteer::ProbeUnderworldAt(uint32 mapId, float x, float y, float z)
{
    UnderworldProbe probe;
    // A world map's single Map object (instance 0). Its terrain loads a missing grid (heights + vmap) on
    // demand; the navmesh tile under (x, y) is loaded the way the map loads it for a grid.
    Map* map = sMapMgr->FindMap(mapId, 0);
    if (!map || !MapManager::IsValidMapCoord(mapId, x, y, z))
    {
        probe.Skip = "no_map";
        return probe;
    }

    GridCoord const grid = Trinity::ComputeGridCoord(x, y);
    map->GetTerrain()->LoadMMap(map->GetInstanceId(), int32(MAX_NUMBER_OF_GRIDS - 1 - grid.x_coord), int32(MAX_NUMBER_OF_GRIDS - 1 - grid.y_coord));
    return ProbeAt(map, PhasingHandler::GetEmptyPhaseShift(), x, y, z);
}

bool BotSteer::RecoverUnderworld(Player* bot, char const* trigger, UnderworldProbe const& probe)
{
    // `below` only from the travel trigger, and there ahead of `above` (the closest floor, not one far under).
    bool const below = !probe.Under && probe.Below && !std::strcmp(trigger, "travel");
    if (!(probe.Under || probe.Above || below) || bot->IsBeingTeleported())
        return false;
    char const* const kind = probe.Under ? "under" : below ? "below" : "above";

    uint32 const mapId = bot->GetMapId();
    float const fx = bot->GetPositionX(), fy = bot->GetPositionY(), fz = bot->GetPositionZ();
    char const* method = nullptr;
    WorldLocation to;

    // Below the navmesh - the closest poly above (the floor the bot fell from)
    if (below)
    {
        method = "nearest_poly";
        to.WorldRelocate(mapId, probe.Closest.X, probe.Closest.Y, probe.Closest.Z, bot->GetOrientation());
    }
    // Above the navmesh - the nearest poly below (the floor the bot is stranded over)
    else if (probe.Above && probe.Nearest.Found)
    {
        method = "nearest_poly";
        to.WorldRelocate(mapId, probe.Nearest.X, probe.Nearest.Y, probe.Nearest.Z, bot->GetOrientation());
    }

    // a) the ground above, when the navmesh reaches it
    if (probe.Under && probe.GroundZ > INVALID_HEIGHT)
    {
        PolyHit const atGround = NearestPoly(NavQuery(bot->GetMap(), bot->GetPhaseShift(), fx, fy), fx, fy, probe.GroundZ,
            { UNDERWORLD_GROUND_POLY_YD }, UNDERWORLD_GROUND_POLY_YD);
        if (atGround.Found && atGround.Dist <= UNDERWORLD_GROUND_POLY_YD)
        {
            method = "ground";
            to.WorldRelocate(mapId, fx, fy, probe.GroundZ, bot->GetOrientation());
        }
    }

    // In an instance the top-down ground at (x, y) is often the roof over the dungeon (the Den of
    // Nalorakk: a bot that fell at 4593.7,-5094.6,33.9 was put on the mountain top at z 210.7 while the nearest
    // floor polygon was 65 yd away at z 77.5). There the floor the bot fell from is the nearest navmesh polygon in
    // 3D (the probe's growing box, widened once when the 50 yd box found none); the ground is kept only when it is
    // at least as near as that polygon.
    if (probe.Under && bot->GetMap()->Instanceable())
    {
        PolyHit nearest = probe.Nearest;
        if (!nearest.Found)
            nearest = NearestPoly(NavQuery(bot->GetMap(), bot->GetPhaseShift(), fx, fy), fx, fy, fz,
                { UNDERWORLD_INSTANCE_POLY_YD }, UNDERWORLD_INSTANCE_POLY_YD);
        float const groundYd = method ? std::fabs(probe.GroundZ - fz) : std::numeric_limits<float>::max();
        if (nearest.Found && nearest.Dist < groundYd)
        {
            method = "nearest_poly";
            to.WorldRelocate(mapId, nearest.X, nearest.Y, nearest.Z, bot->GetOrientation());
        }
    }

    // b) the nearest graveyard for the bot's team, c) the homebind
    if (!method)
        to = SafeSpot(bot, method);

    bool const ok = TeleportToSafeSpot(bot, to);

    BotEvent("Travel", "underworld", "recovered").Bot(bot).Str("kind", kind).Str("trigger", trigger).UInt("map", mapId)
        .Str("from", Trinity::StringFormat("{:.1f},{:.1f},{:.1f}", fx, fy, fz))
        .Real("ground_z", probe.GroundZ).Real("floor_below", probe.FloorBelow)
        .Real("nearest_poly_dist", probe.Nearest.Found ? probe.Nearest.Dist : -1.0f)
        .Real("closest_poly_dist", probe.Closest.Found ? probe.Closest.Dist : -1.0f)
        .Real("closest_poly_z", probe.Closest.Found ? probe.Closest.Z : -200000.0f)
        .Real("nearest_poly_z", probe.Nearest.Found ? probe.Nearest.Z : -200000.0f).Str("method", method)
        .Str("to", Trinity::StringFormat("{:.1f},{:.1f},{:.1f}", to.GetPositionX(), to.GetPositionY(), to.GetPositionZ()))
        .UInt("to_map", to.GetMapId()).Bool("teleported", ok).Emit();
    TC_LOG_INFO("bots", "Bot '{}' Travel.underworld.recovered kind={} trigger={} map={} from={:.1f},{:.1f},{:.1f} ground_z={:.2f} floor_below={:.2f} "
        "nearest_poly_dist={:.1f} method={} to={:.1f},{:.1f},{:.1f} to_map={} teleported={}", bot->GetName(), kind, trigger,
        mapId, fx, fy, fz, probe.GroundZ, probe.FloorBelow, probe.Nearest.Found ? probe.Nearest.Dist : -1.0f, method ? method : "none",
        to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), to.GetMapId(), uint32(ok));

    return ok;
}

WorldLocation BotSteer::SafeSpot(Player* bot, char const*& method)
{
    // The nearest graveyard for the bot's team (TrinityCore's own graveyard choice). A zone without a graveyard_zone
    // row for the team gets the team's default graveyard, which can lie on another map: a graveyard off the bot's map is
    // kept only when no spot on its map is found.
    WorldSafeLocsEntry const* graveyard = sObjectMgr->GetClosestGraveyard(WorldLocation(bot->GetMapId(), bot->GetPositionX(),
        bot->GetPositionY(), bot->GetPositionZ()), bot->GetTeam(), bot);
    if (graveyard && graveyard->Loc.GetMapId() == bot->GetMapId())
    {
        method = "graveyard";
        return graveyard->Loc;
    }
    // else the homebind on the bot's map
    if (bot->m_homebind.GetMapId() == bot->GetMapId())
    {
        method = "homebind";
        return bot->m_homebind;
    }
    // else the nearest flight master of the bot's team on its map
    if (uint32 const nodeId = sObjectMgr->GetNearestTaxiNode(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
        bot->GetMapId(), bot->GetTeam()))
        if (TaxiNodesEntry const* node = sTaxiNodesStore.LookupEntry(nodeId))
        {
            method = "flight_master";
            return WorldLocation(bot->GetMapId(), node->Pos.X, node->Pos.Y, node->Pos.Z, bot->GetOrientation());
        }
    // else the graveyard on another map, else the homebind
    if (graveyard)
    {
        method = "graveyard";
        return graveyard->Loc;
    }
    method = "homebind";
    return bot->m_homebind;
}

bool BotSteer::TeleportToSafeSpot(Player* bot, WorldLocation const& to)
{
    bool const ok = to.GetMapId() == bot->GetMapId()
        ? (bot->NearTeleportTo(to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), bot->GetOrientation()), true)
        : bot->TeleportTo(to);
    if (!ok)
        return false;

    // The walk re-plans from the new position: the steering state (target, leg, blocked back-off) starts over.
    std::lock_guard<std::mutex> lock(StateLock);
    States.erase(bot->GetGUID());
    BlockedRuns.erase(bot->GetGUID());
    BlockedEmits.erase(bot->GetGUID());
    return true;
}

void BotSteer::NoteAirLanding(Player* bot)
{
    if (!PendingAirLandings.load(std::memory_order_relaxed))
        return;
    G3D::Vector3 end;
    {
        std::lock_guard<std::mutex> lock(StateLock);
        auto const it = AirLandings.find(bot->GetGUID());
        if (it == AirLandings.end() || !bot->movespline->Finalized())
            return;
        end = it->second;
        AirLandings.erase(it);
        PendingAirLandings.store(AirLandings.size(), std::memory_order_relaxed);
        auto const st = States.find(bot->GetGUID());
        if (st != States.end())
            st->second.AirLand = false;
    }
    // Only where the air leg ended: a spline something else launched since then (a routed flight) ends elsewhere.
    float const dist = bot->GetExactDist(end.x, end.y, end.z);
    bool const flying = bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING);
    bool const cleared = flying && dist <= 3.0f;
    if (cleared)
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    if (sBotEventLog->Enabled())
        BotEvent("Travel", "steer", "air_land").Bot(bot).Bool("cleared", cleared).Bool("was_flying", flying).Real("dist", dist)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .Real("end_x", end.x).Real("end_y", end.y).Real("end_z", end.z)
            .Real("ground_z", bot->GetMap()->GetHeight(bot->GetPhaseShift(), end.x, end.y, end.z + AIR_LAND_YD, true, 50.0f)).Emit();
}

bool BotSteer::HasHeadroom(Map* map, PhaseShift const& phaseShift, float x, float y, float z)
{
    return map->isInLineOfSight(phaseShift, x, y, z + SURFACE_EPS_YD, x, y, z + SURFACE_HEADROOM_YD, LINEOFSIGHT_ALL_CHECKS,
        VMAP::ModelIgnoreFlags::M2);
}

float BotSteer::NextSurfaceDown(Map* map, PhaseShift const& phaseShift, float x, float y, float from)
{
    constexpr float SEARCH_YD = 500.0f;
    constexpr uint32 MAX_LAYERS = 8;
    float h = map->GetHeight(phaseShift, x, y, from, true, SEARCH_YD);
    // A hole in the terrain (a cave's mouth): a model floor past the search depth is the only ground there is.
    if (!(h > INVALID_HEIGHT))
        return map->GetHeight(phaseShift, x, y, from, true, 2.0f * MAX_HEIGHT);
    if (from - h <= SEARCH_YD)
        return h;
    // Only the terrain answers from past the search depth: a model floor deeper than that (a building far under a zone's
    // sky shell) is found by searching on from the depth reached.
    for (float top = from - SEARCH_YD; top > h + SURFACE_EPS_YD; top -= SEARCH_YD)
    {
        float const model = map->GetHeight(phaseShift, x, y, top, true, SEARCH_YD);
        if (model > h + SURFACE_EPS_YD && top - model <= SEARCH_YD)
            return model;
    }
    // Up through what lies on the terrain to the surface with standing room.
    for (uint32 i = 0; i < MAX_LAYERS && !HasHeadroom(map, phaseShift, x, y, h); ++i)
    {
        float const over = map->GetHeight(phaseShift, x, y, h + SURFACE_HEADROOM_YD, true, SURFACE_HEADROOM_YD);
        if (!(over > h + SURFACE_EPS_YD))
            break;
        h = over;
    }
    return h;
}

float BotSteer::TopSurface(Map* map, PhaseShift const& phaseShift, float x, float y, float z)
{
    // Map::GetHeight drops terrain above the probe, so the terrain is read on its own too.
    return std::max(map->GetHeight(phaseShift, x, y, z + SKY_MODEL_YD, true, MAX_FALL_DISTANCE), map->GetGridHeight(phaseShift, x, y));
}

float BotSteer::UnstoodDropFloor(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float maxDrop)
{
    float const nan = std::numeric_limits<float>::quiet_NaN();
    // The surface at the feet: the first one at or under z (a probe from just above it).
    float const feet = map->GetHeight(phaseShift, x, y, z + SURFACE_EPS_YD, true, UNSTOOD_FEET_YD + SURFACE_EPS_YD);
    if (!(feet > INVALID_HEIGHT) || z - feet > UNSTOOD_FEET_YD || HasHeadroom(map, phaseShift, x, y, feet))
        return nan;
    // The next surface down must be standable: a second surface without headroom is more geometry in the way.
    float const floor = map->GetHeight(phaseShift, x, y, feet - SURFACE_EPS_YD, true, maxDrop);
    if (!(floor > INVALID_HEIGHT) || floor >= feet || z - floor > maxDrop || !HasHeadroom(map, phaseShift, x, y, floor))
        return nan;
    return floor;
}

bool BotSteer::EyesMeetAt(Map const* map, PhaseShift const& phase, float x, float y, float ez, float ux, float uy, float uz)
{
    return map->isInLineOfSight(phase, x, y, ez, ux, uy, uz, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2)
        && map->isInLineOfSight(phase, ux, uy, uz, x, y, ez, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2);
}

float BotSteer::EyeZ(Map const* map, PhaseShift const& phase, float x, float y, float z, float height)
{
    // The floor the unit stands on: the map's or a gameobject's top surface under a probe from a step up over the feet
    // (`Map::GetHeight` takes the higher of the two). A unit on a gameobject floor stands at or sunk into it, up to its
    // step height; its eye is measured from that floor's top, and the ceiling probe starts over it.
    float base = z;
    float const floor = const_cast<Map*>(map)->GetHeight(phase, x, y, z + SURFACE_STEP_UP_YD, true, 2.0f * SURFACE_STEP_UP_YD);
    if (floor > INVALID_HEIGHT && floor > z && floor - z <= SURFACE_STEP_UP_YD)
        base = floor;
    float const stepTop = z + SURFACE_STEP_UP_YD;
    while (true)
    {
        float const low = base + EYE_FEET_YD;
        float const top = base + height;
        if (top <= low || map->isInLineOfSight(phase, x, y, low, x, y, top, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2))
            return top;
        // The first surface over the feet: the shortest upward probe that is blocked (a longer one holds every surface a
        // shorter one does), to a hundredth of a yard.
        float clear = low, blocked = top;
        while (blocked - clear > 0.01f)
        {
            float const mid = 0.5f * (clear + blocked);
            if (map->isInLineOfSight(phase, x, y, low, x, y, mid, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2))
                clear = mid;
            else
                blocked = mid;
        }
        // A surface within a step of the feet that the height query did not return (a gameobject's face the unit stands
        // inside: the Pit of Fangs Causeway's planks over its collision top) is a floor too: the eye is measured over it.
        if (blocked <= stepTop)
        {
            base = blocked;
            continue;
        }
        return std::max(low, clear - EYE_CEILING_YD);
    }
}

bool BotSteer::EyesMeet(Map const* map, PhaseShift const& phase, float x, float y, float ez, Unit const* unit)
{
    float ux, uy, uz;
    if (unit->GetTypeId() == TYPEID_PLAYER)
    {
        ux = unit->GetPositionX();
        uy = unit->GetPositionY();
        uz = EyeZ(map, phase, ux, uy, unit->GetPositionZ(), unit->GetCollisionHeight());
    }
    else
        unit->GetHitSpherePointFor({ x, y, ez }, ux, uy, uz);
    return EyesMeetAt(map, phase, x, y, ez, ux, uy, uz);
}

bool BotSteer::UnitsEyesMeet(Unit const* viewer, Unit const* unit)
{
    return EyesMeet(viewer->GetMap(), viewer->GetPhaseShift(), viewer->GetPositionX(), viewer->GetPositionY(),
        EyeZ(viewer->GetMap(), viewer->GetPhaseShift(), viewer->GetPositionX(), viewer->GetPositionY(), viewer->GetPositionZ(),
            viewer->GetCollisionHeight()), unit);
}

bool BotSteer::MeshRay(Map* map, PhaseShift const& phaseShift, float ax, float ay, float az, float& x, float& y, float& z,
    bool& hit, float pullBack)
{
    hit = false;
    dtNavMeshQuery const* const query = NavQuery(map, phaseShift, ax, ay);
    if (!query)
        return false;
    // A bot's own path filter (PathGenerator::CreateFilter for a bot session): ground and water, never magma or slime,
    // plus the map's forced flags.
    dtQueryFilter filter;
    filter.setIncludeFlags(uint16(NAV_GROUND | NAV_WATER) | map->GetForceEnabledNavMeshFilterFlags());
    filter.setExcludeFlags(map->GetForceDisabledNavMeshFilterFlags());
    // Detour's axis order is (y, z, x).
    float const start[3] = { ay, az, ax };
    float const extents[3] = { MESH_RAY_START_2D_YD, MESH_RAY_START_Z_YD, MESH_RAY_START_2D_YD };
    float startPt[3] = { 0.0f, 0.0f, 0.0f };
    dtPolyRef startRef = 0;
    if (!dtStatusSucceed(query->findNearestPoly(start, extents, &filter, &startRef, startPt)) || !startRef
        || std::fabs(startPt[1] - az) > MESH_RAY_START_Z_YD)
        return false;
    float const end[3] = { y, startPt[1], x };
    float t = 0.0f;
    float normal[3] = { 0.0f, 0.0f, 0.0f };
    dtPolyRef polys[64];
    int count = 0;
    if (!dtStatusSucceed(query->raycast(startRef, startPt, end, &filter, &t, normal, polys, &count, 64)))
        return false;
    float const length = std::hypot(end[0] - startPt[0], end[2] - startPt[2]);
    float reach = 1.0f;
    if (t <= 1.0f)
    {
        hit = true;
        reach = length > 0.0f ? std::max(0.0f, t - pullBack / length) : 0.0f;
    }
    float at[3] = { startPt[0] + (end[0] - startPt[0]) * reach, startPt[1], startPt[2] + (end[2] - startPt[2]) * reach };
    // The polygon the ray ends on gives the height; a point pulled back may lie on an earlier one of the visited corridor.
    float height = startPt[1];
    bool found = false;
    for (int i = count - 1; i >= 0 && !found; --i)
        found = dtStatusSucceed(query->getPolyHeight(polys[i], at, &height));
    if (!found)
    {
        float closest[3] = { at[0], at[1], at[2] };
        if (count > 0 && dtStatusSucceed(query->closestPointOnPoly(polys[count - 1], at, closest, nullptr)))
            height = closest[1];
    }
    x = at[2];
    y = at[0];
    z = height;
    return true;
}

float BotSteer::NavFloorZ(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float box, float vert)
{
    PolyHit const hit = NearestPoly(NavQuery(map, phaseShift, x, y), x, y, z, { box }, vert);
    if (!hit.Found || std::fabs(hit.Z - z) > vert)
        return std::numeric_limits<float>::quiet_NaN();
    return hit.Z;
}

bool BotSteer::LiquidPolyAt(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float vert)
{
    dtNavMeshQuery const* const query = NavQuery(map, phaseShift, x, y);
    if (!query)
        return false;
    dtQueryFilter filter;
    filter.setIncludeFlags(NAV_WATER | NAV_MAGMA_SLIME);
    float const point[3] = { y, z, x };
    float const extents[3] = { 1.0f, vert, 1.0f };
    float closest[3] = { 0.0f, 0.0f, 0.0f };
    dtPolyRef ref = 0;
    return dtStatusSucceed(query->findNearestPoly(point, extents, &filter, &ref, closest)) && ref && std::fabs(closest[1] - z) <= vert;
}

BotSteer::SurfaceRead BotSteer::ReadSurface(Map* map, PhaseShift const& phaseShift, float x, float y, float z)
{
    SurfaceRead read;
    read.Surface = map->GetHeight(phaseShift, x, y, z + SURFACE_STEP_UP_YD, true, SURFACE_STEP_UP_YD + 50.0f);
    read.FloorBelow = map->GetHeight(phaseShift, x, y, z + SURFACE_EPS_YD, true, 50.0f);
    if (read.Surface > INVALID_HEIGHT && read.Surface > z + SURFACE_EPS_YD)
    {
        read.Depth = read.Surface - z;
        read.Headroom = HasHeadroom(map, phaseShift, x, y, read.Surface);
    }
    else if (read.Surface > INVALID_HEIGHT)
        read.Headroom = true;
    return read;
}

bool BotSteer::IndoorsAt(Map* map, PhaseShift const& phaseShift, float x, float y, float z)
{
    SurfaceRead const read = ReadSurface(map, phaseShift, x, y, z);
    float const at = (read.Depth > 0.0f && read.Headroom) ? read.Surface : z;
    PositionFullTerrainStatus status;
    map->GetFullTerrainStatusForPosition(phaseShift, x, y, at, status);
    return status.wmoLocation && !status.outdoors;
}

bool BotSteer::IndoorColumn(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float maxBelowYd)
{
    constexpr float LANDING_YD = 3.0f;      // the first surface this close under the point makes it a landing point
    float const top = map->GetHeight(phaseShift, x, y, z + SURFACE_LIFT_YD, true, 50.0f);
    if (!(top > INVALID_HEIGHT) || z - top > LANDING_YD)
        return false;
    float from = z + SURFACE_LIFT_YD;
    for (uint32 i = 0; i < 16; ++i)
    {
        float const h = map->GetHeight(phaseShift, x, y, from, true, 200.0f);
        if (!(h > INVALID_HEIGHT) || h >= from || top - h > maxBelowYd)
            return false;
        from = h - SURFACE_EPS_YD;
        if (!HasHeadroom(map, phaseShift, x, y, h))
            continue;                       // a slab's underside, not a floor
        PositionFullTerrainStatus status;
        map->GetFullTerrainStatusForPosition(phaseShift, x, y, h, status);
        if (!status.wmoLocation)
            return false;                   // the terrain (or a surface of no building): the column left the building
        if (!status.outdoors)
            return true;
    }
    return false;
}

namespace
{
    // The deepest under-surface position of the bot's current window (before KeepOnSurface moved it, and
    // where it was left), emitted at most every SURFACE_EMIT_MS as one Travel.surface.under row.
    struct SurfaceWindow
    {
        uint32 OpenedMs = 0;
        uint32 Samples = 0, Snapped = 0;
        float Depth = 0.0f, Left = 0.0f, Above = 0.0f, AboveX = 0.0f, AboveY = 0.0f, AboveZ = 0.0f, AboveFloor = 0.0f;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, Surface = 0.0f, FloorBelow = 0.0f;
        bool Headroom = false, OutCore = false, OutRaw = false, OutSurface = false, Mounted = false, Moving = false, Casting = false;
        uint32 AreaCore = 0, AreaRaw = 0, AreaSurface = 0;
        int32 GroupRaw = -1, GroupSurface = -1;
        // Every ground sample on a live spline, under a surface or not: the core's own cached reads.
        uint32 WalkSamples = 0, WalkOutCore = 0, WalkAreaOther = 0, WalkAreaCore = 0, WalkFlySpline = 0;  // fly_spline: the snap skips it
        float WalkMaxAbove = 0.0f;
        float OutX = 0.0f, OutY = 0.0f, OutZ = 0.0f, OutFloor = 0.0f;   // the last sample the core read outdoors
        int32 OutGroup = -1;
        bool OutFly = false;
    };
    std::mutex SurfaceLock;
    std::unordered_map<ObjectGuid, SurfaceWindow> SurfaceWindows;   // under SurfaceLock
    std::atomic<size_t> OpenSurfaceWindows{ 0 };                   // its size (no lock while 0)
    constexpr uint32 SURFACE_EMIT_MS = 1000;
    constexpr float SURFACE_REPORT_YD = 0.1f;   // a position this far or more under its surface is reported

    // Emits and closes the bot's window once it is SURFACE_EMIT_MS old. Under SurfaceLock.
    void FlushSurfaceWindow(Player* bot, uint32 now)
    {
        auto const it = SurfaceWindows.find(bot->GetGUID());
        if (it == SurfaceWindows.end() || getMSTimeDiff(it->second.OpenedMs, now) < SURFACE_EMIT_MS)
            return;
        SurfaceWindow const& w = it->second;
        if (w.WalkSamples)
            BotEvent("Travel", "surface", "walk").Bot(bot).UInt("samples", w.WalkSamples).UInt("outdoors_core", w.WalkOutCore)
                .UInt("area_core", w.WalkAreaCore).UInt("area_other", w.WalkAreaOther).UInt("fly_spline", w.WalkFlySpline).Real("max_above", w.WalkMaxAbove)
                .Real("out_x", w.OutX).Real("out_y", w.OutY).Real("out_z", w.OutZ).Real("out_floor", w.OutFloor).Int("out_group", w.OutGroup)
                .Bool("out_fly_spline", w.OutFly).UInt("under_samples", w.Samples).UInt("window_ms", getMSTimeDiff(w.OpenedMs, now)).Emit();
        if (w.Samples)
        {
            BotEvent("Travel", "surface", "under").Bot(bot).Real("depth", w.Depth).Real("left", w.Left).UInt("snapped", w.Snapped)
                .Real("at_x", w.X).Real("at_y", w.Y).Real("at_z", w.Z)
                .Real("surface", w.Surface).Real("floor_below", w.FloorBelow).Bool("headroom", w.Headroom).Real("above", w.Above).Real("above_x", w.AboveX).Real("above_y", w.AboveY).Real("above_z", w.AboveZ)
                .Real("above_floor", w.AboveFloor).UInt("samples", w.Samples)
                .UInt("window_ms", getMSTimeDiff(w.OpenedMs, now))
                .Bool("outdoors_core", w.OutCore).UInt("area_core", w.AreaCore)
                .Bool("outdoors_no_offset", w.OutRaw).UInt("area_no_offset", w.AreaRaw).Int("group_no_offset", w.GroupRaw)
                .Bool("outdoors_surface", w.OutSurface).UInt("area_surface", w.AreaSurface).Int("group_surface", w.GroupSurface)
                .Bool("mounted", w.Mounted).Bool("moving", w.Moving).Bool("casting", w.Casting).Emit();
        }
        SurfaceWindows.erase(it);
        OpenSurfaceWindows.store(SurfaceWindows.size(), std::memory_order_relaxed);
    }
}

namespace
{
    /// The standable surface a walking line's point (x, y, lineZ) is on: the first surface at or under
    /// lineZ + SURFACE_PATH_REACH_YD, when it is within reach of the line and has headroom (a stair tread over the line);
    /// a slab's underside over the line gives way to the surface under the line. NaN when none is within reach.
    float SurfacePathZ(Map* map, PhaseShift const& ps, float x, float y, float lineZ)
    {
        using BotSteer::SinksUnderPassedFloor;
        constexpr float R = BotSteer::SURFACE_PATH_REACH_YD;
        float const top = map->GetHeight(ps, x, y, lineZ + R, true, 2.0f * R);
        if (top > INVALID_HEIGHT && std::fabs(top - lineZ) <= R)
        {
            if (top <= lineZ + BotSteer::SURFACE_EPS_YD || BotSteer::HasHeadroom(map, ps, x, y, top))
                return top;
            float const under = map->GetHeight(ps, x, y, lineZ + BotSteer::SURFACE_EPS_YD, true, R);
            if (under > INVALID_HEIGHT && lineZ - under <= R && BotSteer::HasHeadroom(map, ps, x, y, under)
                && !SinksUnderPassedFloor(top, under, lineZ))
                return under;
        }
        return std::numeric_limits<float>::quiet_NaN();
    }
}

float BotSteer::CutLoops(Movement::PointsArray& path)
{
    auto const lengthOf = [](Movement::PointsArray const& points)
    {
        float yd = 0.0f;
        for (std::size_t i = 1; i < points.size(); ++i)
            yd += (points[i] - points[i - 1]).length();
        return yd;
    };
    Movement::PointsArray out;
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        out.push_back(path[i]);
        for (std::size_t j = path.size() - 1; j > i; --j)
            if ((path[j] - path[i]).length() <= PATH_SAME_YD)
            {
                i = j;
                break;
            }
    }
    if (out.size() < 2 || out.size() == path.size())
        return 0.0f;
    out.back() = path.back();
    float const cut = lengthOf(path) - lengthOf(out);
    path = std::move(out);
    return cut;
}

uint32 BotSteer::BuildSurfacePath(Map* map, PhaseShift const& ps, Movement::PointsArray const& path, Movement::PointsArray& out)
{
    BotPerf::Scope const perfScope(BotPerf::Id::SurfacePath);
    out.clear();
    if (path.size() < 2)
    {
        out = path;
        return 0;
    }
    uint32 added = 0;
    out.push_back(path.front());
    // The surface at a point of the line a->b at fraction t, or the line's own z (off is its gap to the line).
    auto const at = [&](G3D::Vector3 const& a, G3D::Vector3 const& b, float t, float& off) -> G3D::Vector3
    {
        G3D::Vector3 p = a + (b - a) * t;
        float const z = SurfacePathZ(map, ps, p.x, p.y, p.z);
        off = std::isnan(z) ? 0.0f : std::fabs(z - p.z);
        if (!std::isnan(z))
            p.z = z;
        return p;
    };
    for (size_t i = 1; i < path.size(); ++i)
    {
        G3D::Vector3 const& a = path[i - 1];
        G3D::Vector3 const& b = path[i];
        float const len2d = std::hypot(b.x - a.x, b.y - a.y);
        uint32 const n = std::max<uint32>(1, uint32(std::ceil(len2d / SURFACE_PATH_STEP_YD)));
        float prevOff = 0.0f;
        for (uint32 k = 1; k < n; ++k)
        {
            float const t = float(k) / float(n);
            float off = 0.0f;
            G3D::Vector3 const p = at(a, b, t, off);
            if (off > SURFACE_PATH_OFF_YD || prevOff > SURFACE_PATH_OFF_YD)
            {
                // Half a step back: a tread edge between two samples, where the line from the last point dips under it.
                float midOff = 0.0f;
                G3D::Vector3 const m = at(a, b, (float(k) - 0.5f) / float(n), midOff);
                G3D::Vector3 const& last = out.back();
                float const lineAtMid = last.z + (p.z - last.z) * 0.5f;
                if (midOff > SURFACE_PATH_OFF_YD && std::fabs(m.z - lineAtMid) > SURFACE_PATH_OFF_YD)
                {
                    out.push_back(m);
                    ++added;
                }
                out.push_back(p);
                ++added;
            }
            prevOff = off;
        }
        // The path's own corner: PathGenerator's points lie on the navmesh's detail surface, which runs up to ~1.6 yd
        // under a stair's treads (Mortwake's Tower: the corner at (-11151.9, 548.9, 40.63) under the 42.01 tread).
        G3D::Vector3 corner = b;
        float const cz = SurfacePathZ(map, ps, b.x, b.y, b.z);
        if (!std::isnan(cz) && std::fabs(cz - b.z) > SURFACE_PATH_OFF_YD)
        {
            corner.z = cz;
            ++added;
        }
        out.push_back(corner);
    }
    if (added)
        BotPerf::CountActed(BotPerf::Id::SurfacePath);
    return added;
}

float BotSteer::GroundSnapZ(Map* map, PhaseShift const& ps, float x, float y, float splineZ, float currentZ)
{
    BotPerf::Scope const perfScope(BotPerf::Id::GroundSnap);
    float const bottom = splineZ - SURFACE_PATH_REACH_YD;
    // The reach is measured from the spline, never from the bot's own z. A search from currentZ + reach would
    // step up to 1.5 yd per update, so the lift above the spline would grow without bound onto overhead surfaces.
    float const cap = splineZ + GROUND_SNAP_REACH_YD;
    // A bot already standing above the cap (the spline's line dives under the floor it walks, toward a lower corner)
    // stays on that floor while it is under its feet: the first standable surface at or under currentZ, down to the
    // cap. Only SURFACE_EPS_YD over currentZ is read, so this never steps up onto another surface; at the floor's edge
    // nothing is found and the search below takes it down to the surface under the spline.
    if (currentZ > cap)
    {
        float const top = currentZ + SURFACE_EPS_YD;
        float const h = map->GetHeight(ps, x, y, top, true, top - cap);
        if (h > INVALID_HEIGHT && h >= cap && h <= top && HasHeadroom(map, ps, x, y, h))
        {
            BotPerf::CountActed(BotPerf::Id::GroundSnap);
            return h;
        }
    }
    float from = cap;
    float passed = std::numeric_limits<float>::quiet_NaN();
    // Down the column from the top of the reach: a surface without headroom is a slab's underside (or a surface under
    // a low model), passed for the next one under it.
    for (uint32 i = 0; i < 4 && from > bottom; ++i)
    {
        float const h = map->GetHeight(ps, x, y, from, true, from - bottom);
        if (!(h > INVALID_HEIGHT) || h < bottom || h > from)
            break;
        if (HasHeadroom(map, ps, x, y, h))
        {
            if (SinksUnderPassedFloor(passed, h, splineZ))
                return std::numeric_limits<float>::quiet_NaN();
            if (std::fabs(h - splineZ) > SURFACE_EPS_YD)
                BotPerf::CountActed(BotPerf::Id::GroundSnap);
            return h;
        }
        if (std::isnan(passed))
            passed = h;
        from = h - SURFACE_EPS_YD;
    }
    return std::numeric_limits<float>::quiet_NaN();
}

void BotSteer::KeepOnSurface(Player* bot)
{
    // The Travel.surface.under diagnostic only: every probe below is skipped unless Bot.Questing.Debug is on.
    if (!sBotConfig->Questing.Debug)
        return;
    BotPerf::Scope const perfScope(BotPerf::Id::KeepOnSurface);
    if (OpenSurfaceWindows.load(std::memory_order_relaxed))
    {
        std::lock_guard<std::mutex> lock(SurfaceLock);
        FlushSurfaceWindow(bot, getMSTime());
    }
    if (!bot->IsInWorld() || !bot->IsAlive() || bot->IsFlying() || bot->IsInFlight() || bot->IsFalling()
        || bot->GetTransport() || bot->GetVehicle() || bot->IsInWater() || bot->IsBeingTeleported())
        return;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const x = bot->GetPositionX(), y = bot->GetPositionY(), z = bot->GetPositionZ();
    SurfaceRead const read = ReadSurface(map, ps, x, y, z);
    // A sample on a live spline counts toward Travel.surface.walk: the core's cached outdoors flag and area.
    if (sBotEventLog->Enabled() && !bot->movespline->Finalized())
    {
        uint32 const nowW = getMSTime();
        std::lock_guard<std::mutex> lockW(SurfaceLock);
        SurfaceWindow& ww = SurfaceWindows[bot->GetGUID()];
        if (!ww.Samples && !ww.WalkSamples)
            ww.OpenedMs = nowW;
        if (!ww.WalkSamples)
            ww.WalkAreaCore = bot->GetAreaId();
        else if (bot->GetAreaId() != ww.WalkAreaCore)
            ++ww.WalkAreaOther;
        ++ww.WalkSamples;
        if (bot->IsOutdoors())
        {
            ++ww.WalkOutCore;
            ww.OutX = x; ww.OutY = y; ww.OutZ = z; ww.OutFloor = read.FloorBelow;
            ww.OutGroup = bot->GetCurrentWmo() ? bot->GetCurrentWmo()->GroupId : -1;
            ww.OutFly = bot->movespline->isFlying();
        }
        if (bot->movespline->isFlying())
            ++ww.WalkFlySpline;
        if (read.Depth < SURFACE_EPS_YD && read.FloorBelow > INVALID_HEIGHT)
            ww.WalkMaxAbove = std::max(ww.WalkMaxAbove, z - read.FloorBelow);
        OpenSurfaceWindows.store(SurfaceWindows.size(), std::memory_order_relaxed);
    }
    if (read.Depth < SURFACE_EPS_YD)
    {
        // Not under a surface: how high above the standable floor under it (a walking leg's line over the treads).
        if (!sBotEventLog->Enabled() || bot->movespline->Finalized() || read.FloorBelow <= INVALID_HEIGHT)
            return;
        float const above = z - read.FloorBelow;
        if (above < SURFACE_REPORT_YD)
            return;
        uint32 const nowA = getMSTime();
        std::lock_guard<std::mutex> lockA(SurfaceLock);
        SurfaceWindow& wa = SurfaceWindows[bot->GetGUID()];
        if (!wa.Samples && !wa.WalkSamples)
            wa.OpenedMs = nowA;
        ++wa.Samples;
        if (above > wa.Above)
        {
            wa.Above = above;
            wa.AboveX = x; wa.AboveY = y; wa.AboveZ = z; wa.AboveFloor = read.FloorBelow;
        }
        OpenSurfaceWindows.store(SurfaceWindows.size(), std::memory_order_relaxed);
        return;
    }
    // Standing on a floor of its own (a standable surface at its feet, a table or a beam above it): not under.
    bool const standing = read.FloorBelow > INVALID_HEIGHT && read.FloorBelow >= z - SURFACE_EPS_YD
        && HasHeadroom(map, ps, x, y, read.FloorBelow);
    bool const snap = read.Headroom && !standing;
    // What the core reads at the position before it is moved: the cached IsOutdoors / area of the last position update,
    // and what it would read without the WMO query's Z_OFFSET_FIND_HEIGHT lift.
    bool const events = sBotEventLog->Enabled() && read.Depth >= SURFACE_REPORT_YD && !standing;
    bool outCore = false, outRaw = false;
    uint32 areaCore = 0, areaRaw = 0;
    int32 groupRaw = -1;
    if (events)
    {
        PositionFullTerrainStatus raw;
        map->GetFullTerrainStatusForPosition(ps, x, y, z - Z_OFFSET_FIND_HEIGHT, raw, {}, bot->GetCollisionHeight());
        outCore = bot->IsOutdoors();
        areaCore = bot->GetAreaId();
        outRaw = raw.outdoors;
        areaRaw = raw.areaId;
        groupRaw = raw.wmoLocation ? raw.wmoLocation->GroupId : -1;
    }
    // The position is not moved (a walking leg's points follow the surface: BuildSurfacePath); `snap` only
    // says whether the surface over it is a standable one, for the report.
    if (!events)
        return;

    uint32 const now = getMSTime();
    std::lock_guard<std::mutex> lock(SurfaceLock);
    SurfaceWindow& w = SurfaceWindows[bot->GetGUID()];
    if (!w.Samples && !w.WalkSamples)
        w.OpenedMs = now;
    ++w.Samples;
    if (snap)
        ++w.Snapped;    // under a standable surface (no longer moved onto it)
    w.Left = std::max(w.Left, read.Depth);
    if (read.Depth > w.Depth)
    {
        PositionFullTerrainStatus top;
        map->GetFullTerrainStatusForPosition(ps, x, y, read.Surface, top, {}, bot->GetCollisionHeight());
        w.Depth = read.Depth;
        w.X = x; w.Y = y; w.Z = z;
        w.Surface = read.Surface;
        w.FloorBelow = read.FloorBelow;
        w.Headroom = read.Headroom;
        w.OutCore = outCore;
        w.AreaCore = areaCore;
        w.OutRaw = outRaw;
        w.AreaRaw = areaRaw;
        w.GroupRaw = groupRaw;
        w.OutSurface = top.outdoors;
        w.AreaSurface = top.areaId;
        w.GroupSurface = top.wmoLocation ? top.wmoLocation->GroupId : -1;
        w.Mounted = bot->IsMounted();
        w.Moving = !bot->movespline->Finalized();
        w.Casting = bot->HasUnitState(UNIT_STATE_CASTING);
    }
    OpenSurfaceWindows.store(SurfaceWindows.size(), std::memory_order_relaxed);
}

float BotSteer::PathLength(Movement::PointsArray const& pts)
{
    float len = 0.0f;
    for (size_t i = 1; i < pts.size(); ++i)
        len += (pts[i] - pts[i - 1]).length();
    return len;
}

float BotSteer::CompleteWalkYards(PathGenerator const& path, G3D::Vector3 const& to)
{
    uint32 const type = uint32(path.GetPathType());
    Movement::PointsArray const& pts = path.GetPath();
    if (!(type & PATHFIND_NORMAL) || (type & (PATHFIND_SHORT | PATHFIND_NOPATH | PATHFIND_INCOMPLETE)) || pts.size() < 2
        || (pts.back() - to).length() > WALK_END_YD)
        return std::numeric_limits<float>::infinity();
    return path.GetPathLength();
}

float BotSteer::LinkWalkYards(Player const* bot, G3D::Vector3 const& to)
{
    float best = std::numeric_limits<float>::infinity();
    if (bot->GetMap()->Instanceable() || bot->GetTransport() || bot->GetVehicle() || bot->IsFlying() || bot->IsInWater())
        return best;
    std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(bot->GetMapId());
    G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    for (NavLinkMouth const& m : NavLinkMouths(bot, *links, to.x, to.y, to.z))
    {
        if (m.Link->Kind == "teleport")
            continue;
        G3D::Vector3 const nearMouth(m.Nx, m.Ny, m.Nz), farMouth(m.Fx, m.Fy, m.Fz);
        // In the mouth the crossing starts where the bot stands; before it, at the mouth.
        bool const inMouth = (nearMouth - from).length() <= m.Link->Radius;
        float yards = inMouth ? (farMouth - from).length() : (farMouth - nearMouth).length();
        // A walk is never shorter than the straight line.
        if (yards + (inMouth ? 0.0f : (nearMouth - from).length()) + (to - farMouth).length() >= best)
            continue;
        if (!inMouth)
        {
            PathGenerator toMouth(bot);
            toMouth.CalculatePath(m.Nx, m.Ny, m.Nz, false);
            yards += CompleteWalkYards(toMouth, nearMouth);
            if (!std::isfinite(yards))
                continue;
        }
        PathGenerator farSide(bot);
        farSide.CalculatePath(m.Fx, m.Fy, m.Fz, to.x, to.y, to.z, false);
        best = std::min(best, yards + CompleteWalkYards(farSide, to));
    }
    return best;
}

bool BotSteer::EndSlowedLeg(Player* bot)
{
    MotionMaster* const motion = bot->GetMotionMaster();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || bot->movespline->Finalized()
        || bot->movespline->Velocity() >= 0.5f * bot->GetSpeed(MOVE_RUN))
        return false;
    motion->Clear(MOTION_PRIORITY_NORMAL);
    bot->StopMoving();
    Forget(bot->GetGUID());
    return true;
}

void BotSteer::Halt(Player* bot)
{
    MotionMaster* const motion = bot->GetMotionMaster();
    if (EndsMove(motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE), bot->HasUnitState(UNIT_STATE_JUMPING)))
        motion->Clear(MOTION_PRIORITY_NORMAL);
    motion->MoveIdle();
    bot->StopMoving();
}

void BotSteer::Forget(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(StateLock);
    AirLandings.erase(guid);
    PendingAirLandings.store(AirLandings.size(), std::memory_order_relaxed);
    States.erase(guid);
    BlockedRuns.erase(guid);
    BlockedEmits.erase(guid);
    NavLinkPendingHops.erase(guid);
    NavLinkApproaches.erase(guid);
    InFlightHeld.erase(guid);
    FloorExitRefusals.erase(guid);
}

void BotSteer::StopBot(ObjectGuid guid)
{
    Forget(guid);
    {
        std::lock_guard<std::mutex> lock(StateLock);
        WalkEscapeRuns.erase(guid);
        WalkRejectEmitMs.erase(guid);
        NavLinkCooldowns.erase(guid);
    }
    std::lock_guard<std::mutex> lock(SurfaceLock);
    SurfaceWindows.erase(guid);
    OpenSurfaceWindows.store(SurfaceWindows.size(), std::memory_order_relaxed);
}

std::size_t BotSteer::CountBotState(ObjectGuid guid, std::size_t& kept)
{
    kept = 0;
    std::size_t left = 0;
    {
        std::lock_guard<std::mutex> lock(StateLock);
        left += AirLandings.count(guid) + States.count(guid) + BlockedRuns.count(guid) + InFlightHeld.count(guid)
            + WalkEscapeRuns.count(guid) + WalkRejectEmitMs.count(guid) + NavLinkCooldowns.count(guid)
            + NavLinkPendingHops.count(guid) + NavLinkApproaches.count(guid) + FloorExitRefusals.count(guid);
    }
    std::lock_guard<std::mutex> lock(SurfaceLock);
    left += SurfaceWindows.count(guid);
    return left;
}

bool BotSteer::CheckUnderworld(Player* bot, char const* trigger)
{
    UnderworldProbe const probe = ProbeUnderworld(bot);
    // Below the navmesh is recovered only from the travel trigger (the floor exit refused, the blocked runs at
    // one spot), never at login: a bot that can walk out of a pit does.
    bool const below = probe.Below && !std::strcmp(trigger, "travel");
    if (!probe.Under && !probe.Above && !below)
        return false;
    return RecoverUnderworld(bot, trigger, probe);
}

bool BotSteer::LegPathResult(ObjectGuid const& guid, float x, float y, uint32& pathType)
{
    std::lock_guard<std::mutex> lock(StateLock);
    auto itr = States.find(guid);
    if (itr == States.end() || !itr->second.Has || itr->second.Legs == 0 || itr->second.Falling)
        return false;
    SteerState const& st = itr->second;
    // The spline's end is the navmesh path's last point: within a few yd of the leg point it was issued to.
    if (std::hypot(st.LegX - x, st.LegY - y) > 3.0f)
        return false;
    pathType = st.LegPathType;
    return true;
}

bool BotSteer::WalkedPath(Player* bot, float x, float y, float z, Movement::PointsArray& out)
{
    out.clear();
    if (!bot || !bot->IsInWorld())
        return false;
    G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    PathGenerator direct(bot);
    direct.CalculatePath(x, y, z, false);
    PathType const type = direct.GetPathType();
    if (!bot->GetMap()->IsDungeon() || !(type & PATHFIND_INCOMPLETE) || (type & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH)))
    {
        out = direct.GetPath();
        return out.size() >= 2;
    }
    // The far legs walk the kept wider way while it leads to this target (WideWay); its part from the bot's nearest segment on.
    {
        std::lock_guard<std::mutex> lock(StateLock);
        auto const itr = States.find(bot->GetGUID());
        if (itr != States.end() && itr->second.WideHas && itr->second.WidePath.size() >= 2
            && std::hypot(itr->second.WidePath.back().x - x, itr->second.WidePath.back().y - y) <= WIDE_KEEP_TARGET_YD
            && std::fabs(itr->second.WidePath.back().z - z) <= WIDE_KEEP_TARGET_YD)
        {
            Movement::PointsArray const& way = itr->second.WidePath;
            std::size_t best = way.size();
            float bestYd = CAPPED_WAY_KEEP_YD;
            for (std::size_t i = 1; i < way.size(); ++i)
            {
                G3D::Vector3 const a = way[i - 1], ab = way[i] - a;
                float const len2 = ab.squaredLength();
                float const f = len2 > 0.0f ? std::clamp((from - a).dot(ab) / len2, 0.0f, 1.0f) : 0.0f;
                if (float const yd = (a + ab * f - from).length(); yd <= bestYd)
                {
                    best = i;
                    bestYd = yd;
                }
            }
            if (best < way.size())
            {
                out.push_back(from);
                out.insert(out.end(), way.begin() + best, way.end());
                return true;
            }
        }
    }
    PathGenerator::LongPathResult r = direct.SearchLongPath(from, G3D::Vector3(x, y, z), CAPPED_WAY_SEARCH_NODES, CAPPED_WAY_SEARCH_POLYS,
        nullptr, 0, &out);
    if (!r.Reached && (r.OutOfNodes || r.BufferTooSmall))
    {
        out.clear();
        if (!r.OutOfNodes || !direct.EndIsCutOff(from, G3D::Vector3(x, y, z)))
            r = direct.SearchLongPath(from, G3D::Vector3(x, y, z), WIDE_WAY_LONG_NODES, WIDE_WAY_LONG_POLYS, nullptr, 0, &out);
    }
    if (!r.Reached || out.size() < 2)
        out = direct.GetPath();
    return out.size() >= 2;
}
