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

#ifndef TRINITY_BOT_TRAVEL_TRIP_H
#define TRINITY_BOT_TRAVEL_TRIP_H

#include "BotRouter.h"
#include "BotWalkGauge.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <string>
#include <vector>

/// What `BotQuestMgr::MoveToArriving` did: Arrived (within range, no move), Flying (TryFlyTo took it), Walking (a new MovePoint
/// was issued) or Holding (nothing issued: the same target is in flight, or the move is blocked).
enum class BotMoveOutcome : uint8 { Arrived, Flying, Walking, Holding };
/// The distance `MoveToArriving` tests the range with: Reach is `GetDistance` (3D less combat reach), Horizontal the 2D distance.
enum class BotArriveMetric : uint8 { Reach, Horizontal };

/// One planned hop: an edge of `bot_travel_edge`, in the direction used.
struct BotTravelPlanHop
{
    uint32 EdgeId = 0;
    bool Reverse = false;
    uint8 Kind = 0;
    bool HasSrc = false;            // false = instant travel from wherever the bot stands
    bool HasSrcZ = true;            // false = src_z was NULL (the source's floor is unknown: compare in 2D)
    bool HasDstZ = true;            // false = dst_z was NULL (compare in 2D)
    WorldLocation Src;
    WorldLocation Dst;
    uint8 RefType = 0;
    uint32 RefId = 0;
    uint64 SpawnId = 0;             // the one spawn of RefId the hop uses (0: the spawn nearest Src)
    uint32 SpellId = 0;
    float Seconds = 0.0f;           // priced cost of this hop (incl. the walk to its source)
    std::string Title;
    std::string ContentKey;         // bot_travel_edge.content_key (empty for a synthetic edge)
    std::string SrcLine;            // bot_travel_edge.src_line, named by a hop_failed stop
    uint32 TaxiSrcNode = 0;         // kind 11, already swapped for a reverse hop
    uint32 TaxiDstNode = 0;
    uint32 GossipMenuId = 0;        // kind 4
    uint32 GossipOptionId = 0;
    bool HasGossip = false;
    bool WalkPortal = false;        // kind 12/13 with walk_mode 'PORTAL': a walk-on areatrigger
    bool MapCrossing = false;       // kind 12/13 between two maps with a bot_travel_map_crossing row: a map transfer at Src
    bool InCombat = false;          // the caller found the bot's combat elsewhere (`BotHealerReach::UseLinkInCombat`)
};

/// One bot's routed trip: BotRouter's plan, run hop by hop by BotTravelMgr. It lives in the bot's questing
/// state (`BotQuestMgr::State::Trip`), never in the BotTravelMgr singleton, and is touched only on the bot's own update
/// thread.
struct BotTravelTrip
{
    // The movement the controller promised the bot for the current step: while a trip is active it owns the movement
    // and the step's own action must not run (a flight cannot be interrupted). `Mode` is a `BotTravelMode` (0 = none).
    uint8 Mode = 0;
    uint32 StartedMs = 0;                   // the hold's clock: the trip's start, then each finished hop
    bool ActionDone = false;                // the edge hop's action ran
    // True while the trip was started to reach the *route's* map (a cross-map guide) rather than the current step's
    // destination: such a trip ends the trip, not the step, so it does not advance the cursor.
    bool ForRoute = false;
    // The edge hop being executed: the map it started on and when its action ran.
    uint32 ActionMap = 0;
    uint32 ActionMs = 0;
    // Last tick the hop's action was still pending (casting, teleporting, in flight); the hop wait's grace runs from it.
    uint32 PendingMs = 0;
    uint32 ActionTickMs = 0;                // the last tick the hop wait ran
    std::vector<BotRouterHop> Hops;
    uint32 HopIndex = 0;
    uint32 TripNo = 0;                      // this bot's trip counter (never cleared)
    uint32 TripStartMs = 0;
    uint32 Replans = 0;
    uint32 SameReplans = 0;                 // consecutive replans that gave the route the trip already had, from the same place
    WorldLocation ReplanAt;                 // where the last replan ran (read only after one: Replans > 0)
    std::vector<uint32> FailedEdges;        // the edges that failed in this trip (the second one abandons it)
    uint32 FromMap = 0;
    WorldLocation Dest;                     // what a replan aims at
    uint32 DestUiMap = 0;
    std::string TravelCfg;
    bool NoTravel = false;
    /// NoTravel speaks of the walk to a point on the destination's map: the legs on another map are flown as any other.
    bool WalksOn(uint32 mapId) const { return NoTravel && Dest.GetMapId() == mapId; }
    bool Stall = false;                     // the trip handles a step walk that made no progress
    bool Stranded = false;                  // the trip takes a stranded bot away from its hunt; the hunt waits for its end
    bool EdgeResolved = false;              // EdgeHop holds the current edge hop
    WorldLocation ActionPos;                // where the bot stood when the edge hop's action ran
    float WalkBest = 0.0f;                  // a walk hop's best 3D distance to its Dst so far (WalkGauge.BestD3; 0 = not measured)
    BotWalkGauge WalkGauge;                 // its path-left cache and its bests (NoteWalkProgress)
    uint32 WalkBestMs = 0;                  // when it last improved by ROUTED_WALK_PROGRESS_YD
    uint32 WalkTickMs = 0;                  // the walk executor's last tick (a gap = another layer had the bot)
    bool WalkHeld = false;                  // combat or a cast held the watchdog on the last tick
    bool WalkNavLink = false;               // the last issued leg led away from the Dst on purpose (BotSteer::Issue::AwayLeg)
    float WalkAnchorX = 0.0f, WalkAnchorY = 0.0f, WalkAnchorZ = 0.0f;   // where the bot stood when the watchdog last saw progress
    uint32 WalkNavLinkSinceMs = 0;          // the hop's first away leg (ROUTED_NAV_LINK_WINDOW_MS runs from it)
    uint32 MountMs = 0;                     // the walk executor's last mount attempt (TryStartMount)
    bool MountIndoors = false;              // the bot was indoors unmounted since its last mount attempt
    // A z-less walk hop's floor, chosen by the navmesh (FindMeshFloor) and kept for the rest of the hop.
    uint32 WalkZHop = UINT32_MAX;           // the hop index WalkZ belongs to (UINT32_MAX = no floor chosen)
    float WalkZ = 0.0f;
    uint32 WalkZTryMs = 0;                  // the hop's last FindMeshFloor attempt
    uint32 WalkZTries = 0;                  // the hop's FindMeshFloor attempts (capped at ROUTED_WALK_MESH_Z_TRIES)
    char const* WalkZSource = "mesh";      // the rule that chose WalkZ: mesh (a normal path from the bot), mesh_wide or mesh_route
    // A z-less hop's floor chosen at its open without a path from the bot (FindFarFloor), aimed at until WalkZ is chosen.
    uint32 FarZHop = UINT32_MAX;            // the hop index FarZ belongs to (UINT32_MAX = no floor chosen)
    float FarZ = 0.0f;
    char const* FarZSource = "mesh_floor";  // the rule that chose FarZ: mesh_floor or mesh_route
    // The floor read near the bot's own height while neither rule chose one. Kept between reads: read each tick it changes
    // with the bot's height, and each change turns the steering to another leg.
    uint32 NearZHop = UINT32_MAX;           // the hop index NearZ belongs to (UINT32_MAX = not read)
    float NearZ = 0.0f;
    float NearZAtYd = 0.0f;                 // the horizontal distance to the point at that read
    char const* NearZSource = "vmap";       // what NearZ is: vmap, grid or bot
    // The walk hop's blocked-walk flight. 0 not checked, 1 checked (the walk can reach the point, or the answer
    // was unknown), 2 the walk is blocked and the flight is pending (mount, then launch), 3 launched, 4 refused. Reset
    // at every hop's open; checked at most once per hop.
    uint8 FlyBlocked = 0;
    std::string FlyBlockedWhy;              // the verdict (island test, the signal that ran it)
    uint32 FlyBlockedMs = 0;                // when the flight became pending
    uint32 FlyBlockedFlights = 0;           // blocked-walk flights launched on this hop (capped at ROUTED_FLY_BLOCKED_FLIGHTS)
    bool FlyBlockedOffIsland = false;       // the pending flight's verdict was the island test's: no walk reaches the point
    // The walk hop's harmful-liquid scan (BotHazard::FindLiquidCrossing): once at the hop's open and once more
    // within ROUTED_LIQUID_NEAR_YD of its point. A crossing makes the flight pending (FlyBlocked 2) to FlyTo: the first dry
    // point past the liquid (FlyToSet), or the hop's point when the path ends in the liquid.
    bool LiquidScanned = false;
    bool LiquidScannedNear = false;
    uint32 LiquidFlights = 0;               // crossings flown on this hop (capped at ROUTED_LIQUID_FLIGHTS)
    bool FlyToSet = false;
    float FlyToX = 0.0f, FlyToY = 0.0f, FlyToZ = 0.0f;
    // Whether the click object the approach chose is off the bot's navmesh island (PointOffIsland), and when it was asked.
    ObjectGuid ClickPick;
    uint32 ClickPickMs = 0;
    bool ClickPickOffIsland = false;
    BotTravelPlanHop EdgeHop;
    // A walk hop stalled on a navmesh island the hop's destination is not on; the recovery in flight. Phase 0
    // none, 1 the Hearthstone cast (the trip holds the bot still until it lands), 2 a graveyard/homebind teleport settling.
    struct IslandRecovery
    {
        uint8 Phase = 0;
        uint32 StartMs = 0;                 // the phase's start
        uint32 CastEndMs = 0;               // phase 1: the first tick the cast was over and nothing had landed
        int32 Searched = 0;                 // the island test: search nodes, reached, out_of_nodes, its cost
        bool Reached = false;
        bool OutOfNodes = false;
        uint32 Us = 0;
        uint32 HomeUs = 0;                  // the homebind test's cost (0 = not run)
        char const* Method = "none";        // hearth | graveyard | homebind | none
        char const* HearthSkip = "";        // why the Hearthstone was not the way: no_item | cooldown | home_on_island | cast_failed
        uint32 CastResult = 0;              // the Hearthstone cast's SpellCastResult (SPELL_CAST_OK when it started)
        WorldLocation From;                 // where the bot stood at the stall
        WorldLocation To;                   // the homebind (hearth) or the teleport's spot
        WorldLocation HopDst;               // the stalled hop's point
        std::string Stall;                  // the stall text the trip would have closed with
    } Island;
    // What the event log last wrote for this trip - the trip_open (closed by CloseTrip), its hop and the walk
    // watchdog state; the trip and hop span rows open for it (0 = none).
    uint64 EvGuid = 0;
    bool EvTripOpen = false;
    uint32 EvHopOpen = UINT32_MAX;
    uint32 EvHopOpenMs = 0;
    uint8 EvWatch = 0;                      // 0 none, 1 progress, 2 held (combat/cast), 3 no progress for 5 s
    uint64 EvTripId = 0;
    uint64 EvHopId = 0;
};

#endif // TRINITY_BOT_TRAVEL_TRIP_H
