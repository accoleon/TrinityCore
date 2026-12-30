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

// BotTravelMgr: a routed trip, hop by hop.

#include "BotTravelMgr.h"
#include "BotGuideMgr.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotIds.h"
#include "BotQuestMgr.h"
#include "BotRouter.h"
#include "BotSteer.h"
#include "BotTravelMgrInternal.h"
#include "DB2Stores.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "GameObject.h"
#include "Item.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "PathGenerator.h"
#include "PhaseShift.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "Util.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <string>

using namespace BotTravelDetail;

// --- The routed trip -------------------------------------------------------
// BotRouter plans the whole trip; the bot runs it hop by hop: a walk/fly hop moves it to the hop's Dst, an edge hop
// runs the 748 executor. A failed edge is banned (deterministic) or backed off (bot state) and the trip replans once
// from where the bot stands; a second failure or a replan that finds nothing stops the bot (`bot_stopped` 'route').

namespace
{
    /// How long a routed trip may keep a step's watchdog fresh while the bot is
    /// idle (a flight, a portal or a cast in progress does not count): a trip that
    /// never lands must not hold the step forever. Generous on purpose - the
    /// alternative is the step's own watchdog ending a trip that is genuinely under way.
    constexpr uint32 TRAVEL_PLAN_MAX_HOLD_MS = 900000;

    /// Within this (2D) of a walk hop's Dst the hop is done; the step controller walks the last yards itself.
    constexpr float ROUTED_WALK_ARRIVE_YD = 5.0f;
    /// A walk hop that does not get this much closer within ROUTED_WALK_STALL_MS (out of combat) is stuck.
    using BotRoutedWalk::ROUTED_WALK_PROGRESS_YD;
    using BotRoutedWalk::ROUTED_WALK_STALL_MS;
    using BotRoutedWalk::ROUTED_NAV_LINK_WINDOW_MS;
    /// A walk tick this long after the previous one means another layer drove the bot meanwhile (a retreat, a rest,
    /// the step's objective): the watchdog restarts from where the bot is now.
    using BotRoutedWalk::ROUTED_WALK_GAP_MS;
    using BotRoutedWalk::ROUTED_SAME_REPLANS;
    using BotRoutedWalk::ROUTED_SAME_REPLAN_YD;
    /// How often a walk/fly hop retries the mount while the bot is not riding (a dismount by combat, a refused cast).
    constexpr uint32 ROUTED_MOUNT_RETRY_MS = 10000;
    /// A blocked-walk flight not launched this long after the verdict (the mount never came) walks on.
    constexpr uint32 ROUTED_FLY_BLOCKED_PENDING_MS = 15000;
    /// Blocked-walk flights one walk hop launches: a flight cut short (a pull out of the air, a landing short of the
    /// point) makes the next one pending again, up to this many.
    constexpr uint32 ROUTED_FLY_BLOCKED_FLIGHTS = 3;
    /// A navmesh path to the hop's point that ends farther than this (2D) from it is a partial walk - the signal
    /// that runs the hop's one island test.
    constexpr float ROUTED_FLY_BLOCKED_GAP_YD = 10.0f;
    /// A walk hop's path is scanned for harmful liquid over its first ROUTED_LIQUID_SCAN_YD, at the hop's open
    /// and again within ROUTED_LIQUID_NEAR_YD of its point (the liquid round a point far away lies past the first scan);
    /// at most ROUTED_LIQUID_FLIGHTS crossings are flown per hop.
    constexpr float ROUTED_LIQUID_SCAN_YD = 80.0f;
    constexpr float ROUTED_LIQUID_NEAR_YD = 60.0f;
    constexpr uint32 ROUTED_LIQUID_FLIGHTS = 3;
    /// A z-less walk hop asks the navmesh for its floor (FindMeshFloor) within this (2D) of its point - the
    /// path generator's capped path does not reach farther - and again this often while no floor is chosen, at most
    /// ROUTED_WALK_MESH_Z_TRIES times per hop (each ask is a path per floor, twice when the bot is off the mesh).
    constexpr float ROUTED_WALK_MESH_Z_YD = 400.0f;
    constexpr uint32 ROUTED_WALK_MESH_Z_RETRY_MS = 5000;
    constexpr uint32 ROUTED_WALK_MESH_Z_TRIES = 8;
    /// FindMeshFloor's wider search per floor when no floor has a production path (BotSteer's CAPPED_WAY_SEARCH_* budget).
    constexpr uint32 ROUTED_WALK_WIDE_FLOOR_NODES = 8192;
    constexpr uint32 ROUTED_WALK_WIDE_FLOOR_POLYS = 2048;

    /// The island test a stalled walk hop runs - DescribeLongPath's search (`.bots navpath`) from the bot to a
    /// point, on a private query with the bot's own filter: the node pool is large enough to search a whole island (the
    /// hilltop over Shadowthread Cave is 2785 polygons), so a search that ends without out_of_nodes and without reaching
    /// the point's polygon has searched every polygon the bot can walk to.
    constexpr uint32 ISLAND_TEST_NODES = 65535;
    constexpr uint32 ISLAND_TEST_POLYS = 8192;
    /// The blocked-walk test's node budget, each way, no grid loads: a small island (a terrace, a walled pocket)
    /// is searched whole in a few dozen nodes, a large one runs out of nodes (not decisive) for well under a millisecond
    /// instead of the full search's tens of milliseconds. The stall's own full search is reused when there is one.
    constexpr uint32 ISLAND_QUICK_NODES = 4096;
    /// After the cast is over, how long the landing may take before the cast counts as failed; and the bound on a
    /// teleport's settling (phase 2).
    constexpr uint32 ISLAND_LANDING_GRACE_MS = 3000;
    constexpr uint32 ISLAND_TELEPORT_SETTLE_MS = 10000;
    /// The bot moved this far (or changed map) since the stall: the Hearthstone landed.
    constexpr float ISLAND_MOVED_YD = 50.0f;

    /// The most grids one island test loads for the unloaded tiles its first search ran into (each is a grid of the
    /// bot's own map with its spawns: the same load a player walking into it causes).
    constexpr uint32 ISLAND_RELOAD_MAX_GRIDS = 4;

    struct IslandSearch
    {
        PathGenerator::LongPathResult R;    // the final search (the second, when a reload ran)
        uint32 Us = 0;                      // the whole test: both searches and the grid loads
        uint32 FirstUs = 0;                 // the first search alone
        int32 SearchedBefore = 0;           // the first search's node count
        uint32 EdgesBefore = 0;             // the first search's unloaded edges
        bool Reload = false;                // the grid load and second search ran
        uint32 Grids = 0;                   // grids it loaded
        uint32 MissingTileEdges = 0;        // after the reload: edges toward a loaded grid the navmesh has no tile for
        char const* ReloadSkip = "";        // why no reload ran though edges were found: disabled | not_in_world
    };

    /// The island test. Runs on the bot's map's own update (Map::Update -> Player::Update -> Unit::AIUpdateTick ->
    /// BotAI::UpdateAI -> BotQuestMgr::UpdateBot -> UpdateTrip), the thread Map::PlayerRelocation loads a grid from when
    /// a player crosses into it, so Map::LoadGrid is safe here. When \a reload and the first search ran into tiles the
    /// navmesh does not hold, their grids are loaded (at most ISLAND_RELOAD_MAX_GRIDS; the mmap tile comes with the grid,
    /// Map::EnsureGridCreated -> TerrainInfo::LoadMMap) and the search runs once more. An edge toward a grid that is then
    /// loaded and still has no navmesh tile has no tile data: a real edge, not counted.
    /// \a fromPoint searches from (x, y, z) toward the bot instead - the same question asked from the other
    /// side, decisive when the point's island is the small one (a terrace) and the bot's runs out of nodes or into
    /// unloaded tiles.
    IslandSearch SearchIsland(Player* bot, float x, float y, float z, bool reload, bool fromPoint = false, uint32 maxNodes = ISLAND_TEST_NODES)
    {
        auto const t0 = std::chrono::steady_clock::now();
        auto search = [&]()
        {
            PathGenerator path(bot);
            G3D::Vector3 const at(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()), point(x, y, z);
            return path.SearchLongPath(fromPoint ? point : at, fromPoint ? at : point, maxNodes, ISLAND_TEST_POLYS);
        };
        auto usSince = [&]() { return uint32(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count()); };
        IslandSearch out;
        out.R = search();
        out.FirstUs = usSince();
        out.SearchedBefore = out.R.Searched;
        out.EdgesBefore = out.R.UnloadedEdges;
        if (reload && out.R.UnloadedEdges && out.R.Ran && !out.R.Reached)
        {
            Map* map = bot->IsInWorld() ? bot->GetMap() : nullptr;
            if (!BotTravelMgr::IslandReloadEnabled())
                out.ReloadSkip = "disabled";
            else if (!map)
                out.ReloadSkip = "not_in_world";
            else
            {
                for (PathGenerator::LongPathResult::UnloadedTile const& t : out.R.UnloadedTiles)
                {
                    if (out.Grids >= ISLAND_RELOAD_MAX_GRIDS)
                        break;
                    if (map->IsGridLoaded(t.X, t.Y))
                        continue;
                    map->LoadGrid(t.X, t.Y);
                    ++out.Grids;
                }
                out.Reload = true;
                out.R = search();
                uint32 left = out.R.UnloadedEdges;
                for (PathGenerator::LongPathResult::UnloadedTile const& t : out.R.UnloadedTiles)
                    if (map->IsGridLoaded(t.X, t.Y))
                    {
                        out.MissingTileEdges += t.Edges;
                        left -= std::min(left, t.Edges);
                    }
                out.R.UnloadedEdges = left;
            }
        }
        out.Us = usSince();
        return out;
    }

    /// The island test's answer for the event rows: off_island (the only one that recovers), reached, or why it is unknown.
    char const* IslandVerdict(PathGenerator::LongPathResult const& r)
    {
        if (r.Fail)
            return r.Fail;
        if (r.OffIsland())
            return "off_island";
        if (r.Reached)
            return "reached";
        if (r.OutOfNodes)
            return "out_of_nodes";
        if (r.BufferTooSmall)
            return "buffer_too_small";
        if (r.UnloadedEdges)
            return "unloaded_edge";
        return "unknown";
    }

    /// Every floor at (x, y), top down (vmap probes, as the guide's ProbeFloors, and the terrain).
    std::vector<float> ProbeMeshFloors(Player* bot, float x, float y)
    {
        Map* map = bot->GetMap();
        std::vector<float> floors;
        float from = MAX_HEIGHT;
        float previous = std::numeric_limits<float>::infinity();
        for (uint32 i = 0; i < 12; ++i)
        {
            float const h = i ? BotSteer::NextSurfaceDown(map, bot->GetPhaseShift(), x, y, from)
                : map->GetHeight(bot->GetPhaseShift(), x, y, from, true, 2.0f * MAX_HEIGHT);
            if (!std::isfinite(h) || h <= INVALID_HEIGHT || h > previous - 0.5f)
                break;
            previous = h;
            from = h - 0.5f;
            floors.push_back(h);
        }
        float const ground = map->GetGridHeight(bot->GetPhaseShift(), x, y);
        if (ground > INVALID_HEIGHT && std::none_of(floors.begin(), floors.end(), [ground](float f) { return std::fabs(f - ground) < 0.5f; }))
            floors.push_back(ground);
        return floors;
    }

    /// The floors of ProbeMeshFloors a walker stands on: a navmesh polygon at the floor (the guide's OnMeshFloors test, its
    /// box grown to 3 yd for a point beside an obstacle - a counter, an anvil - on its floor).
    std::vector<float> PolygonFloors(Player* bot, float x, float y)
    {
        std::vector<float> floors;
        dtNavMeshQuery const* query = BotSteer::NavQuery(bot->GetMap(), bot->GetPhaseShift(), x, y);
        if (!query)
            return floors;
        for (float const h : ProbeMeshFloors(bot, x, y))
        {
            BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, x, y, h, { 1.5f, 3.0f }, 2.0f);
            if (poly.Found && std::fabs(poly.Z - h) <= 2.0f)
                floors.push_back(h);
        }
        return floors;
    }

    bool RouteFloor(Player* bot, float x, float y, std::vector<float> const& floors, BotRouterHop const* next, float& floorZ);

    /// The floor at (x, y) a z-less walk hop targets. \a how says which rule chose it.
    /// "mesh": a PATHFIND_NORMAL path from the bot ends on it (the shortest walk of those).
    /// "mesh_wide": no floor passes that test and the bot stands on the mesh - the wider search reaches it from the bot
    /// (the shortest of those).
    /// "mesh_route": no floor passes that test - the bot stands off the mesh (a relogin or a teleport onto a ledge the
    /// navmesh does not cover; the path generator then snaps the start to the nearest polygon, which may be a
    /// disconnected island) - and the next hop is a walk on this map: the floor whose own polygon has a path that ends
    /// closest (2D) to the next hop's point, i.e. the floor the route goes on from. A floor off the mesh itself
    /// (FARFROMPOLY_START from it) or with no path is not a candidate.
    /// False when neither rule chooses a floor (the caller keeps its per-tick floor near the bot's height).
    bool FindMeshFloor(Player* bot, float x, float y, BotRouterHop const* next, float& floorZ, char const*& how)
    {
        std::vector<float> const floors = ProbeMeshFloors(bot, x, y);
        float best = std::numeric_limits<float>::infinity();
        bool offMesh = false;
        for (float const h : floors)
        {
            PathGenerator path(bot);
            path.CalculatePath(x, y, h, false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() & PATHFIND_FARFROMPOLY_START)
                offMesh = true;
            if (path.GetPathType() != PATHFIND_NORMAL || pts.empty() || (pts.back() - G3D::Vector3(x, y, h)).length() > 3.0f)
                continue;
            float const len = BotSteer::PathLength(pts);
            if (len < best)
            {
                best = len;
                floorZ = h;
                how = "mesh";
            }
        }
        if (std::isfinite(best))
            return true;

        // "mesh_wide": the floor whose polygon the wider search (BotSteer's WideWay budget) reaches from the bot, the
        // shortest of those. The production query's 1024 nodes run out before a long way round does: from outside the
        // Stormwind Keep's east wall (-8301, 341, 116) to Wrathion 189569 upstairs (-8309, 336, 155.4) the corridor is
        // 832 yd through the keep's gate, and the floor near the bot's height there (the terrain under the keep, z 111)
        // is a pocket off the bot's island that the walk stalls 11 yd short of. BotSteer walks the chosen floor's wide way.
        // A bot off the mesh is mesh_route's: its search would start from the polygon the start snaps to.
        if (floors.size() >= 2 && !offMesh)
        {
            PathGenerator wide(bot);
            G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
            for (float const h : floors)
            {
                Movement::PointsArray pts;
                PathGenerator::LongPathResult const r = wide.SearchLongPath(from, G3D::Vector3(x, y, h),
                    ROUTED_WALK_WIDE_FLOOR_NODES, ROUTED_WALK_WIDE_FLOOR_POLYS, nullptr, 0, &pts);
                if (!r.Reached || pts.size() < 2 || (pts.back() - G3D::Vector3(x, y, h)).length() > 3.0f)
                    continue;
                float const len = BotSteer::PathLength(pts);
                if (len < best)
                {
                    best = len;
                    floorZ = h;
                    how = "mesh_wide";
                }
            }
            if (std::isfinite(best))
                return true;
        }

        if (!RouteFloor(bot, x, y, floors, next, floorZ))
            return false;
        how = "mesh_route";
        return true;
    }

    /// FindMeshFloor's "mesh_route" rule: of \a floors at (x, y), the one the route goes on from to \a next, a walk on this map.
    bool RouteFloor(Player* bot, float x, float y, std::vector<float> const& floors, BotRouterHop const* next, float& floorZ)
    {
        if (!next || next->Kind != "walk" || next->Dst.Map != bot->GetMapId() || floors.size() < 2)
            return false;

        float bestGap = std::numeric_limits<float>::infinity();
        float bestLen = std::numeric_limits<float>::infinity();
        for (float const h : floors)
        {
            float nz = next->Dst.Z;
            if (nz == 0.0f)
            {
                // The next hop's floor near this floor's height (the per-tick rule of the walk branch, from this floor).
                float const nf = bot->GetMap()->GetHeight(bot->GetPhaseShift(), next->Dst.X, next->Dst.Y, h + 5.0f, true, 100.0f);
                float const ng = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), next->Dst.X, next->Dst.Y);
                nz = nf > INVALID_HEIGHT ? nf : (ng > INVALID_HEIGHT ? ng : h);
            }
            PathGenerator path(bot);
            path.CalculatePath(x, y, h, next->Dst.X, next->Dst.Y, nz, false);
            Movement::PointsArray const& pts = path.GetPath();
            uint32 const type = uint32(path.GetPathType());
            if (pts.size() < 2 || (type & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY_START | PATHFIND_NOT_USING_PATH | PATHFIND_SHORTCUT)))
                continue;
            float const gap = std::hypot(pts.back().x - next->Dst.X, pts.back().y - next->Dst.Y);
            float const len = BotSteer::PathLength(pts);
            // The closest end wins; within 3 yd of each other, the shorter path.
            if (gap < bestGap - 3.0f || (gap < bestGap + 3.0f && len < bestLen))
            {
                bestGap = std::min(gap, bestGap);
                bestLen = len;
                floorZ = h;
            }
        }
        return std::isfinite(bestGap);
    }

    /// The floor at (x, y) of a z-less hop no path from the bot reaches yet, whatever the bot's height: of two or more
    /// surfaces there (a pass under a mountain, a room under its roof), the one with a navmesh polygon ("mesh_floor"), or of
    /// several such, the one the route goes on from ("mesh_route") or, where the route ends, the one the creature spawned at
    /// the point stands on ("spawn_floor"). The navmesh tile loads with the map's grid, so the
    /// point's grid is loaded; a point with a single surface loads nothing. False: neither rule chooses a floor.
    bool FindFarFloor(Player* bot, float x, float y, BotRouterHop const* next, float& floorZ, char const*& how)
    {
        if (ProbeMeshFloors(bot, x, y).size() < 2)
            return false;
        bot->GetMap()->LoadGrid(x, y);
        std::vector<float> const floors = PolygonFloors(bot, x, y);
        if (floors.size() == 1)
        {
            floorZ = floors.front();
            how = "mesh_floor";
            return true;
        }
        if (RouteFloor(bot, x, y, floors, next, floorZ))
        {
            how = "mesh_route";
            return true;
        }
        constexpr float SPAWN_FLOOR_REACH_YD = 5.0f;
        constexpr float SPAWN_FLOOR_GAP_YD = 5.0f;
        float spawnZ = 0.0f;
        if (floors.empty() || !BotGuideMgr::NearestSpawnHeight(bot->GetMapId(), x, y, SPAWN_FLOOR_REACH_YD, spawnZ))
            return false;
        float const nearest = *std::ranges::min_element(floors, {}, [spawnZ](float floor) { return std::fabs(floor - spawnZ); });
        if (std::fabs(nearest - spawnZ) > SPAWN_FLOOR_GAP_YD)
            return false;
        floorZ = nearest;
        how = "spawn_floor";
        return true;
    }
}

float BotTravelMgr::WalkFloorZ(Player* bot, float x, float y, float z)
{
    if (!bot || !bot->GetMap())
        return z;
    float best = z;
    float bestGap = std::numeric_limits<float>::infinity();
    for (float const h : PolygonFloors(bot, x, y))
    {
        if (std::fabs(h - z) < bestGap)
        {
            bestGap = std::fabs(h - z);
            best = h;
        }
    }
    return best;
}

void BotTravelMgr::OpenHopSpan(BotTravelTrip& trip, BotTravelHost& host, BotRouterHop const& h)
{
    if (!trip.EvTripId)
    {
        trip.EvHopId = 0;
        return;
    }
    host.OpenSpan(BotTravelHost::Span::Hop, trip.EvHopId, [&](int64 at)
        { return sBotEventLog->OpenHop(at, trip.EvTripId, trip.HopIndex + 1, h.Kind, h.EdgeId, h.Title); });
}

void BotTravelMgr::CloseHop(BotTravelTrip& trip, BotTravelHost& host, char const* outcome, std::string_view how)
{
    if (!trip.EvHopId)
        return;
    uint64 const hopId = trip.EvHopId;
    host.CloseSpan(BotTravelHost::Span::Hop, trip.EvHopId, [&](int64 at, BotSpanTotals const* totals)
        { sBotEventLog->CloseHop(at, hopId, outcome, how, totals); });
}

void BotTravelMgr::CloseTrip(Player const* bot, BotTravelTrip& trip, BotTravelHost& host, char const* outcome, std::string_view detail)
{
    if (!trip.EvTripOpen)
        return;
    trip.EvTripOpen = false;
    BotEvent ev("Travel", "executor", "trip_close");
    if (bot)
        ev.Bot(bot);
    else
        ev.GuidCounter(trip.EvGuid);
    ev.Span(host.AttemptId(), trip.EvTripId)
        .UInt("trip_no", trip.TripNo).Str("outcome", outcome).Str("detail", detail)
        .UInt("ms", trip.TripStartMs ? getMSTimeDiff(trip.TripStartMs, getMSTime()) : 0)
        .UInt("hops_done", trip.HopIndex).UInt("hops", trip.Hops.size()).UInt("replans", trip.Replans)
        .Emit();
    // The trip's open hop ends with it; the trip row is updated last.
    CloseHop(trip, host, "trip_closed", outcome);
    if (trip.EvTripId)
    {
        uint64 const tripId = trip.EvTripId;
        host.CloseSpan(BotTravelHost::Span::Trip, trip.EvTripId, [&](int64 at, BotSpanTotals const* totals)
            { sBotEventLog->CloseTrip(at, tripId, outcome, detail, trip.HopIndex, uint32(trip.Hops.size()), trip.Replans, totals); });
    }
}

void BotTravelMgr::ClearTrip(BotTravelTrip& trip, BotTravelHost& host)
{
    // Any trip still open ends here (a goal change, a halt, a step that moved on): the paths that know why close it first.
    CloseTrip(nullptr, trip, host, "cleared", "");
    trip.Mode = 0;
    trip.ActionDone = false;
    trip.ForRoute = false;
    trip.Stall = false;
    trip.Stranded = false;
    trip.ActionMap = 0;
    trip.ActionMs = 0;
    trip.PendingMs = 0;
    trip.Hops.clear();
    trip.HopIndex = 0;
    trip.TripStartMs = 0;
    trip.Replans = 0;
    trip.SameReplans = 0;
    trip.FailedEdges.clear();
    trip.FromMap = 0;
    trip.DestUiMap = 0;
    trip.TravelCfg.clear();
    trip.NoTravel = false;
    trip.EdgeResolved = false;
    trip.WalkBest = 0.0f;
    trip.WalkGauge = BotWalkGauge();
    trip.WalkBestMs = 0;
    trip.WalkTickMs = 0;
    trip.MountMs = 0;               // a new trip's ride decision is not throttled by an earlier trip's mount tries
    trip.WalkNavLink = false;
    trip.WalkNavLinkSinceMs = 0;
    trip.WalkHeld = false;
    trip.WalkZHop = UINT32_MAX;
    trip.FarZHop = UINT32_MAX;
    trip.NearZHop = UINT32_MAX;
    trip.WalkZTryMs = 0;
    trip.WalkZTries = 0;
    trip.Island = BotTravelTrip::IslandRecovery();
    trip.ClickPick.Clear();
}

bool BotTravelMgr::PointOffIsland(Player* bot, float x, float y, float z)
{
    return SearchIsland(bot, x, y, z, /*reload*/ false, /*fromPoint*/ true, ISLAND_QUICK_NODES).R.OffIsland();
}

void BotTravelMgr::StartTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host, char const* site, WorldLocation const& dest,
    uint32 destUiMap, std::string const& travelCfg, bool noTravel, BotRouterResult const& r, bool forRoute)
{
    uint32 const now = getMSTime();
    CloseTrip(bot, trip, host, "superseded", site);
    ClearTrip(trip, host);
    host.TakeTeleport();           // a teleport before this trip opened is not this trip's
    trip.Mode = uint8(BotTravelMode::Routed);
    trip.StartedMs = now;
    trip.ForRoute = forRoute;
    host.ForgetApproach();
    trip.Hops = r.Hops;
    trip.HopIndex = 0;
    ++trip.TripNo;
    trip.TripStartMs = now;
    trip.Replans = 0;
    trip.SameReplans = 0;
    trip.FailedEdges.clear();
    trip.FromMap = bot->GetMapId();
    trip.Dest = dest;
    trip.DestUiMap = destUiMap;
    trip.TravelCfg = travelCfg;
    trip.NoTravel = noTravel;
    trip.Stall = false;
    trip.Stranded = false;
    trip.EdgeResolved = false;
    trip.EvTripOpen = true;
    trip.EvGuid = bot->GetGUID().GetCounter();
    trip.EvHopOpen = UINT32_MAX;
    trip.EvHopId = 0;
    {
        BotEventLog::TripOpen t;
        t.Guid = trip.EvGuid;
        t.AttemptId = host.AttemptId();
        t.TripNo = trip.TripNo;
        t.Site = site;
        t.FromUiMap = r.FromUiMap;
        t.ToUiMap = destUiMap;
        t.ToMap = dest.GetMapId();
        t.ToX = dest.GetPositionX();
        t.ToY = dest.GetPositionY();
        t.ToZ = dest.GetPositionZ();
        t.CostS = r.TotalS;
        t.Hops = uint32(r.Hops.size());
        host.OpenSpan(BotTravelHost::Span::Trip, trip.EvTripId, [&](int64 at) { return sBotEventLog->OpenTrip(at, t); });
    }
    trip.EvWatch = 0;
    float planLen = 0.0f;
    for (BotRouterHop const& h : r.Hops)
        if (h.Src.Map == h.Dst.Map)
            planLen += std::hypot(h.Dst.X - h.Src.X, h.Dst.Y - h.Src.Y);
    BotEvent ev("Travel", "executor", "trip_open");
    ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", trip.TripNo).Str("site", site)
        .UInt("to_map", dest.GetMapId()).Real("to_x", dest.GetPositionX()).Real("to_y", dest.GetPositionY()).Real("to_z", dest.GetPositionZ())
        .UInt("to_uimap", destUiMap).UInt("from_uimap", r.FromUiMap).UInt("plan_to_uimap", r.ToUiMap)
        .Real("cost_s", r.TotalS).Real("plan_len_yd", planLen);
    if (dest.GetMapId() == bot->GetMapId())
        ev.Real("straight_yd", std::hypot(dest.GetPositionX() - bot->GetPositionX(), dest.GetPositionY() - bot->GetPositionY()));
    ev.Json("route", BotRouter::RouteJson(bot->GetName(), r)).Emit();
}

void BotTravelMgr::StartStallTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host, WorldLocation const& dest, uint32 destUiMap,
    std::string const& travelCfg, bool noTravel, BotRouterResult const& r)
{
    BotRouterResult plan = r;
    if (!plan.Found || plan.Hops.empty())
    {
        BotRouterHop hop;
        hop.Kind = "walk";
        hop.Title = "stall: walk to the step point";
        hop.Src.Map = bot->GetMapId();
        hop.Src.X = bot->GetPositionX();
        hop.Src.Y = bot->GetPositionY();
        hop.Src.Z = bot->GetPositionZ();
        hop.Dst.Map = dest.GetMapId();
        hop.Dst.X = dest.GetPositionX();
        hop.Dst.Y = dest.GetPositionY();
        hop.Dst.Z = dest.GetPositionZ();
        plan.Found = true;
        plan.Hops.assign(1, hop);
    }
    StartTrip(bot, trip, host, "stall", dest, destUiMap, travelCfg, noTravel, plan, /*forRoute*/ false);
    trip.Stall = true;
    BotRouterHop const& first = trip.Hops[0];
    if (first.Kind == "walk" && first.Dst.Map == bot->GetMapId())
    {
        // The first hop's bests are the walk watchdog's own measures (ReadWalkProgress) read here, already expired: the
        // next tick that is no progress in either fires the routed stall handling. A z-less point is read at the bot's height.
        uint32 const now = getMSTime();
        trip.WalkGauge = BotWalkGauge();
        WalkProgress const seed = ReadWalkProgress(bot, first.Dst.X, first.Dst.Y, first.Dst.Z != 0.0f ? first.Dst.Z : bot->GetPositionZ(),
            now, trip.WalkGauge);
        RestartWalkBest(trip.WalkGauge, seed);
        trip.WalkBest = trip.WalkGauge.BestD3;
        trip.WalkBestMs = now - ROUTED_WALK_STALL_MS - 1;
        trip.WalkAnchorX = bot->GetPositionX();
        trip.WalkAnchorY = bot->GetPositionY();
        trip.WalkAnchorZ = bot->GetPositionZ();
    }
}

bool BotTravelMgr::UpdateTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host)
{
    if (!trip.Mode)
        return false;

    // A trip may refresh the step's watchdog (a flight or a portal is part of the
    // hop), but not forever: a trip that never lands must not freeze the step.
    //
    // The budget is for a trip that is *stuck*, not for one that is demonstrably
    // under way: a cross-map flight can be a quarter of an hour of air time (the
    // 582 -> 26 route alone is 965 s), and a portal or a cast is the same kind of
    // progress. Age only counts while the bot is actually idle.
    bool const underWay = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING)
        || !bot->m_taxi.empty();                                // a flight in the air

    if (!underWay && getMSTime() - trip.StartedMs > TRAVEL_PLAN_MAX_HOLD_MS)
    {
        host.Diag("the travel plan has been running for too long; dropping it");
        ClearTrip(trip, host);
        return false;
    }

    if (BotTravelMode(trip.Mode) == BotTravelMode::Routed)
        return UpdateRoutedTrip(bot, trip, host);
    ClearTrip(trip, host);
    return false;
}

// BotTravelMgr::UpdateRoutedTrip: the strategies it runs in order. Each stage returns true to end the tick (Done sets the
// call's result) and false to continue with the next; the locals the stages share are the members of RoutedTripRun.
struct BotTravelMgr::RoutedTripRun
{
    RoutedTripRun(BotTravelMgr& m, Player* b, BotTravelTrip& t, BotTravelHost& hs)
        : mgr(m), bot(b), trip(t), host(hs), now(getMSTime()), tripNo(t.TripNo) { }

    BotTravelMgr& mgr;
    Player* bot;
    BotTravelTrip& trip;
    BotTravelHost& host;
    uint32 const now;
    uint32 const tripNo;
    bool result = false;
    BotRouterHop const* hp = nullptr;   // the current hop (trip.Hops[trip.HopIndex]), bound once the trip has one
    uint32 k = 0;                       // the trip's hop count
    // The walk or fly hop's state, shared by its stages.
    float x = 0.0f, y = 0.0f, z = 0.0f;
    char const* zSource = "given";
    bool hopOpening = false;
    float d2 = 0.0f;
    bool held = false;
    bool outdoors = false;
    bool outdoorsNow = false;
    bool flyPending = false;
    BotSteer::Issue steer;
    BotMoveOutcome outcome{};
    // The edge hop's copy of the router's view.
    PlanHop hop;

    bool Done(bool r)
    {
        result = r;
        return true;
    }

    std::string where()
    {
        return Trinity::StringFormat("map {} ({:.0f}, {:.0f}, {:.0f})", bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    }

    std::string target()
    {
        return Trinity::StringFormat("map {} ({:.0f}, {:.0f})", trip.Dest.GetMapId(), trip.Dest.GetPositionX(), trip.Dest.GetPositionY());
    }

    bool abandon(char const* reason, std::string const& detail)
    {
        mgr.CloseTrip(bot, trip, host, reason, detail);
        host.Stop(reason, detail);
        return true;                        // halted: nothing else runs this tick
    }

    // Next hop; the last one done is the arrival and the step controller takes over at the step target.
    bool nextHop()
    {
        ++trip.HopIndex;
        trip.EdgeResolved = false;
        trip.WalkBest = 0.0f;
        trip.WalkGauge = BotWalkGauge();
        trip.WalkTickMs = 0;
        trip.WalkNavLink = false;
        trip.WalkNavLinkSinceMs = 0;
        trip.WalkHeld = false;
        trip.ActionDone = false;
        trip.ActionMs = 0;
        trip.PendingMs = 0;
        trip.StartedMs = now;    // a finished hop is progress: the hold bounds one hop, not the trip
        host.HopFinished(now);
        if (trip.HopIndex < trip.Hops.size())
            return true;
        mgr.CloseTrip(bot, trip, host, "arrived", "");
        mgr.ClearTrip(trip, host);
        host.ForgetMoveTarget();
        return false;
    }

    // Whether \a route is the route the trip already holds: the same hops to the same points. The first hop's source is
    // the bot's own position, which the caller compares.
    bool sameRoute(std::vector<BotRouterHop> const& route) const
    {
        return std::equal(route.begin(), route.end(), trip.Hops.begin(), trip.Hops.end(), [](BotRouterHop const& a, BotRouterHop const& b)
        {
            return a.Kind == b.Kind && a.EdgeId == b.EdgeId && a.Reverse == b.Reverse
                && a.Dst.Map == b.Dst.Map && a.Dst.X == b.Dst.X && a.Dst.Y == b.Dst.Y;
        });
    }

    bool replan(std::string const& why)
    {
        ++trip.Replans;
        BotRouterResult const r = sBotRouter->Reach(bot, trip.Dest.GetMapId(), trip.Dest.GetPositionX(), trip.Dest.GetPositionY(),
            trip.Dest.GetPositionZ(), trip.DestUiMap, &trip.TravelCfg, trip.WalksOn(bot->GetMapId()));
        BotEvent("Travel", "executor", "replan").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).Str("why", why).Bool("found", r.Found)
            .Real("cost_s", r.TotalS).Json("route", BotRouter::RouteJson(bot->GetName(), r)).Emit();
        trip.EvHopOpen = UINT32_MAX;
        mgr.CloseHop(trip, host, "trip_closed", "replan");
        trip.EvWatch = 0;
        if (!r.Found || r.Hops.empty())
            return abandon("no_route", "from " + where() + " to " + target() + " after " + why + ": the router finds no route");
        // A route that did not move the bot last time does not move it now: ROUTED_SAME_REPLANS of them in a row end the trip.
        bool const samePlace = trip.Replans > 1 && trip.ReplanAt.GetMapId() == bot->GetMapId()
            && bot->GetExactDist(trip.ReplanAt) <= ROUTED_SAME_REPLAN_YD;
        trip.SameReplans = samePlace && sameRoute(r.Hops) ? trip.SameReplans + 1 : 0;
        trip.ReplanAt.WorldRelocate(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0.0f);
        if (trip.SameReplans >= ROUTED_SAME_REPLANS)
            return abandon("hop_failed", "from " + where() + " to " + target() + ": " + std::to_string(trip.SameReplans)
                + " replans in a row gave the same route from the same place, last after " + why);
        trip.Hops = r.Hops;
        trip.HopIndex = 0;
        trip.EdgeResolved = false;
        trip.WalkBest = 0.0f;
        trip.WalkGauge = BotWalkGauge();
        trip.WalkTickMs = 0;
        trip.WalkNavLink = false;
        trip.WalkNavLinkSinceMs = 0;
        trip.WalkHeld = false;
        trip.ActionDone = false;
        trip.ActionMs = 0;
        trip.PendingMs = 0;
        host.ForgetMoveTarget();
        trip.StartedMs = now;
        host.RefreshStepBudget(now);
        return true;
    }

    // An edge hop failed. A deterministic reason is a compile-time defect of the edge: the bot stops and reports it
    // (edge, content key, src_line), no replan. Bot state backs this bot off the edge and replans once; a second
    // failure in the trip stops the bot.
    bool hopFailed(PlanHop const& hop, HopFailReason reason, std::string const& summary)
    {
        uint32 const k = uint32(trip.Hops.size());
        bool const deterministic = IsDeterministic(reason);
        BotEvent("Travel", "executor", "hop_failed").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
            .UInt("edge_id", hop.EdgeId).Str("title", hop.Title).Str("reason", HopFailReasonName(reason)).Str("summary", summary)
            .Str("then", deterministic ? "stop" : "backoff").Emit();
        mgr.CloseHop(trip, host, "failed", HopFailReasonName(reason));
        // Something else took the bot to another map before the hop started (its hearthstone to a vendor, a release):
        // the edge was never tried, and the way on may cross it again.
        if (reason == HopFailReason::BotState && hop.Src.GetMapId() != bot->GetMapId())
            return replan("edge " + std::to_string(hop.EdgeId) + " '" + hop.Title + "' not tried: " + summary);
        trip.FailedEdges.push_back(hop.EdgeId);
        std::string const why = "edge " + std::to_string(hop.EdgeId) + " '" + hop.Title + "' (kind " + std::to_string(uint32(hop.Kind))
            + ", content_key " + (hop.ContentKey.empty() ? std::string("-") : hop.ContentKey) + ", src_line " + (hop.SrcLine.empty() ? std::string("-") : hop.SrcLine)
            + ") " + HopFailReasonName(reason) + ": " + summary;
        if (deterministic)
            return abandon("hop_failed", "from " + where() + " to " + target() + ": " + why);
        mgr.BackOffPlanHop(bot, hop.EdgeId);
        if (trip.FailedEdges.size() >= 2)
            return abandon("hop_failed", "from " + where() + " to " + target() + ": second failure in the trip, " + why);
        return replan(why);
    }

    // The island recovery's one event, then the trip ends `island_recovery` and the step controller plans
    // again from where the bot now stands (TeleportedMidTrip, as for a teleport the trip did not plan).
    bool islandDone()
    {
        BotTravelTrip::IslandRecovery const& ir = trip.Island;
        bool const moved = bot->GetMapId() != ir.From.GetMapId() || bot->GetExactDist2d(ir.From) > ISLAND_MOVED_YD;
        BotEvent("Travel", "executor", "island_recovery").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
            .UInt("hop", trip.HopIndex + 1).Int("searched", ir.Searched).Bool("reached", ir.Reached).Bool("out_of_nodes", ir.OutOfNodes)
            .UInt("us", ir.Us).UInt("home_us", ir.HomeUs).Str("method", ir.Method).Str("hearth_skip", ir.HearthSkip).UInt("cast_result", ir.CastResult)
            .UInt("from_map", ir.From.GetMapId()).Real("from_x", ir.From.GetPositionX()).Real("from_y", ir.From.GetPositionY()).Real("from_z", ir.From.GetPositionZ())
            .UInt("to_map", ir.To.GetMapId()).Real("to_x", ir.To.GetPositionX()).Real("to_y", ir.To.GetPositionY()).Real("to_z", ir.To.GetPositionZ())
            .Real("dst_x", ir.HopDst.GetPositionX()).Real("dst_y", ir.HopDst.GetPositionY()).Real("dst_z", ir.HopDst.GetPositionZ())
            .UInt("landed_map", bot->GetMapId()).Real("landed_x", bot->GetPositionX()).Real("landed_y", bot->GetPositionY())
            .Real("landed_z", bot->GetPositionZ()).Bool("moved", moved).UInt("ms", getMSTimeDiff(ir.StartMs, now))
            .Str("outcome", moved ? "island_recovery" : "hop_failed").Emit();
        host.TakeTeleport();
        if (!moved)
        {
            // The teleport landed where the bot stalled (the graveyard or homebind is on its own island): no recovery.
            std::string const stall = ir.Stall + "; the island recovery (" + ir.Method + ") landed within "
                + std::to_string(uint32(ISLAND_MOVED_YD)) + " yd of the stall";
            trip.Island = BotTravelTrip::IslandRecovery();
            return abandon("hop_failed", stall);
        }
        std::string const detail = Trinity::StringFormat("{}; off the navmesh island (searched {} nodes, {} us): {} to {}", ir.Stall, ir.Searched,
            ir.Us, ir.Method, where());
        mgr.CloseTrip(bot, trip, host, "island_recovery", detail);
        mgr.ClearTrip(trip, host);
        host.TeleportedMidTrip();
        return false;
    }

    // The graveyard, else the homebind (BotSteer::SafeSpot, the under-the-world recovery's chain); a teleport
    // that does not take leaves the stall to the stop it would have had.
    bool islandTeleport(char const* skip)
    {
        BotTravelTrip::IslandRecovery& ir = trip.Island;
        ir.HearthSkip = skip;
        char const* method = "none";
        WorldLocation const to = BotSteer::SafeSpot(bot, method);
        ir.To = to;
        if (!BotSteer::TeleportToSafeSpot(bot, to))
        {
            ir.Method = "none";
            BotEvent("Travel", "executor", "island_recovery").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                .UInt("hop", trip.HopIndex + 1).Int("searched", ir.Searched).Bool("reached", ir.Reached).Bool("out_of_nodes", ir.OutOfNodes)
                .UInt("us", ir.Us).UInt("home_us", ir.HomeUs).Str("method", "none").Str("hearth_skip", ir.HearthSkip).UInt("cast_result", ir.CastResult)
                .UInt("from_map", ir.From.GetMapId()).Real("from_x", ir.From.GetPositionX()).Real("from_y", ir.From.GetPositionY()).Real("from_z", ir.From.GetPositionZ())
                .UInt("to_map", to.GetMapId()).Real("to_x", to.GetPositionX()).Real("to_y", to.GetPositionY()).Real("to_z", to.GetPositionZ())
                .Str("tried", method).Emit();
            std::string const stall = ir.Stall;
            trip.Island = BotTravelTrip::IslandRecovery();
            return abandon("hop_failed", stall);
        }
        ir.Method = method;
        ir.Phase = 2;
        ir.StartMs = now;
        host.RefreshStepBudget(now);
        return true;
    }

    bool IslandRecovery()
    {
        if (trip.Island.Phase)
        {
            BotTravelTrip::IslandRecovery& ir = trip.Island;
            host.RefreshStepBudget(now);
            if (ir.Phase == 1)
            {
                // The Hearthstone: the trip holds the bot (no walk is issued) until the landing; a cast that ends without
                // one (interrupted, refused at its end) falls back to the teleport.
                bool const landed = bot->GetMapId() != ir.From.GetMapId() || bot->GetExactDist2d(ir.From) > ISLAND_MOVED_YD;
                if (landed && !bot->IsBeingTeleported())
                    return Done(islandDone());
                if (bot->IsBeingTeleported() || bot->FindCurrentSpellBySpellId(BotIds::HEARTHSTONE_SPELL))
                    return Done(true);
                if (!ir.CastEndMs)
                    ir.CastEndMs = now;
                if (getMSTimeDiff(ir.CastEndMs, now) < ISLAND_LANDING_GRACE_MS)
                    return Done(true);
                return Done(islandTeleport("cast_failed"));
            }
            // Phase 2: the teleport settles (the near teleport's acknowledgement), then the trip ends.
            if (bot->IsBeingTeleported() && getMSTimeDiff(ir.StartMs, now) < ISLAND_TELEPORT_SETTLE_MS)
                return Done(true);
            return Done(islandDone());
        }
        return false;
    }

    bool TripEnded()
    {
        if (trip.HopIndex >= trip.Hops.size())
        {
            host.TakeTeleport();
            mgr.ClearTrip(trip, host);
            return Done(false);
        }
        return false;
    }

    bool TeleportSince()
    {
        // A teleport completed since the last tick (BotMgr::AcknowledgeTeleport). The trip planned it only when the current
        // hop is an edge hop that acted (a portal, a hearth, a flight) or an areatrigger hop the walk crosses (portedOnTheWalk
        // below); the hop-done checks below take those. Any other teleport (a GM port, a summon, corpse recovery, a
        // fast-forward) leaves the trip's next point wherever the bot was: the trip ends here and the step controller plans
        // again from where the bot now stands on its next tick.
        if (host.TakeTeleport())
        {
            BotRouterHop const& th = trip.Hops[trip.HopIndex];
            bool planned = false;
            if (th.EdgeId != 0)
            {
                if (trip.ActionDone)
                    planned = true;
                else
                {
                    PlanHop eh;
                    bool const have = trip.EdgeResolved ? (eh = trip.EdgeHop, true) : sBotRouter->GetHop(th.EdgeId, th.Reverse, eh);
                    planned = have && (eh.Kind == 3 || (eh.Kind == 10 && (eh.RefType == 4 || eh.RefType == BotRouter::AT_SPAWN_REF_TYPE)) || ((eh.Kind == 12 || eh.Kind == 13) && eh.WalkPortal));
                }
            }
            // The walk to an areatrigger hop's source ends inside the trigger (edge 46's source lies 9 yd into trigger 527's
            // 10 yd sphere), so the client stand-in can port the bot before this walk hop sees its arrival. A port that
            // lands at the next hop's destination is that hop's own teleport: the walk is done and the areatrigger hop's
            // portedOnTheWalk rule closes it on this tick.
            else if (trip.HopIndex + 1 < trip.Hops.size() && trip.Hops[trip.HopIndex + 1].EdgeId != 0)
            {
                BotRouterHop const& nh = trip.Hops[trip.HopIndex + 1];
                PlanHop eh;
                if (sBotRouter->GetHop(nh.EdgeId, nh.Reverse, eh)
                    && (eh.Kind == 3 || (eh.Kind == 10 && (eh.RefType == 4 || eh.RefType == BotRouter::AT_SPAWN_REF_TYPE)) || ((eh.Kind == 12 || eh.Kind == 13) && eh.WalkPortal))
                    && eh.Dst.GetMapId() == bot->GetMapId() && bot->GetExactDist2d(eh.Dst) <= 25.0f)
                {
                    planned = true;
                    BotEvent("Travel", "executor", "hop_done").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                        .UInt("hop", trip.HopIndex + 1).UInt("hops", uint32(trip.Hops.size())).Str("kind", th.Kind).UInt("edge_id", 0)
                        .UInt("ms", now - trip.EvHopOpenMs).Str("how", "ported").Emit();
                    mgr.CloseHop(trip, host, "done", "ported");
                    if (!nextHop())
                        return Done(false);
                }
            }
            // A movement spell on the way (Blink, Shimmer) is part of the walk: the hop goes on from where the bot landed.
            if (!planned && !trip.ActionDone && host.WalkOnAfterShortTeleport())
                return false;
            if (!planned)
            {
                uint32 const hopNo = trip.HopIndex + 1, hops = uint32(trip.Hops.size());
                std::string const kind = th.Kind;
                BotEvent("Travel", "executor", "teleported").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", hopNo).UInt("hops", hops)
                    .Str("kind", kind).UInt("edge_id", th.EdgeId).UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
                mgr.CloseTrip(bot, trip, host, "teleported", Trinity::StringFormat("hop {}/{} {} to {}", hopNo, hops, kind, where()));
                mgr.ClearTrip(trip, host);
                // The step's one plan was this trip: without the reset its travel check never asks the router again, and
                // the step steers straight at its point from the landing (through the air down Teldrassil).
                host.TeleportedMidTrip();
                return Done(false);
            }
        }
        return false;
    }

    bool SettleWait()
    {
        // A flight or a teleport still settling (an edge hop's landing) is not the next hop's business: wait it out.
        if (!trip.ActionDone && (bot->IsInFlight() || bot->IsBeingTeleported() || !bot->m_taxi.empty()))
        {
            host.RefreshStepBudget(now);
            return Done(true);
        }
        return false;
    }

    bool SelectHop()
    {
        hp = &trip.Hops[trip.HopIndex];
        k = uint32(trip.Hops.size());
        return false;
    }

    bool WalkMapCheck()
    {
        BotRouterHop const& h = *hp;
        if (h.Dst.Map != bot->GetMapId())
            return Done(replan("hop " + std::to_string(trip.HopIndex + 1) + "/" + std::to_string(k) + " walks on map " + std::to_string(h.Dst.Map)
                + ", the bot is on map " + std::to_string(bot->GetMapId())));
        return false;
    }

    bool WalkTarget()
    {
        BotRouterHop const& h = *hp;
        x = h.Dst.X; y = h.Dst.Y; z = h.Dst.Z;
        zSource = "given";
        hopOpening = trip.EvHopOpen != trip.HopIndex;
        if (hopOpening)
        {
            trip.WalkZHop = UINT32_MAX;
            trip.FarZHop = UINT32_MAX;
            trip.NearZHop = UINT32_MAX;
            trip.WalkZTryMs = 0;
            trip.WalkZTries = 0;
            trip.FlyBlocked = 0;
            trip.FlyBlockedWhy.clear();
            trip.FlyBlockedMs = 0;
            trip.FlyBlockedFlights = 0;
            trip.FlyBlockedOffIsland = false;
            trip.LiquidScanned = false;
            trip.LiquidScannedNear = false;
            trip.LiquidFlights = 0;
            trip.FlyToSet = false;
        }
        // A z-less hop to the source of an AreaTrigger edge (the Deadmines entrance, edge 207: src_z NULL at trigger
        // 78's box) is aimed at the trigger's own floor, the floor its teleport fires on: the surface under the trigger's
        // centre (AreaTrigger.db2). The top-down ground there is the hill over the mine (z 66.4), where a flight landed and
        // no walk leads down to the cave (z 24.6); with the trigger's floor the leg's target is under cover, and the flight
        // planner lands only at an open-sky point the cave is walked from (CutBackToOpenSky), else the bot rides.
        if (z == 0.0f && trip.HopIndex + 1 < trip.Hops.size())
        {
            BotRouterHop const& nh = trip.Hops[trip.HopIndex + 1];
            PlanHop eh;
            if (sBotRouter->GetHop(nh.EdgeId, nh.Reverse, eh) && !eh.Reverse
                && (eh.Kind == 3 || (eh.Kind == 10 && eh.RefType == 4)))
                if (AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(eh.RefId))
                    if (uint32(at->ContinentID) == bot->GetMapId() && Dist2D(at->Pos.X, at->Pos.Y, x, y) <= 25.0f)
                    {
                        float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), at->Pos.X, at->Pos.Y, at->Pos.Z + 1.0f, true, 20.0f);
                        z = floor > INVALID_HEIGHT ? floor : at->Pos.Z;
                        zSource = "trigger";
                    }
        }
        // A z-less hop to the source of a gameobject edge (a portal clicked in a portal room under a tower) is aimed at
        // the floor under the gameobject's spawn on the bot's map: the vmap floor near the bot's height there is a
        // surface over the room, and the top-down floor probe does not see a room under the terrain.
        if (z == 0.0f && trip.HopIndex + 1 < trip.Hops.size())
        {
            BotRouterHop const& nh = trip.Hops[trip.HopIndex + 1];
            PlanHop eh;
            if (sBotRouter->GetHop(nh.EdgeId, nh.Reverse, eh) && !eh.Reverse && eh.RefType == 2 && eh.RefId
                && (eh.Kind == 1 || eh.Kind == 10))
            {
                constexpr float GAMEOBJECT_HOP_NEAR_YD = 25.0f;
                BotWorldIndex::SpawnPos const* best = nullptr;
                float bestD = GAMEOBJECT_HOP_NEAR_YD;
                for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(eh.RefId))
                {
                    if (spawn.Map != bot->GetMapId())
                        continue;
                    float const d = Dist2D(spawn.X, spawn.Y, x, y);
                    if (d <= bestD)
                    {
                        bestD = d;
                        best = &spawn;
                    }
                }
                if (best)
                {
                    float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), best->X, best->Y, best->Z + 1.0f, true, 20.0f);
                    z = floor > INVALID_HEIGHT && std::fabs(floor - best->Z) <= 5.0f ? floor : best->Z;
                    zSource = "gameobject";
                }
            }
        }
        if (z == 0.0f)
        {
            // No z (a guide step's world point, a node whose source row has none). The floor there the navmesh
            // walks the bot to, chosen once and kept for the hop - a point over two floors (the Shadowglen exit: the
            // walkway at 1361 and a disconnected ledge at 1383) must not follow the bot's height to the floor it cannot
            // reach. Asked at the hop's open and, while none is chosen, every ROUTED_WALK_MESH_Z_RETRY_MS within
            // ROUTED_WALK_MESH_Z_YD of the point.
            if (trip.WalkZHop != trip.HopIndex && h.Kind == "walk" && !bot->IsFlying() && trip.WalkZTries < ROUTED_WALK_MESH_Z_TRIES
                && (hopOpening || getMSTimeDiff(trip.WalkZTryMs, now) >= ROUTED_WALK_MESH_Z_RETRY_MS)
                && std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y) <= ROUTED_WALK_MESH_Z_YD)
            {
                trip.WalkZTryMs = now;
                ++trip.WalkZTries;
                float meshZ = 0.0f;
                char const* how = "mesh";
                BotRouterHop const* next = trip.HopIndex + 1 < trip.Hops.size() ? &trip.Hops[trip.HopIndex + 1] : nullptr;
                if (FindMeshFloor(bot, x, y, next, meshZ, how))
                {
                    trip.WalkZHop = trip.HopIndex;
                    trip.WalkZ = meshZ;
                    trip.WalkZSource = how;
                }
            }
            // Until then the hop aims at the floor FindFarFloor chooses at the hop's open: the floor near the bot's height
            // (below) misses a floor above the bot and reads the terrain over it, where a flight would land.
            if (hopOpening && trip.WalkZHop != trip.HopIndex)
            {
                BotRouterHop const* next = trip.HopIndex + 1 < trip.Hops.size() ? &trip.Hops[trip.HopIndex + 1] : nullptr;
                if (FindFarFloor(bot, x, y, next, trip.FarZ, trip.FarZSource))
                    trip.FarZHop = trip.HopIndex;
            }
            if (trip.WalkZHop == trip.HopIndex)
            {
                z = trip.WalkZ;
                zSource = trip.WalkZSource;
            }
            else if (trip.FarZHop == trip.HopIndex)
            {
                z = trip.FarZ;
                zSource = trip.FarZSource;
            }
            else
            {
                // No floor the navmesh reaches yet: the floor near the bot's own height first (vmaps: a crypt or a
                // building), else the terrain. Read at the hop's open and again each time the distance to the point halves, down
                // to NEAR_Z_EVERY_TICK_YD, from where it is read each tick.
                constexpr float NEAR_Z_EVERY_TICK_YD = 40.0f;
                float const away = std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y);
                if (trip.NearZHop != trip.HopIndex || away <= NEAR_Z_EVERY_TICK_YD || away <= trip.NearZAtYd * 0.5f)
                {
                    float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, bot->GetPositionZ() + 5.0f, true, 100.0f);
                    float const ground = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), x, y);
                    trip.NearZHop = trip.HopIndex;
                    trip.NearZAtYd = away;
                    trip.NearZ = floor > INVALID_HEIGHT ? floor : (ground > INVALID_HEIGHT ? ground : bot->GetPositionZ());
                    trip.NearZSource = floor > INVALID_HEIGHT ? "vmap" : (ground > INVALID_HEIGHT ? "grid" : "bot");
                }
                z = trip.NearZ;
                zSource = trip.NearZSource;
            }
        }
        return false;
    }

    bool WalkHopOpen()
    {
        BotRouterHop const& h = *hp;
        if (hopOpening)
        {
            trip.EvHopOpen = trip.HopIndex;
            trip.EvHopOpenMs = now;
            trip.EvWatch = 0;
            trip.MountMs = 0;       // a new hop tries its mount at once; the retry throttle runs within the hop
            OpenHopSpan(trip, host, h);
            BotEvent("Travel", "executor", "hop_open").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                .Str("kind", h.Kind).UInt("edge_id", h.EdgeId).Str("title", h.Title).Real("cost_s", h.CostS)
                .Real("dst_x", x).Real("dst_y", y).Real("z_given", h.Dst.Z).Real("z_used", z).Str("z_source", zSource)
                .Real("d2", std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y)).Real("bot_z", bot->GetPositionZ())
                .Emit();
        }
        d2 = std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y);
        held = bot->IsInCombat() || BotTravelMgr::WaitsOutCast(bot);
        return false;
    }

    bool FlyBlockedRepend()
    {
        BotRouterHop const& h = *hp;
        // A pending blocked-walk flight waits ROUTED_FLY_BLOCKED_PENDING_MS of this executor's own time: a fight, a cast or
        // a gap in which another layer drove the bot (a rest) restarts its clock and its mount try, so a pull that dismounts
        // the bot mid-summon does not end the flight before the mount is summoned again.
        if (trip.FlyBlocked == 2 && (held || (trip.WalkTickMs && now - trip.WalkTickMs > ROUTED_WALK_GAP_MS)))
        {
            trip.FlyBlockedMs = now;
            trip.MountMs = 0;
        }
        // A blocked-walk flight that came down short of the hop's point (a pull dismounted the bot in the air, a leg cut
        // short) is flown again: the walk from where it landed is still blocked. Not while it is in the air, held, or
        // within FLIGHT_CUT_SHORT_YD of the point (the walk finishes it).
        if (h.Kind == "walk" && trip.FlyBlocked == 3 && !trip.FlyToSet && !held && !bot->IsFlying() && !bot->IsInFlight()
            && bot->movespline->Finalized() && trip.FlyBlockedFlights < ROUTED_FLY_BLOCKED_FLIGHTS
            && Distance3D(bot, x, y, z) > FLIGHT_CUT_SHORT_YD)
        {
            float lx = 0.0f, ly = 0.0f;
            // A leg that came down at its planned end (the open-sky point the covered hop point is walked from) did what
            // it was planned for: flown again it lands at the same place, so the hop walks on from there, and the watchdog
            // starts over from the landing (the island verdict that made the flight pending was the launch spot's).
            if (mgr.LandedAtFlightEnd(bot, x, y))
            {
                BotEvent("Travel", "executor", "fly_blocked").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                    .UInt("hop", trip.HopIndex + 1).Str("outcome", "landed_walk").Str("walk_blocked", trip.FlyBlockedWhy)
                    .UInt("flights", trip.FlyBlockedFlights).Real("d3", Distance3D(bot, x, y, z)).Real("dst_x", x).Real("dst_y", y)
                    .Real("dst_z", z).Bool("mounted", bot->IsMounted()).Emit();
                trip.FlyBlocked = 4;
                trip.FlyBlockedOffIsland = false;
                trip.WalkBest = 0.0f;
                trip.WalkBestMs = now;
            }
            else if (!mgr.LaunchedFlightTarget(bot, lx, ly))
            {
                BotEvent("Travel", "executor", "fly_blocked").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                    .UInt("hop", trip.HopIndex + 1).Str("outcome", "repend").Str("walk_blocked", trip.FlyBlockedWhy)
                    .UInt("flights", trip.FlyBlockedFlights).Real("d3", Distance3D(bot, x, y, z)).Real("dst_x", x).Real("dst_y", y)
                    .Real("dst_z", z).Bool("mounted", bot->IsMounted()).Emit();
                trip.FlyBlocked = 2;
                trip.FlyBlockedMs = now;
                trip.MountMs = 0;
            }
        }
        return false;
    }

    bool LiquidScan()
    {
        BotRouterHop const& h = *hp;
        // The hop is ridden the way a player mounts before a run: summon the mount (TryStartMount's rule: level,
        // outdoors, the area's flags, a ride that beats the walk) - a fly hop needs it for MoveToArriving's TryFlyTo.
        // An unmounted bot seen indoors is tried again the tick it is outdoors (a player mounts on the doorstep),
        // not ROUTED_MOUNT_RETRY_MS after its last try - by then the walk has carried it through whatever stands outside
        // the door. Every indoor tick sets the latch: a try at an open spot inside (a ruined tower's floor under the sky)
        // that is refused as not worth it clears it, and the next indoor tick sets it again.
        outdoors = bot->IsOutdoors();
        if (!outdoors && !bot->IsMounted())
            trip.MountIndoors = true;
        outdoorsNow = trip.MountIndoors && outdoors && !bot->IsMounted();
        // A walk hop whose walk cannot reach its point (FlyBlocked 2, below) is flown: the mount is summoned
        // whatever the ride-vs-walk price, then TryFlyTo is asked with the walk's verdict. A bot that cannot mount here, a
        // refused leg or a flight not launched within ROUTED_FLY_BLOCKED_PENDING_MS walks on (FlyBlocked 4) and the stall
        // handling below runs as before.
        // A walk whose path crosses harmful liquid (the bot's search crosses the shallow-liquid polys only when no
        // dry way reaches the point: Spelunker Lockeye 189052 on a strip a lava ring surrounds) is a blocked walk for a bot that
        // can fly here, the way a player flies over the lava: the flight is pending to the first dry point past the liquid,
        // or to the hop's point when the path ends in the liquid. A bot that cannot fly walks across (the path pays 25x for
        // the liquid polys, BotAI::UpdateLiquidHazard does not turn a crossing back).
        if (h.Kind == "walk" && trip.FlyBlocked <= 1 && !held && bot->IsAlive() && !bot->IsFlying() && !bot->IsInFlight()
            && trip.LiquidFlights < ROUTED_LIQUID_FLIGHTS
            && (!trip.LiquidScanned || (!trip.LiquidScannedNear && d2 <= ROUTED_LIQUID_NEAR_YD)))
        {
            trip.LiquidScanned = true;
            if (d2 <= ROUTED_LIQUID_NEAR_YD)
                trip.LiquidScannedNear = true;
            BotHazard::LiquidContact here;
            if (CanFlyByTravel(bot) && !trip.WalksOn(bot->GetMapId()) && !host.WalksOnly() && !BotHazard::InHarmfulLiquid(bot, here))
            {
                BotHazard::LiquidCrossing const c = BotHazard::FindLiquidCrossing(bot, x, y, z, ROUTED_LIQUID_SCAN_YD);
                bool const pointWet = c.Crosses && !c.Exit && BotHazard::GetLiquidContact(bot, x, y, z).Contact;
                bool const fly = c.Crosses && !pointWet;
                if (c.Crosses)
                    BotEvent("Travel", "executor", "walk_blocked").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                        .UInt("hop", trip.HopIndex + 1).Str("signal", "liquid_crossing").Real("d2", d2).Real("dst_x", x).Real("dst_y", y)
                        .Real("dst_z", z).UInt("liquid", c.Entry).Real("first_wet_yd", c.FirstWetYd).Real("wet_yd", c.WetYd)
                        .Real("scanned_yd", c.Scanned).UInt("path_type", c.PathType).Bool("exit", c.Exit).Real("exit_x", c.ExitX)
                        .Real("exit_y", c.ExitY).Real("exit_z", c.ExitZ).Real("exit_yd", c.ExitYd).Bool("point_wet", pointWet)
                        .Real("path_end_x", c.PathEndX).Real("path_end_y", c.PathEndY).Real("path_end_z", c.PathEndZ).Bool("fly", fly).Emit();
                if (fly)
                {
                    trip.FlyBlocked = 2;
                    trip.FlyBlockedMs = now;
                    trip.MountMs = 0;
                    ++trip.LiquidFlights;
                    trip.FlyBlockedOffIsland = false;
                    trip.FlyToSet = c.Exit;
                    trip.FlyToX = c.ExitX;
                    trip.FlyToY = c.ExitY;
                    trip.FlyToZ = c.ExitZ;
                    trip.FlyBlockedWhy = fmt::format("liquid_crossing: the walk crosses liquid {} for {:.0f} yd from {:.0f} yd on; flown to {}",
                        c.Entry, c.WetYd, c.FirstWetYd, c.Exit ? fmt::format("its far side ({:.1f}, {:.1f}, {:.1f})", c.ExitX, c.ExitY, c.ExitZ)
                            : std::string("the point"));
                }
            }
        }
        return false;
    }

    bool CrossingFlight()
    {
        BotRouterHop const& h = *hp;
        // A crossing flown to its far side (not the hop's point): the leg is followed until it lands (TryFlyTo's
        // Travel.flight.leg landed row), then the walk goes on from there and may be scanned again.
        if (h.Kind == "walk" && trip.FlyBlocked == 3 && trip.FlyToSet)
        {
            if (mgr.TryFlyTo(bot, trip.FlyToX, trip.FlyToY, trip.FlyToZ, trip.FlyBlockedWhy.c_str()))
            {
                host.RefreshStepBudget(now);
                return Done(true);
            }
            trip.FlyToSet = false;
            trip.FlyBlocked = 0;
            trip.LiquidScannedNear = false;
            trip.WalkBest = d2;
            trip.WalkBestMs = now;
        }
        return false;
    }

    BotEvent flyBlockedEvent(char const* outcome)
    {
        BotEvent ev("Travel", "executor", "fly_blocked");
        ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
            .Str("outcome", outcome).Str("walk_blocked", trip.FlyBlockedWhy).Real("d2", d2)
            .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Bool("mounted", bot->IsMounted()).Bool("in_combat", bot->IsInCombat());
        return ev;
    }

    // Back to the walk after a blocked-walk flight that was not flown; one that was pending from the stall, or for a
    // point the island test found off the bot's navmesh island (no walk reaches it), lets the watchdog fire on the next
    // tick (the exit object / island recovery), not a whole ROUTED_WALK_STALL_MS later. An island verdict holds only
    // while no flight of this hop has moved the bot: from where a flight came down the walk is judged afresh.
    void flyBlockedGiveUp(char const* outcome, std::string const& detail)
    {
        flyBlockedEvent(outcome).Str("detail", detail).Emit();
        mgr.EndLaunchWalk(bot);
        bool const atStall = trip.FlyBlockedWhy.rfind("stall", 0) == 0 || (trip.FlyBlockedOffIsland && !trip.FlyBlockedFlights);
        trip.FlyBlocked = 4;
        if (atStall)
            trip.WalkBestMs = now - ROUTED_WALK_STALL_MS - 1;
    }

    // The hop's one blocked-walk test: may this bot fly the hop (a walk hop, flight-capable here, the step not walked only),
    // and is the point off the bot's navmesh island - searched from the bot (the stall's own search when given, else
    // ISLAND_QUICK_NODES), and, when that is not decisive (out of nodes, an unloaded tile), from the point toward the
    // bot. Off the island, a point held aloft (PointHeldAloft), or a walk that stalled for ROUTED_WALK_STALL_MS after a
    // blocked/partial walk was seen on this hop (FlyBlocked 1 at the stall, \a stalled), makes the flight pending (FlyBlocked 2); anything else marks the hop
    // checked (1). Travel.executor.walk_blocked is its row. A `|walk` row bars the early signals only: its stall is
    // flown before the island recovery takes the bot away (a point the walk never reached, as any other stall).
    bool checkWalkBlocked(char const* signal, IslandSearch const* fromBot, bool stalled)
    {
        trip.FlyBlocked = 1;
        if (!CanFlyByTravel(bot) || trip.WalksOn(bot->GetMapId()) || (host.WalksOnly() && !stalled) || !bot->IsAlive())
            return false;
        IslandSearch const fwd = fromBot ? *fromBot : SearchIsland(bot, x, y, z, false, false, ISLAND_QUICK_NODES);
        bool off = fwd.R.OffIsland();
        IslandSearch rev;
        bool revRan = false;
        if (!off && !fwd.R.Reached)
        {
            rev = SearchIsland(bot, x, y, z, false, /*fromPoint*/ true, ISLAND_QUICK_NODES);
            revRan = true;
            off = rev.R.OffIsland();
        }
        bool const aloft = !off && PointHeldAloft(bot, x, y, z);
        bool const fly = off || aloft || stalled;
        BotEvent ev("Travel", "executor", "walk_blocked");
        ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
            .Str("signal", signal).Real("d2", d2).Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
            .Str("island_from_bot", IslandVerdict(fwd.R)).Int("searched_from_bot", fwd.R.Searched).UInt("us_from_bot", fwd.Us)
            .Bool("aloft", aloft).Bool("fly", fly);
        if (revRan)
            ev.Str("island_from_point", IslandVerdict(rev.R)).Int("searched_from_point", rev.R.Searched).UInt("us_from_point", rev.Us);
        ev.Emit();
        if (!fly)
            return false;
        trip.FlyBlocked = 2;
        trip.FlyBlockedMs = now;
        trip.MountMs = 0;
        trip.FlyBlockedOffIsland = off;
        trip.FlyBlockedWhy = aloft
            ? fmt::format("{}: the point is held above the navmesh floor under it", signal)
            : off
            ? fmt::format("{}: the point is off the bot's navmesh island (searched from the {}: {} nodes)", signal,
                fwd.R.OffIsland() ? "bot" : "point", fwd.R.OffIsland() ? fwd.R.Searched : rev.R.Searched)
            : fmt::format("{}: the walk made no progress for {} s (island from the bot {}{}{})", signal, ROUTED_WALK_STALL_MS / IN_MILLISECONDS,
                IslandVerdict(fwd.R), revRan ? ", from the point " : "", revRan ? IslandVerdict(rev.R) : "");
        return true;
    }

    // A pending flight whose mount is refused goes on over the walk to an open launch place: the walk already pending - a
    // refusal on the way there is not its answer, one at the place is, unless the bot is not out of the door yet - or, for a bot
    // refused because it is \a indoors, one searched for now. A step that is walked only, and a crossing flown to its far side,
    // have no such walk (MoveTo does not take it).
    bool walksToLaunch(bool indoors)
    {
        if (trip.FlyToSet || host.WalksOnly())
            return false;
        switch (mgr.GetLaunchState(bot, x, y))
        {
            case BotTravelMgr::LaunchState::None:
                return indoors && mgr.StartLaunchWalk(bot, x, y, z, trip.FlyBlockedWhy.c_str());
            case BotTravelMgr::LaunchState::There:
                return indoors;
            default:
                return true;
        }
    }

    // A bot under a roof whose hop is long enough to fly, and whose point no plain navmesh path reaches from here, walks out to
    // the nearest open launch place at once: the walk toward the point ends at a wall or a drop inside. A launch place farther
    // than the point is not taken, nor any once a flight to the point has landed: the bot is walking in from there. The hop has
    // no blocked walk (that one asks walksToLaunch).
    void walksOutToFly()
    {
        BotRouterHop const& h = *hp;
        if ((h.Kind != "walk" && h.Kind != "fly") || trip.FlyBlocked > 1 || trip.WalksOn(bot->GetMapId()) || host.WalksOnly() || !CanFlyByTravel(bot)
            || d2 < sBotConfig->Travel.Flight.MinDistance || mgr.GetLaunchState(bot, x, y) != BotTravelMgr::LaunchState::None
            || mgr.FlewToFlightEnd(bot, x, y))
            return;
        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        if (path.GetPathType() != PATHFIND_NORMAL)
            mgr.StartLaunchWalk(bot, x, y, z, nullptr, d2);
    }

    bool TryMount()
    {
        BotRouterHop const& h = *hp;
        flyPending = h.Kind == "walk" && trip.FlyBlocked == 2;
        // A pending blocked-walk flight cleared MountMs: its mount is tried on the first tick, once.
        if (!held && !bot->IsMounted() && (outdoorsNow || now - trip.MountMs > ROUTED_MOUNT_RETRY_MS))
        {
            trip.MountMs = now;
            std::string summary;
            bool indoors = false;
            bool const mounted = mgr.TryStartMount(bot, d2, summary, &indoors, flyPending);
            trip.MountIndoors = indoors;
            if (mounted || !summary.empty())
                BotEvent("Travel", "executor", "mount").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                    .Str("kind", h.Kind).Bool("mounted", mounted).Real("d2", d2).Str("summary", summary)
                    .Str("retry", flyPending ? "walk_blocked" : (outdoorsNow ? "outdoors" : "timer")).Bool("indoors", indoors).Emit();
            if (flyPending && !mounted && !walksToLaunch(indoors))
                flyBlockedGiveUp("no_mount", summary.empty() ? std::string("no mount applies here (level, area or indoors)") : summary);
            else if (!flyPending && !mounted && indoors)
                walksOutToFly();
        }
        return false;
    }

    bool LaunchBlockedFlight()
    {
        BotRouterHop const& h = *hp;
        if (h.Kind == "walk" && trip.FlyBlocked == 2 && !held)
        {
            if (bot->IsMounted())
            {
                if (trip.FlyToSet ? mgr.TryFlyTo(bot, trip.FlyToX, trip.FlyToY, trip.FlyToZ, trip.FlyBlockedWhy.c_str())
                    : mgr.TryFlyTo(bot, x, y, z, trip.FlyBlockedWhy.c_str()))
                {
                    trip.FlyBlocked = 3;
                    ++trip.FlyBlockedFlights;
                    flyBlockedEvent("launched").Emit();
                    // The flight is progress: the watchdog starts over from here.
                    trip.WalkBest = d2;
                    trip.WalkBestMs = now;
                    trip.WalkAnchorX = bot->GetPositionX();
                    trip.WalkAnchorY = bot->GetPositionY();
                    trip.WalkTickMs = now;
                    host.RefreshStepBudget(now);
                    return Done(true);
                }
                // The leg is flown from an open place the bot walks to first: the flight stays pending over that walk.
                float lx = 0.0f, ly = 0.0f, lz = 0.0f;
                if (mgr.LaunchWalk(bot, trip.FlyToSet ? trip.FlyToX : x, trip.FlyToSet ? trip.FlyToY : y, lx, ly, lz))
                {
                    // No walk leaves a stranded bot's place, the one to the launch place neither.
                    if (mgr.Stranded(bot))
                    {
                        flyBlockedGiveUp("refused", "the walk to the launch place is blocked");
                        return false;
                    }
                    trip.FlyBlockedMs = now;
                    return false;
                }
                // TryFlyTo's own Travel.flight.leg row (result=refused, why) names the check that refused it.
                flyBlockedGiveUp("refused", "TryFlyTo did not launch (Travel.flight.leg result=refused names the check)");
            }
            else
            {
                // The pending time runs at the launch place, not over the walk to it, which has a time limit of its own.
                BotTravelMgr::LaunchState const launch = mgr.GetLaunchState(bot, trip.FlyToSet ? trip.FlyToX : x, trip.FlyToSet ? trip.FlyToY : y);
                if (launch == BotTravelMgr::LaunchState::Walking)
                    trip.FlyBlockedMs = now;
                else if (launch == BotTravelMgr::LaunchState::Expired)
                    flyBlockedGiveUp("pending_timeout", "not mounted: the launch place was not reached");
                else if (getMSTimeDiff(trip.FlyBlockedMs, now) > ROUTED_FLY_BLOCKED_PENDING_MS)
                    flyBlockedGiveUp("pending_timeout", "not mounted");
            }
        }
        return false;
    }

    bool IssueWalk()
    {
        BotRouterHop const& h = *hp;
        host.RefreshStepBudget(now);
        outcome = host.MoveTo(x, y, z, ROUTED_WALK_ARRIVE_YD, /*allowFly*/ h.Kind == "fly" || CanFlyByTravel(bot), "router", &steer,
            BotArriveMetric::Horizontal);
        return false;
    }

    bool ArrivedCheck()
    {
        BotRouterHop const& h = *hp;
        // The mover is the only arrival test - the hop is done when it reports Arrived, so the watchdog below never
        // judges an arrived bot (d2 is the mount distance and an event field; the watchdog's measure is ReadWalkProgress).
        if (outcome == BotMoveOutcome::Arrived)
        {
            BotEvent("Travel", "executor", "hop_done").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                .Str("kind", h.Kind).UInt("edge_id", h.EdgeId).UInt("ms", now - trip.EvHopOpenMs).Emit();
            mgr.CloseHop(trip, host, "done", "arrived");
            if (!nextHop())
                return Done(false);
            return Done(true);
        }
        return false;
    }

    bool LogMove()
    {
        if (outcome == BotMoveOutcome::Walking && sBotEventLog->Enabled())
        {
            // What TC's PathGenerator (the MovePoint planner) builds from here to the point the bot was
            // sent to: the hop's Dst, or the steering leg toward it.
            PathGenerator path(bot);
            bool const found = path.CalculatePath(steer.X, steer.Y, steer.Z, false);
            Movement::PointsArray const& pts = path.GetPath();
            G3D::Vector3 const end = pts.empty() ? G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()) : pts.back();
            float len = 0.0f;
            for (size_t i = 1; i < pts.size(); ++i)
                len += (pts[i] - pts[i - 1]).length();
            BotEvent("Travel", "executor", "move").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                .Real("d2", d2).Bool("path_found", found).UInt("path_type", uint32(path.GetPathType())).UInt("points", pts.size())
                .Real("path_len", len).Real("end_x", end.x).Real("end_y", end.y).Real("end_z", end.z)
                .Real("end_to_dst", std::hypot(end.x - x, end.y - y)).Bool("leg", steer.Leg).Str("dst_shortcut", steer.DstShortcut)
                .Real("dst_z", z).Str("z_source", zSource).Real("steer_z", steer.Z).Emit();
        }
        return false;
    }

    bool EarlyBlocked()
    {
        BotRouterHop const& h = *hp;
        // The earliest sign the walk cannot finish - BotSteer accepted no leg (steer.blocked), or its navmesh
        // path straight to the point ends ROUTED_FLY_BLOCKED_GAP_YD short of it - runs the hop's one island test; the
        // flight it makes pending is launched from the next tick (mount first). No pathfind of its own: the signals are
        // BotSteer's, from the calls that planned.
        // Only under Bot.Travel.Flight.MinDistance: a longer hop is TryFlyTo's own (MoveTo asks it every tick).
        if (h.Kind == "walk" && trip.FlyBlocked == 0 && !held && outcome != BotMoveOutcome::Flying && !bot->IsFlying()
            && d2 < sBotConfig->Travel.Flight.MinDistance)
        {
            bool const partial = (steer.DirectType & PATHFIND_INCOMPLETE) && !(steer.DirectType & PATHFIND_NOT_USING_PATH)
                && steer.DirectGap > ROUTED_FLY_BLOCKED_GAP_YD;
            if (steer.Blocked || partial)
                checkWalkBlocked(steer.Blocked ? "steer_blocked" : "partial_path", nullptr, false);
        }
        return false;
    }

    template <typename Event>
    bool WalkStalled(WalkProgress const& prog, Event const& watchdogEvent)
    {
        BotRouterHop const& h = *hp;
        // Whether the hop's point lies on the bot's navmesh island (one search, on the stall only).
        // The point's side first, on the quick budget: a ledge or a cliff top is a small island that search
        // finishes, where the bot's side runs the whole ISLAND_TEST_NODES pool out on the map thread.
        IslandSearch island = SearchIsland(bot, x, y, z, false, /*fromPoint*/ true, ISLAND_QUICK_NODES);
        if (!island.R.OffIsland())
            island = SearchIsland(bot, x, y, z, true);
        bool const canRecover = host.CanIslandRecover();
        // A bot off the navmesh is judged from the polygon its place snaps to, so the search alone does not find it stranded.
        std::string strandedDetail;
        bool const stranded = mgr.Stranded(bot, &strandedDetail, /*stalled*/ true);
        watchdogEvent("fired").Bool("stranded", stranded)
            .Str("island", IslandVerdict(island.R)).Int("island_searched", island.R.Searched).UInt("island_us", island.Us)
            .Int("island_searched_before", island.SearchedBefore).UInt("island_first_us", island.FirstUs)
            .UInt("island_edges_before", island.EdgesBefore).Bool("island_reload", island.Reload).UInt("island_reload_grids", island.Grids)
            .Str("island_reload_skip", island.ReloadSkip).UInt("island_edges_after", island.R.UnloadedEdges)
            .UInt("island_missing_tile_edges", island.MissingTileEdges).Bool("island_can_recover", canRecover).Emit();
        // The stall was called at once because the point tested off the bot's navmesh island and no flight took it there. From
        // where the bot stands now the walk reaches it: the walk goes on, once per hop, and is timed from here.
        if (h.Kind == "walk" && trip.FlyBlocked == 4 && trip.FlyBlockedOffIsland && !trip.FlyBlockedFlights
            && trip.FlyBlockedWhy.rfind("stall", 0) != 0 && island.R.Reached && !island.R.OffIsland())
        {
            trip.FlyBlockedOffIsland = false;
            watchdogEvent("recovery").Str("order", "walk_reaches").Emit();
            trip.WalkBest = d2;
            trip.WalkBestMs = now;
            return Done(true);
        }
        // The stuck recovery's order: a flight to the hop's point first, the exit object and the island recovery
        // (the Hearthstone, the graveyard / homebind teleport) last. A flight-capable bot whose blocked-walk flight is
        // pending or in the air waits for it; one whose flight came down short flies again (up to
        // ROUTED_FLY_BLOCKED_FLIGHTS); one not yet flown on this hop makes the flight pending (the stall is the
        // blocked walk's signal). Only a refused or failed flight (FlyBlocked 4), or a bot that cannot fly here, goes on.
        if (h.Kind == "walk" && CanFlyByTravel(bot) && !trip.WalksOn(bot->GetMapId()) && bot->IsAlive())
        {
            bool flying = false;
            char const* why = "";
            if (trip.FlyBlocked == 2 || OnFlightLeg(bot))
            {
                flying = true;
                why = "flight_pending";
            }
            else if (trip.FlyBlocked == 3 && trip.FlyBlockedFlights < ROUTED_FLY_BLOCKED_FLIGHTS)
            {
                trip.FlyBlocked = 2;
                trip.FlyBlockedMs = now;
                trip.MountMs = 0;
                flying = true;
                why = "flight_again";
            }
            else if (trip.FlyBlocked <= 1 && checkWalkBlocked("stall", &island, /*stalled*/ true))
            {
                flying = true;
                why = "flight_first";
            }
            if (flying)
            {
                watchdogEvent("recovery").Str("order", why).UInt("fly_blocked", trip.FlyBlocked)
                    .UInt("flights", trip.FlyBlockedFlights).Emit();
                trip.WalkBest = d2;
                trip.WalkBestMs = now;
                return Done(true);
            }
        }
        mgr.CloseHop(trip, host, "failed", "no_progress");
        std::string const stall = Trinity::StringFormat("from {} to {}: walk hop {}/{} '{}' to ({:.0f}, {:.0f}, {:.0f}) made no progress for {} s ({:.0f} yd left, {})",
            where(), target(), trip.HopIndex + 1, k, h.Title, x, y, z, ROUTED_WALK_STALL_MS / IN_MILLISECONDS, prog.Value, prog.Kind);
        // A walk out of an enclosed place the travel data does not know (the Vault of Memory under
        // Dornogal reads as Dornogal to the router): the teleport object a player takes out, once per step.
        GameObject* exit = nullptr;
        WorldLocation landing;
        if (host.FindExitObject(trip.Dest, exit, landing))
        {
            BotEvent("Travel", "executor", "hop_action")
                .Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                    .UInt("edge_id", h.EdgeId).Str("title", h.Title).Str("summary", "exit_object").Str("stall", stall)
                    .Str("object", exit->GetName()).UInt("object_entry", exit->GetEntry())
                    .Real("object_x", exit->GetPositionX()).Real("object_y", exit->GetPositionY()).Real("object_z", exit->GetPositionZ())
                    .UInt("landing_map", landing.GetMapId()).Real("landing_x", landing.GetPositionX())
                    .Real("landing_y", landing.GetPositionY()).Real("landing_z", landing.GetPositionZ()).Emit();
            mgr.CloseTrip(bot, trip, host, "exit_object", stall);
            mgr.ClearTrip(trip, host);
            host.TakeExitObject(exit);
            return Done(true);
        }
        // The bot walked off the place it was stranded at, or a way out is open again: its hunt goes on.
        if (trip.Stranded && !stranded && !island.R.OffIsland())
        {
            mgr.CloseTrip(bot, trip, host, "not_stranded", stall);
            mgr.ClearTrip(trip, host);
            return Done(false);
        }
        // The hop's point is off the bot's navmesh island (the hilltop over Shadowthread Cave): no walk
        // gets there, so the bot leaves the island the way a player does - the Hearthstone when it is ready, the
        // homebind is off the island and no farther from the destination than the bot, else the graveyard / homebind
        // teleport. A stranded bot leaves the same way. An unknown answer stops as before.
        // Once per step (as the exit object): a second off-island stall on the same step stops hop_failed.
        if ((island.R.OffIsland() || stranded) && canRecover)
        {
            host.TookIslandRecovery();
            BotEvent("Travel", "executor", "island_recovery_start").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                .Str("reason", stranded ? "stranded" : "off_island").Str("detail", stranded ? strandedDetail : stall).Emit();
            BotTravelTrip::IslandRecovery& ir = trip.Island;
            ir = BotTravelTrip::IslandRecovery();
            ir.StartMs = now;
            ir.Searched = island.R.Searched;
            ir.Reached = island.R.Reached;
            ir.OutOfNodes = island.R.OutOfNodes;
            ir.Us = island.Us;
            ir.From.WorldRelocate(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetOrientation());
            ir.HopDst.WorldRelocate(bot->GetMapId(), x, y, z, 0.0f);
            ir.Stall = stall;
            char const* skip = "";
            Item* stone = bot->GetItemByEntry(BotIds::HEARTHSTONE_ITEM);
            SpellInfo const* hearth = sSpellMgr->GetSpellInfo(BotIds::HEARTHSTONE_SPELL, DIFFICULTY_NONE);
            if (!stone || !hearth)
                skip = "no_item";
            else if (!bot->GetSpellHistory()->IsReady(hearth, stone->GetEntry()))
                skip = "cooldown";
            // The Hearthstone is not used when the homebind is farther from the trip's destination than the bot is.
            else if (trip.Dest.GetMapId() == bot->GetMapId() && (bot->m_homebind.GetMapId() != bot->GetMapId()
                || bot->m_homebind.GetExactDist2d(trip.Dest) > bot->GetExactDist2d(trip.Dest)))
                skip = "home_farther";
            else if (bot->m_homebind.GetMapId() == bot->GetMapId())
            {
                IslandSearch const home = SearchIsland(bot, bot->m_homebind.GetPositionX(), bot->m_homebind.GetPositionY(),
                    bot->m_homebind.GetPositionZ(), false);
                ir.HomeUs = home.Us;
                if (home.R.Reached)
                    skip = "home_on_island";
            }
            if (!*skip)
            {
                if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                    Dismount(bot);
                // Stand still for the 10 s cast: the hearthstone is cancelled by movement (the trip issues no walk
                // while phase 1 holds, and the step controller waits a cast out).
                bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
                bot->StopMoving();
                SpellCastResult const r = bot->CastSpell(bot, BotIds::HEARTHSTONE_SPELL, CastSpellExtraArgs(TRIGGERED_NONE).SetCastItem(stone));
                ir.CastResult = uint32(r);
                if (r == SPELL_CAST_OK)
                {
                    ir.Method = "hearth";
                    ir.To = bot->m_homebind;
                    ir.Phase = 1;
                    host.ForgetMoveTarget();
                    host.RefreshStepBudget(now);
                    return Done(true);
                }
                skip = "cast_failed";
            }
            host.ForgetMoveTarget();
            return Done(islandTeleport(skip));
        }
        return Done(abandon("hop_failed", stall));
    }

    bool Watchdog()
    {
        // Progress watchdog: a walk the movement cannot make (no path, a z under the floor) is a stuck hop, reported.
        // Its measures are ReadWalkProgress's (`progress` the one in use, `best` its best, `best_d3`/`best_path` both):
        // the 3D distance always, the navmesh path left while the bot is off the hop point's floor - a bot climbing a
        // stair or a ramp under its point makes progress in the path left only. Each keeps its own best
        // (NoteWalkProgress), so the bot stepping onto or off the point's floor neither counts as progress nor resets one.
        // It judges only the time this executor drove the bot. Combat or a cast holds it; when the hold ends,
        // or after a gap in which another layer drove the bot (a retreat, a rest, the step's objective), it restarts
        // from where the bot is then - never from a best distance the bot had before something else moved it.
        WalkProgress const prog = ReadWalkProgress(bot, x, y, z, now, trip.WalkGauge);
        auto watchdogEvent = [&](char const* change)
        {
            BotEvent ev("Travel", "executor", "watchdog");
            ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                .Str("change", change).Real("d2", d2).Real("best", WalkBestInUse(trip.WalkGauge, prog)).UInt("best_age_ms", now - trip.WalkBestMs)
                .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Real("path_left", prog.PathLeft).Str("measure", prog.Kind)
                .Real("progress", prog.Value).Real("best_d3", trip.WalkGauge.BestD3).Real("best_path", trip.WalkGauge.BestPath);
            return ev;
        };
        uint32 const gap = trip.WalkTickMs ? now - trip.WalkTickMs : 0;
        bool const rebase = !held && (trip.WalkHeld || gap > ROUTED_WALK_GAP_MS);
        if (rebase)
            watchdogEvent("rebase").Str("why", trip.WalkHeld ? "hold_ended" : "gap").UInt("gap_ms", gap).Emit();
        trip.WalkTickMs = now;
        trip.WalkHeld = held;
        // A leg that leads away from the hop's point on purpose (BotSteer::Issue::AwayLeg): a nav link's legs to
        // its mouth (the Trade District street's way round to the Stormwind flight master's stair foot, then the climb:
        // 45 s and more without nearing Dungar Longdrink 352), or the polygon-capped prefix of a way that winds away first
        // (out of Jangolode Mine to Jimb "Candles" McHannigan 42498). While such a leg runs, progress is the bot moving
        // ROUTED_WALK_PROGRESS_YD from where it last progressed (a bot standing in place still stalls); an away leg issued,
        // or the first plain leg after one, restarts the watchdog from where the bot is. Both hold for
        // ROUTED_NAV_LINK_WINDOW_MS from the hop's first away leg, so a bot that keeps planning such legs or circles is
        // still stopped.
        bool navLinkRebase = false;
        if (steer.Issued && (steer.AwayLeg || trip.WalkNavLink))
        {
            if (!trip.WalkNavLinkSinceMs)
                trip.WalkNavLinkSinceMs = now;
            bool const inWindow = getMSTimeDiff(trip.WalkNavLinkSinceMs, now) <= ROUTED_NAV_LINK_WINDOW_MS;
            navLinkRebase = inWindow;
            trip.WalkNavLink = steer.AwayLeg && inWindow;
        }
        if (navLinkRebase)
            watchdogEvent("rebase").Str("why", !steer.AwayLeg ? "nav_link_done" : steer.NavLink ? "nav_link_leg" : "away_leg")
                .UInt("gap_ms", gap).Emit();
        // The away leg's progress is 3D: the climb up the link's stair counts.
        float const moved = bot->GetExactDist(trip.WalkAnchorX, trip.WalkAnchorY, trip.WalkAnchorZ);
        bool const restart = !trip.WalkBest || held || rebase || navLinkRebase || (trip.WalkNavLink && moved > ROUTED_WALK_PROGRESS_YD);
        if (restart || (!trip.WalkNavLink && NoteWalkProgress(trip.WalkGauge, prog)))
        {
            if (restart)
                RestartWalkBest(trip.WalkGauge, prog);
            trip.WalkBest = trip.WalkGauge.BestD3;
            trip.WalkBestMs = now;
            trip.WalkAnchorX = bot->GetPositionX();
            trip.WalkAnchorY = bot->GetPositionY();
            trip.WalkAnchorZ = bot->GetPositionZ();
        }
        else if (now - trip.WalkBestMs > ROUTED_WALK_STALL_MS)
        {
            return WalkStalled(prog, watchdogEvent);
        }
        // The watchdog's own state, written when it changes: held by combat/a cast, progressing, or 5 s without progress.
        uint8 const watch = held ? 2 : (now - trip.WalkBestMs > 5000 ? 3 : 1);
        if (watch != trip.EvWatch)
        {
            static char const* const WATCH[] = { "", "progress", "held", "no_progress_5s" };
            watchdogEvent(WATCH[watch]).Emit();
            trip.EvWatch = watch;
        }
        return Done(true);
    }

    bool WalkHop()
    {
        BotRouterHop const& h = *hp;
        if (!(h.Kind == "walk" || h.Kind == "fly"))
            return false;
        using Stage = bool (RoutedTripRun::*)();
        static constexpr Stage stages[] = {
            &RoutedTripRun::WalkMapCheck, &RoutedTripRun::WalkTarget, &RoutedTripRun::WalkHopOpen, &RoutedTripRun::FlyBlockedRepend,
            &RoutedTripRun::LiquidScan, &RoutedTripRun::CrossingFlight, &RoutedTripRun::TryMount, &RoutedTripRun::LaunchBlockedFlight,
            &RoutedTripRun::IssueWalk, &RoutedTripRun::ArrivedCheck, &RoutedTripRun::LogMove, &RoutedTripRun::EarlyBlocked,
            &RoutedTripRun::Watchdog,
        };
        for (Stage const stage : stages)
            if ((this->*stage)())
                return true;
        return true;
    }

    bool EdgeResolve()
    {
        BotRouterHop const& h = *hp;
        // Edge hop: the 748 executor on the router's view of the edge.
        if (!trip.EdgeResolved)
        {
            if (!sBotRouter->GetHop(h.EdgeId, h.Reverse, trip.EdgeHop))
            {
                PlanHop missing;
                missing.EdgeId = h.EdgeId;
                missing.Title = h.Title;
                missing.ContentKey = h.ContentKey;
                missing.Kind = 0;
                return Done(hopFailed(missing, HopFailReason::BotState, "edge " + std::to_string(h.EdgeId) + " is not in the travel edge list"));
            }
            trip.EdgeResolved = true;
            if (trip.EvHopOpen != trip.HopIndex)
            {
                trip.EvHopOpen = trip.HopIndex;
                trip.EvHopOpenMs = now;
                OpenHopSpan(trip, host, h);
                BotEvent("Travel", "executor", "hop_open").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                    .UInt("hops", uint32(trip.Hops.size())).Str("kind", h.Kind).UInt("edge_id", h.EdgeId).Str("title", h.Title)
                    .Real("cost_s", h.CostS).UInt("edge_kind", trip.EdgeHop.Kind).Emit();
            }
            trip.ActionMap = bot->GetMapId();
            trip.ActionDone = false;
            trip.ActionMs = 0;
            trip.PendingMs = 0;
        }
        hop = trip.EdgeHop;
        return false;
    }

    bool EdgeHopDone()
    {
        BotRouterHop const& h = *hp;
        // Done: the map changed, a flight landed (the landing node need not be the edge's dst coordinate; the core clears
        // the path a tick before the flight state, so both must be gone), or the action ran and the bot stands at Dst.
        bool const taxiLanded = hop.Kind == 11 && trip.ActionDone && bot->m_taxi.empty() && !bot->IsInFlight() && !bot->IsBeingTeleported();
        // A same-map teleport lands where its spell puts the bot, which can be tens of yards off the compiled dst: the bot
        // stands still while the action settles, so a jump of more than 30 yd from where it acted is the landing.
        // Every arm measures the bot against its point one way: the 3D distance (Distance3D), or 2D where the edge's
        // dst_z is NULL. A teleport straight up or down a tower is a jump; a bot under or over the Dst is not at it.
        constexpr float HOP_JUMP_YD = 30.0f;
        constexpr float HOP_AT_DST_YD = 25.0f;
        float const dstGap = hop.HasDstZ ? Distance3D(bot, hop.Dst.GetPositionX(), hop.Dst.GetPositionY(), hop.Dst.GetPositionZ())
            : bot->GetExactDist2d(hop.Dst);
        bool const jumped = trip.ActionDone && hop.Kind != 11 && !bot->IsBeingTeleported() && !bot->HasUnitState(UNIT_STATE_CASTING)
            && trip.ActionPos.GetMapId() == bot->GetMapId()
            && Distance3D(bot, trip.ActionPos.GetPositionX(), trip.ActionPos.GetPositionY(), trip.ActionPos.GetPositionZ()) > HOP_JUMP_YD;
        // An areatrigger hop is ported by the client stand-in (BotMgr::ReportAreaTriggers) the moment the walk crosses the
        // trigger's edge, which can land before this executor ever saw the bot inside: standing at a far Dst is the landing.
        bool const areaTriggerHop = hop.Kind == 3 || (hop.Kind == 10 && (hop.RefType == 4 || hop.RefType == BotRouter::AT_SPAWN_REF_TYPE)) || ((hop.Kind == 12 || hop.Kind == 13) && hop.WalkPortal);
        bool const portedOnTheWalk = areaTriggerHop && !trip.ActionDone && !bot->IsBeingTeleported() && hop.HasSrc
            && hop.Dst.GetMapId() == bot->GetMapId() && hop.Src.GetMapId() == hop.Dst.GetMapId() && hop.Src.GetExactDist2d(hop.Dst) > 50.0f
            && dstGap <= HOP_AT_DST_YD;
        // While a taxi runs no arm fires: the final approach passes within 25 yd of Dst and a cross-map path changes the
        // map before it lands, so only taxiLanded may close a flight hop.
        bool const taxiRiding = hop.Kind == 11 && (bot->IsInFlight() || !bot->m_taxi.empty());
        if (!taxiRiding && ((bot->GetMapId() != trip.ActionMap && !bot->IsBeingTeleported()) || taxiLanded || jumped || portedOnTheWalk
            || (trip.ActionDone && !bot->IsBeingTeleported() && !bot->HasUnitState(UNIT_STATE_CASTING)
                && hop.Dst.GetMapId() == bot->GetMapId() && dstGap <= HOP_AT_DST_YD)))
        {
            BotEvent("Travel", "executor", "hop_done").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                .Str("kind", h.Kind).UInt("edge_id", hop.EdgeId).UInt("edge_kind", hop.Kind).UInt("ms", now - trip.EvHopOpenMs)
                .Str("how", taxiLanded ? "landed" : (jumped || portedOnTheWalk ? "jumped" : (bot->GetMapId() != trip.ActionMap ? "map_changed" : "at_dst"))).Emit();
            mgr.CloseHop(trip, host, "done", taxiLanded ? "landed" : (jumped || portedOnTheWalk ? "jumped" : (bot->GetMapId() != trip.ActionMap ? "map_changed" : "at_dst")));
            if (!nextHop())
                return Done(false);
            return Done(true);
        }
        return false;
    }

    bool EdgeActionPending()
    {
        if (trip.ActionDone)
        {
            // Effect 15 portals teleport MiscValue ms after the cast ends, so the grace runs from the last pending tick.
            // No trip tick runs while the bot casts: a gap between two ticks is that cast, not idle time.
            constexpr uint32 ACTION_TICK_GAP_MS = 1000;
            bool const heldBetweenTicks = getMSTimeDiff(trip.ActionTickMs, now) > ACTION_TICK_GAP_MS;
            trip.ActionTickMs = now;
            if (heldBetweenTicks || bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING) || !bot->m_taxi.empty() || bot->IsInFlight())
                trip.PendingMs = now;
            if (now - trip.PendingMs < 8000)
            {
                host.RefreshStepBudget(now);
                return Done(true);
            }
            return Done(hopFailed(hop, HopFailReason::DidNotMove, "the action ran and did not move the bot (still on " + where() + ")"));
        }
        return false;
    }

    bool ExecuteEdgeHop()
    {
        WorldLocation walkTo;
        float walkArriveYd = 0.0f;
        std::string summary;
        HopFailReason reason = HopFailReason::None;
        HopOutcome const outcome = mgr.ExecutePlanHop(bot, hop, walkTo, walkArriveYd, summary, reason);
        if (outcome == HopOutcome::Failed)
        {
            // Combat is the rotation's business, not the hop's: no failure is counted and the hop is tried again.
            if (reason == HopFailReason::Combat)
            {
                host.RefreshStepBudget(now);
                return Done(true);
            }
            return Done(hopFailed(hop, reason, summary));
        }

        if (outcome == HopOutcome::Wait)
        {
            host.RefreshStepBudget(now);
            return Done(true);
        }

        if (outcome == HopOutcome::Walk)
        {
            host.RefreshStepBudget(now);
            // The walk stops at the radius ExecutePlanHop tested (walkArriveYd, a horizontal distance): the bot is never left in a
            // band where ExecutePlanHop still says walk and the mover says arrived, or the reverse.
            host.MoveTo(walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), walkArriveYd, /*allowFly*/ false,
                "quest", nullptr, BotArriveMetric::Horizontal);
            return Done(true);
        }

        trip.ActionDone = true;
        trip.ActionMs = now;
        trip.PendingMs = now;
        trip.ActionTickMs = now;
        trip.ActionPos.WorldRelocate(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0.0f);
        host.ForgetMoveTarget();
        host.RefreshStepBudget(now);
        BotEvent("Travel", "executor", "hop_action").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
            .UInt("edge_id", hop.EdgeId).UInt("edge_kind", hop.Kind).Str("title", hop.Title).Str("summary", summary).Emit();
        return Done(true);
    }

    bool Run()
    {
        using Stage = bool (RoutedTripRun::*)();
        static constexpr Stage stages[] = {
            &RoutedTripRun::IslandRecovery,
            &RoutedTripRun::TripEnded,
            &RoutedTripRun::TeleportSince,
            &RoutedTripRun::SettleWait,
            &RoutedTripRun::SelectHop,
            &RoutedTripRun::WalkHop,
            &RoutedTripRun::EdgeResolve,
            &RoutedTripRun::EdgeHopDone,
            &RoutedTripRun::EdgeActionPending,
            &RoutedTripRun::ExecuteEdgeHop,
        };
        for (Stage const stage : stages)
            if ((this->*stage)())
                return result;
        return result;
    }
};

bool BotTravelMgr::UpdateRoutedTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host)
{
    RoutedTripRun run(*this, bot, trip, host);
    return run.Run();
}
