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

#ifndef TRINITYCORE_BOT_TRAVEL_MGR_H
#define TRINITYCORE_BOT_TRAVEL_MGR_H

#include <source_location>
#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "Position.h"
#include <G3D/Vector3.h>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Creature;
class Map;
class PhaseShift;
class GameObject;
class Player;
class Unit;
class WorldObject;
enum SpellCastResult : int32;
struct BotRouterHop;
struct BotRouterResult;
struct BotSpanTotals;
struct BotTravelTrip;
class BotTravelHost;
namespace BotSteer { struct Issue; }

/// What `BotTravelTrip::Mode` runs: nothing, or a BotRouter trip run hop by hop by the bot.
enum class BotTravelMode : uint8
{
    None = 0,
    Routed,
};

/// What `BotQuestMgr::MoveToArriving` did: Arrived (within range, no move), Flying (TryFlyTo took it), Walking (a new MovePoint
/// was issued) or Holding (nothing issued: the same target is in flight, or the move is blocked).
enum class BotMoveOutcome : uint8 { Arrived, Flying, Walking, Holding };
/// The distance `MoveToArriving` tests the range with: Reach is `GetDistance` (3D less combat reach), Horizontal the 2D distance.
enum class BotArriveMetric : uint8 { Reach, Horizontal };

/// The walk watchdog's rule, shared by the routed walk hop (BotTravelMgr::UpdateRoutedTrip) and the step's trip-less walk
/// (BotQuestMgr::MoveToArriving): a walk none of whose progress measures (BotTravelMgr::ReadWalkProgress: the
/// 3D distance always, the navmesh path left while the bot is off the target's floor) drops by ROUTED_WALK_PROGRESS_YD
/// below its own best within ROUTED_WALK_STALL_MS (out of combat) is stuck (BotTravelMgr::NoteWalkProgress); a tick
/// ROUTED_WALK_GAP_MS after the previous one means another layer drove the bot meanwhile and the watchdog restarts from
/// where the bot is. A leg that leads away from the target on purpose (BotSteer::Issue::AwayLeg: a nav link's
/// mouth, the polygon-capped prefix of the way out of a mine) counts the bot moving as progress, for
/// ROUTED_NAV_LINK_WINDOW_MS from the walk's first such leg. The path left is read at most every
/// ROUTED_WALK_PATH_LEFT_MS per walk, and at most every ROUTED_WALK_PATH_RETARGET_MS when the target moved.
namespace BotRoutedWalk
{
    constexpr float ROUTED_WALK_PROGRESS_YD = 3.0f;
    constexpr uint32 ROUTED_WALK_STALL_MS = 45000;
    constexpr uint32 ROUTED_SAME_REPLANS = 3;           // replans in a row with the same route from the same place that fail a trip
    constexpr float ROUTED_SAME_REPLAN_YD = 10.0f;      // the same place
    constexpr uint32 ROUTED_WALK_GAP_MS = 3000;
    constexpr uint32 ROUTED_WALK_PATH_LEFT_MS = 3000;
    constexpr uint32 ROUTED_WALK_PATH_RETARGET_MS = 1000;
    // Within one walk, the away-leg rule (progress = moving, an away leg restarts the watchdog) holds this long
    // from the walk's first away leg; past it, the distance rule and ROUTED_WALK_STALL_MS stop a bot that keeps planning
    // such legs or circles wider than ROUTED_WALK_PROGRESS_YD.
    constexpr uint32 ROUTED_NAV_LINK_WINDOW_MS = 120000;
}

/// A walk watchdog's reading cache and bests (BotTravelMgr::ReadWalkProgress, NoteWalkProgress): the navmesh path left to
/// the target it was read for and when; the lowest 3D distance and the lowest path left at the watchdog's progress ticks
/// (BestD3 0 = not measured, BestPath -1 = no path reading yet).
struct BotWalkGauge
{
    bool HasPath = false;
    float X = 0.0f, Y = 0.0f, Z = 0.0f;
    float PathLeft = -1.0f;
    uint32 PathMs = 0;
    float BestD3 = 0.0f;
    float BestPath = -1.0f;
};

/// X/Y/Z: the target the caller asked for (the same-target key); EndX/EndY/EndZ: where the leg is flown to - the
/// target, or the outdoor end of the walk into the building the target is inside.
/// RetryMs: how long a refusal of this target holds before the leg is planned again (a short leg flown
/// over hostiles is planned again a second later - the bot is walking on and the refusal can be its spot's).
/// LandedAtEnd - the leg's spline ended at its planned end (within FLIGHT_CUT_SHORT_YD, 3D); a dismount in the
/// air (EndFlightLeg) leaves it false.
struct BotTravelFlightLeg { float X = 0, Y = 0, Z = 0; bool Done = false; bool Refused = false; uint32 AtMs = 0; float EndX = 0, EndY = 0, EndZ = 0;
    uint32 RetryMs = 30000; bool LandedAtEnd = false;
    /// The leg waits for a walk to the point its climb is clear from (TryFlyTo's launch point, LaunchWalk).
    bool Launch = false;
    float LaunchX = 0, LaunchY = 0, LaunchZ = 0;
    uint32 GateNoneMs = 0;      // when the last FindFlightGate search for this target found none, or its walk failed, 0 never
    /// The leg's end is the open-sky point beside the step's NPC inside a threat's reach (TryFlyTo `end: interact_npc`).
    bool InteractLanding = false; };
/// The creatures a trip's step interacts with (the nearest of them to the trip's target is the one landed beside): the leg lands within \a RangeYd of it (BotQuestMgr::BOT_INTERACT_RANGE
/// measured as Unit::GetDistance does, both combat reaches subtracted).
struct BotFlightInteract { std::vector<uint32> Entries; float RangeYd = 0.0f; };
/// The last HostilesOnWalkLine verdict for a short leg, per bot, reused for SHORT_LEG_CHECK_MS on the same
/// target (TryFlyTo is asked every tick while the bot walks a short leg mounted).
struct BotTravelShortLegCheck { float X = 0, Y = 0; uint32 AtMs = 0; uint32 Hostiles = 0; std::string Who; };

/// One bot's travel bookkeeping (`_flightByBot`, `_shortLegByBot`, `_mountSpellByBot`, `_nextMountCheckMs`). Owned by the bot's
/// `BotAI` (`BotAI::TravelState`, reached through `BotTravelMgr::StateFor`) and touched only by the
/// map-update thread that ticks the bot, so it needs no lock. It dies with the `BotAI` (logout), and
/// `BotTravelMgr::StopBot` resets it for a bot stopped while still in the world.
struct BotTravelState
{
    using FlightLeg = BotTravelFlightLeg;
    using ShortLegCheck = BotTravelShortLegCheck;

    /// The bot's flight leg (none until TryFlyTo first plans one).
    Optional<FlightLeg> Flight;
    /// The last short-leg hostiles verdict.
    ShortLegCheck ShortLeg;
    /// The summon spell the bot can use here (`0` = no mount resolvable in this area yet) and when
    /// the next check may run; the AI tick fills both (`EnsureMountAbility`).
    uint32 MountSpell = 0;
    uint32 NextMountCheckMs = 0;

    /// Forget everything (what `BotTravelMgr::StopBot` did to the per-bot maps).
    void Reset() { *this = BotTravelState{}; }
};

/// The executor of BotRouter's trips (docs/librover-port.md): runs a routed trip hop by hop (StartTrip, UpdateTrip,
/// CloseTrip, ClearTrip on the bot's own BotTravelTrip), each edge hop on the core's own handlers (ExecutePlanHop) - a
/// portal's `GameObject::Use`, a spellclick, a gossip option, a flight master's taxi, an areatrigger walk-in, a spell or
/// an item's on-use - and owns the bot's mount and flight (the mount on a walk hop, the straight-line flight of a fly
/// hop). What a trip goes through is BotRouter's decision, never this class's. The trip itself lives in the bot's
/// questing state and is touched only on the bot's own update thread; the guide side it needs (the mover, the step
/// budget, the stop, the accounting spans) is reached through the BotTravelHost the caller passes in.
class TC_GAME_API BotTravelMgr
{
public:
    static BotTravelMgr* instance();

    BotTravelMgr(BotTravelMgr const&) = delete;
    BotTravelMgr(BotTravelMgr&&) = delete;
    BotTravelMgr& operator=(BotTravelMgr const&) = delete;
    BotTravelMgr& operator=(BotTravelMgr&&) = delete;

    /// Log the executor's parameters and warn once per renamed Travel key still present in the config (called once
    /// from BotMgr::Initialize).
    void Load();

    bool IsLoaded() const { return _loaded; }

    /// Whether the island test may load the grid of a neighbouring navmesh tile it found unloaded and search
    /// again (on by default; `.bots islandreload off` is the GM staging switch that shows the `unloaded_edge` verdict).
    static bool IslandReloadEnabled();
    static void SetIslandReloadEnabled(bool enabled);

    /// The `Bot.Travel.Executor.Enabled` gate: with it 0 no trip is started.
    bool TravelEnabled() const;

    // ---- The routed trip -------------------------------------------------------------------
    /// Start a routed trip on plan \a r (\a site cross|same|map) to \a dest: any open trip is closed `superseded` and
    /// cleared first; writes the Travel.executor.trip_open event and the trip row.
    void StartTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host, char const* site, WorldLocation const& dest,
        uint32 destUiMap, std::string const& travelCfg, bool noTravel, BotRouterResult const& r, bool forRoute);
    /// Start a routed trip from where the bot stands to \a dest for a trip-less step walk that made no progress
    /// (site `stall`): the plan is \a r, or one walk hop to \a dest when the router has none, and the first walk hop's watchdog
    /// starts already expired - on its first tick UpdateRoutedTrip's stall handling (island search, exit object, island
    /// recovery, hop_failed) runs, not 45 s later.
    void StartStallTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host, WorldLocation const& dest, uint32 destUiMap,
        std::string const& travelCfg, bool noTravel, BotRouterResult const& r);
    /// Advance the trip one tick (the hold bound, then the routed executor). True when it acted and the caller must
    /// not run the step's own action this tick.
    bool UpdateTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host);
    /// The open trip's Travel.executor.trip_close (once; \a bot may be null), its open hop and its trip row.
    void CloseTrip(Player const* bot, BotTravelTrip& trip, BotTravelHost& host, char const* outcome, std::string_view detail);
    /// The open hop row, closed with \a outcome / \a how (no-op when none).
    void CloseHop(BotTravelTrip& trip, BotTravelHost& host, char const* outcome, std::string_view how);
    /// Drop the trip: an open one is closed `cleared` first (a goal change, a halt, a step that moved on).
    void ClearTrip(BotTravelTrip& trip, BotTravelHost& host);


    /// Board the flight from \a sourceNode to \a destNode: resolve the core's own
    /// taxi route for the bot, record the nodes it flies (the bot's taximask,
    /// which is what the flight master's menu would have taught it) and start
    /// the flight. Returns false - with \a summary as the reason - when there is
    /// no route, the bot cannot pay, or the core refused the flight.
    bool BoardTaxi(Player* bot, uint32 sourceNode, uint32 destNode, std::string& summary);


    /// Horizontal (2D) distance from \a obj to \a pos. The portal walk and its use
    /// range are measured this way on purpose: a gameobject's world row can sit
    /// above the ground the bot walks on (a portal on a platform - observed live as
    /// a bot stuck 4 yd "away" from a mole machine whose row is 4 yd higher than the
    /// terrain), and walking to a portal is a horizontal act.
    static float HorizontalDistance(WorldObject const* obj, Position const& pos);

    /// True when \a bot stands on the floor of (x, y, z): its z is within ARRIVE_FLOOR_YD of z, or of the
    /// floor the map finds below z (a target z floating above open ground resolves to that ground). A bot on a deck
    /// above a target in the hold, or below a target on a bridge, is not on its floor. A flying, swimming,
    /// swimming, transported or vehicle-seated bot, and a target whose floor is unknown, count as on it. a bot in
    /// the air (InAir) is on no floor: a step point is arrived at on the ground.
    static bool OnTargetFloor(Unit const* bot, float x, float y, float z);
    /// OnTargetFloor's height test for a point (a path's end) at height \a pz instead of a bot: within FLOOR_YD of
    /// z, or of the floor the map finds below z (probed from just above z, so a point on a floor is that floor). True when
    /// that floor is unknown.
    static bool PointOnTargetFloor(Map* map, PhaseShift const& phaseShift, float pz, float x, float y, float z);
    /// The one arrival test of a bot at a point: within \a radiusYd horizontally and on the point's floor
    /// (OnTargetFloor, never in the air) - MoveToArriving's Horizontal metric. A row above the ground (a portal on a
    /// platform, an areatrigger's centre) is judged by the floor under it (OnTargetFloor's floor below z); \a knownZ false
    /// (a NULL src_z/dst_z) judges the horizontal distance alone, still on the ground.
    static bool InReach(Unit const* bot, float x, float y, float z, float radiusYd, bool knownZ = true);
    static bool InReach(Unit const* bot, Position const& at, float radiusYd, bool knownZ = true)
    {
        return InReach(bot, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(), radiusYd, knownZ);
    }
    /// The floor a walk to (x, y, z) arrives on: of the surfaces at (x, y) that carry a navmesh polygon, the one
    /// nearest z; z itself when none does. A point resolved to a floor no walker stands on (the terrain under the Stormwind
    /// flight master tower's top) arrives on the floor the walk reaches there (the top); a cave under the point or a deck
    /// over it is farther from z than the point's own floor.
    static float WalkFloorZ(Player* bot, float x, float y, float z);
    /// The height two floors of a building differ by at least: OnTargetFloor's tolerance, and the height within which two
    /// target points are the same target (SameTarget).
    static constexpr float FLOOR_YD = 3.0f;

    /// The bot's distance to a target point, the one reading every layer that judges how far the bot is from where it
    /// goes takes (the walk watchdogs, BotSteer's same-target and gain tests): D2 the horizontal distance
    /// (HorizontalDistance's measure), Dz the bot's height over the point, D3 the straight-line distance, SameFloor
    /// OnTargetFloor's answer, InAir InAir's.
    struct TargetMeasure
    {
        float D2 = 0.0f;
        float Dz = 0.0f;
        float D3 = 0.0f;
        bool SameFloor = true;
        bool InAir = false;
    };
    static TargetMeasure Measure(Unit const* bot, float x, float y, float z);
    /// Measure's D3 alone (the straight-line distance from the bot to the point), without its floor and air reads: the
    /// bot side of BotSteer's gain tests.
    static float Distance3D(Unit const* bot, float x, float y, float z);
    /// The navmesh walk left from \a bot to (x, y, z): the length of PathGenerator's path plus the straight gap from its
    /// last point to the point (a path cut at a seam or at the polygon cap). Negative when no path starts at the bot
    /// (no polygon under it, a shortcut line).
    static float PathLeft(Unit const* bot, float x, float y, float z);
    /// Two target points are one target: within \a sameYd horizontally and FLOOR_YD in height (the same x, y on another
    /// floor is another target).
    static bool SameTarget(float ax, float ay, float az, float bx, float by, float bz, float sameYd);
    /// A walk's progress measure, the value the walk watchdogs keep a best of. On the target's floor, or in the air, it is
    /// the 3D distance (`d3`); off the target's floor it is the navmesh path left (`path`: a stair, a ramp or a tower's
    /// spiral under its target brings the bot no nearer in 2D and can bring it no nearer in 3D on a switchback), read at
    /// most every ROUTED_WALK_PATH_LEFT_MS into \a gauge, else the 3D distance when no path starts (`d3_nopath`).
    struct WalkProgress
    {
        TargetMeasure M;
        float Value = 0.0f;
        float PathLeft = -1.0f;     // the path left the value was taken from, -1 when the value is not a path
        char const* Kind = "d3";
    };
    static WalkProgress ReadWalkProgress(Unit const* bot, float x, float y, float z, uint32 now, BotWalkGauge& gauge);
    /// The walk watchdog's bests restart from this reading: the 3D distance, and the path left when the reading has one.
    static void RestartWalkBest(BotWalkGauge& gauge, WalkProgress const& p);
    /// The walk watchdog's progress test: the 3D distance dropped ROUTED_WALK_PROGRESS_YD below its best, or the path left
    /// (while the reading has one) below its own. A switch between the two measures (the bot stepping onto or off the
    /// target's floor) is no progress by itself, and a bot circling across the floor band lowers neither best. On progress
    /// each best takes the reading's value when lower; the first path reading after none is that best's start.
    static bool NoteWalkProgress(BotWalkGauge& gauge, WalkProgress const& p);
    /// The best of the measure the reading is in (the rows' `best`): the path best for a path reading, else the 3D one.
    static float WalkBestInUse(BotWalkGauge const& gauge, WalkProgress const& p);
    /// \a bot is in the air - flying (an air leg sets MOVEMENTFLAG_FLYING), on a taxi flight, or falling. A
    /// transported or vehicle-seated bot is not.
    static bool InAir(Unit const* bot);

    // ---- The router executor ---------------------------------------------------------
    /// One planned hop: an edge of `bot_travel_edge`, in the direction used.
    struct PlanHop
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

    /// The executable shape of an edge (HopExecutable's one input).
    struct HopShape
    {
        uint8 Kind = 0;
        uint8 RefType = 0;
        bool HasSrc = false;
        uint32 SpellId = 0;
        bool HasTaxiNodes = false;
        bool HasGossip = false;
        bool WalkPortal = false;
        bool MapCrossing = false;
    };

    /// What ExecutePlanHop did. Wait: the action is under way (a self-bot's client shows the gossip menu before its
    /// option is selected); call again on a later update, without moving the bot.
    enum class HopOutcome : uint8 { Executed, Walk, Failed, Wait };

    /// Why a hop failed. A deterministic reason bans the edge globally
    /// by content key (bot_travel_edge_defect); a bot-state reason only backs the bot off the edge for a while.
    enum class HopFailReason : uint8
    {
        None = 0,
        // bot state: retried later, never banned
        BotState,               // not in world / dead / wrong map / anything without its own name
        Moving,                 // SPELL_FAILED_MOVING
        InProgress,             // SPELL_FAILED_SPELL_IN_PROGRESS, a cast or a flight already running
        Combat,
        Dead,
        MountedOrVehicle,
        TaxiNodeUnknown,
        CannotEnter,            // Map::PlayerCannotEnter (level / instance requirement the bot may meet later)
        Cooldown,               // the spell or item is not ready yet
        CastResult,             // any cast result not classified (SPELL_FAILED_STUNNED = 129 included)
        DidNotMove,             // the action ran, the bot stayed
        // deterministic: banned
        NoSpawnedObject,
        NoClickSpell,
        SpellclickRefused,
        ConditionRefused,       // SPELL_FAILED_PREVENTED_BY_MECHANIC from a failed spell condition row
        SpellUnavailable,       // SPELL_FAILED_SPELL_UNAVAILABLE
        NoSpellOnObject,
        NoGossipOption,
        AreaTriggerNoTeleport,
        TransportNeverArrives,  // reserved: kinds 5-7 have no executor here
    };
    static bool IsDeterministic(HopFailReason r) { return r >= HopFailReason::NoSpawnedObject; }
    /// The defect table's ENUM value (deterministic) or a log word (bot state).
    static char const* HopFailReasonName(HopFailReason r);
    /// Classify a refused cast of \a spellId for \a bot.
    static HopFailReason ClassifyCastResult(Player* bot, uint32 spellId, SpellCastResult result);
    /// The router's own predicate (which kinds BotRouter::LoadTables loads): every kind ExecutePlanHop runs.
    static bool RouterHopExecutable(HopShape const& shape);
    /// \a node is a valid TaxiNodes id inside the bot's taximask and known to the bot (node <= 0: no).
    static bool KnowsTaxiNode(Player* bot, int32 node);
    /// A bot-state failure for \a bot (per-bot backoff): the edge is skipped by that bot's plans for a while.
    void BackOffPlanHop(Player* bot, uint32 edgeId);
    /// The edges \a bot is backed off from now (BotRouter::Plan skips them).
    std::unordered_set<uint32> BackedOffHops(Player* bot) const;
    /// A live object of a hop's entry the search round the bot found.
    struct HopObject
    {
        uint64 SpawnId = 0;
        float SrcYd = 0.0f;             // from the hop's source
    };
    /// The index of the object of \a found the hop uses, `found.size()` for none: the spawn \a spawnId, or with 0 the one nearest the
    /// source. The search reaches \a rangeYd round the bot, which is \a botYd from the source: unless the bot is \a atSource, the
    /// nearest found counts only when an object nearer the source would have been found too.
    static std::size_t PickHopObject(std::vector<HopObject> const& found, uint64 spawnId, float botYd, float rangeYd, bool atSource);
    /// The live gameobject of \a hop (`PickHopObject`), null for none.
    GameObject* FindHopGameObject(Player* bot, PlanHop const& hop) const;
    /// Use the portal of \a hop on the bot's map (`FindHopGameObject`): in range, run the same `GameObject::Use` a client's right-click
    /// runs. False with the classified \a reason and \a summary otherwise.
    bool UsePortal(Player* bot, PlanHop const& hop, std::string& summary, HopFailReason& reason);
    /// Execute one hop. Walk: \a walkTo is where the bot must go first and \a walkArriveYd the horizontal radius the walk test used
    /// (the bot has arrived when HorizontalDistance <= it). Failed: \a reason says why, \a summary the detail.
    HopOutcome ExecutePlanHop(Player* bot, PlanHop const& hop, WorldLocation& walkTo, float& walkArriveYd, std::string& summary, HopFailReason& reason);


    /// Give the bot the riding and the ground mount a level-10 character has in
    /// retail (the client teaches Apprentice Riding at 10, and every account owns
    /// a ground mount). Bots have no trainer and no mount journal, so the
    /// framework grants both - the same "the bot has what the client would have
    /// given it" model as the granted off-hand flags. Idempotent and
    /// cheap; called from the bot AI tick.
    void EnsureMountAbility(Player* bot);

    /// Dismounts the way a player's cancel does: removes the SPELL_AURA_MOUNTED aura (display, speed
    /// aura and flight capability go with it); without an aura falls back to Unit::Dismount().
    static void Dismount(Player* bot, std::source_location const site = std::source_location::current());
    /// Mark the bot's TryFlyTo leg over (a dismount in the air ended it).
    void EndFlightLeg(Player* bot);
    /// The target (\a x, \a y) of the bot's launched TryFlyTo leg - not Done, not Refused, with a target; false
    /// when it has none.
    bool LaunchedFlightTarget(Player const* bot, float& x, float& y);
    /// The bot's last TryFlyTo leg to the target (\a x, \a y) is over and came down at its planned end (LandedAtEnd: the
    /// target, or the open-sky point a covered target is walked from) and the bot stands there: flown again it lands at
    /// the same place, so the walk goes on from here.
    bool LandedAtFlightEnd(Player const* bot, float x, float y);
    /// The bot's last leg to (x, y) came down at its planned end, wherever the bot has walked since: the rest of the way is
    /// walked, and a flight from another launch place lands there again.
    bool FlewToFlightEnd(Player const* bot, float x, float y);
    /// The bot is in the air on a flight leg TryFlyTo launched (mounted, flying, its spline running): a fight or a cast
    /// waits for the landing rather than dismounting it out of the sky.
    static bool OnFlightLeg(Player const* bot);
    /// End the bot's launched TryFlyTo leg because its target is no longer wanted (\a why: a guide-cursor change
    /// - stage, rewind, advance, ... - or death). The leg is Done (LandedAtEnd false), so TryFlyTo plans the next target
    /// fresh from where the bot is instead of waiting for the old leg to land. A fly spline still running (MOVEMENTFLAG_
    /// FLYING, not a taxi) stops where the bot is and FLYING is cleared: a walk from there falls to the floor first
    /// (BotSteer's hover rule), a flight is launched from the air. Writes Travel.flight.leg result=cancelled. False when the
    /// bot had no launched leg.
    bool CancelFlightLeg(Player* bot, char const* why);

    /// Summon the bot's mount for a walk or fly hop of \a hopYd yards, when the bot may ride here (level, outdoors,
    /// the area's ground-mount flag) and the ride with its mount-up beats the walk. Only the mount spell is cast - the
    /// speed comes from the mount's capability aura, so nothing is faked. True (with \a summary) when the bot is
    /// riding afterwards; false with \a summary empty when mounting does not apply, or naming why the cast failed.
    /// A refusal because the bot is indoors names it in \a summary and sets \a indoors, so a caller can retry
    /// the moment the bot is outdoors instead of on its timer.
    /// \a walkBlocked summons the mount whatever the ride-vs-walk price (the walk cannot reach the point; the
    /// mount is the way to fly there).
    bool TryStartMount(Player* bot, float hopYd, std::string& summary, bool* indoors = nullptr, bool walkBlocked = false);
    /// Does the bot's mount resolve to a flying capability where it stands (the capability recomputed once when
    /// it does not)? False when the bot is not mounted.
    bool MountFlies(Player* bot) const;


    /// Fly a mounted bot to (x,y,z) on a straight climb/cruise/descend spline when
    /// the mount has a flying capability here and the line is clear. True = the bot is in
    /// the air leg (caller must not issue a ground move); false = ground travel.
    /// \a walkBlocked (the routed walk hop's verdict that the walk cannot reach the point, e.g. the point is off
    /// the bot's navmesh island) flies the leg whatever Bot.Travel.Flight.MinDistance and the air-vs-ride price say; every
    /// PlanFlightLine check (indoors, roof, line of sight, no-fly area) and the combat rule still hold. The launched and
    /// refused Travel.flight.leg rows carry reason=walk_blocked and the verdict.
    /// \a interact (a talk, accept or turn-in step's NPC): when the end point lies inside the reach of a threat above the level
    /// delta, the leg lands at an open-sky navmesh point within the interaction range of that NPC, the farthest from the threat
    /// (LandNearNpc), instead of at the nearest clear point the target is walked in from.
    bool TryFlyTo(Player* bot, float x, float y, float z, char const* walkBlocked = nullptr, BotFlightInteract const* interact = nullptr);
    /// Fly a mounted bot along \a points in one smooth spline (a course of rings).
    void FlyCourse(Player* bot, std::vector<G3D::Vector3> const& points);
    /// The walk that comes before the bot's leg to (x, y): the place it stands in has a roof, and the leg is flown from the
    /// open place at (\a lx, \a ly, \a lz) (FindFlightGate). False when no such walk is pending, or it takes too long.
    bool LaunchWalk(Player const* bot, float x, float y, float& lx, float& ly, float& lz) const;
    /// Makes that walk pending for an unmounted bot that is refused a mount because it stands indoors: the launch place is one
    /// the bot can mount at. The search runs once per target for a while. False when there is no launch place, or the bot
    /// takes no flight here. \a maxYd (0 = no limit): a launch place farther from the bot is refused.
    bool StartLaunchWalk(Player* bot, float x, float y, float z, char const* walkBlocked, float maxYd = 0.0f);
    /// Where the bot is on that walk for its leg to (x, y): no walk, on its way, at the launch place, or out of time.
    enum class LaunchState : uint8 { None, Walking, There, Expired };
    LaunchState GetLaunchState(Player const* bot, float x, float y) const;
    /// Drops a pending walk to a launch place that did not lead to a flight; the target's launch place is not searched again
    /// for a while.
    void EndLaunchWalk(Player* bot);
    /// The bot stands on the ground at the end of a finished leg to (x, y) that landed beside the step's NPC.
    bool AtInteractLanding(Player* bot, float x, float y);
    /// The open-sky navmesh point within \a rangeYd of \a npc (Unit::GetDistance, 3D, both combat reaches subtracted) that is
    /// farthest from \a threat, searched in rings of 16 headings around the NPC. False (with \a why) when none qualifies.
    bool LandNearNpc(Player* bot, Creature const* npc, Creature const* threat, float rangeYd, float& ex, float& ey, float& ez,
        std::string& why) const;
    /// The hostile creatures a walk on the straight line from the bot to (x, y, z) would draw: alive, hostile
    /// to the bot, aggressive, and the line within their aggro radius (Creature::GetAttackDistance plus both combat
    /// reaches, the reach CanStartAttack tests) - except one whose aggro radius covers (x, y, z) itself, which the
    /// flight lands among too. The count; \a who names the nearest few (entry, spawn id, distance to the line).
    uint32 HostilesOnWalkLine(Player* bot, float x, float y, float z, std::string& who) const;
    /// The Travel.flight.leg how=fly result=landed row of a leg to (x,y,z) (TryFlyTo and NoteArrival).
    static void EmitLanded(Player* bot, float x, float y, float z);
    /// A finalized flight ended down (at its target (x, y, z), or on a floor or water surface just below the bot): its
    /// landing clears MOVEMENTFLAG_FLYING. False when another spline (a BotSteer air leg) replaced it and ended in the air.
    static bool FlightEndedDown(Player const* bot, float x, float y, float z);

    /// The one "can fly" predicate - Bot.Travel.Flight.Enabled on and the bot knows Skyriding Basics (or has
    /// the expert riding skill, 225). The router's CanFly and the routed walk hop's allowFly both ask it.
    static bool CanFlyByTravel(Player const* bot);
    /// True while \a bot casts something it has to wait out: any cast or channel but an endless channel that moving
    /// does not break (the hold on an object's fuse or line, carried to where it is used).
    static bool WaitsOutCast(Player const* bot);
    /// A point no walk can stand at: geometry holds it at its own height, the navmesh floor under it lies more than
    /// FLOOR_YD below, and no polygon lies within FLOOR_YD of its height (a beam, a shelf). An imprecise z over open
    /// floor has no geometry at its height and is not one.
    static bool PointHeldAloft(Player const* bot, float x, float y, float z);
    /// The point lies on a navmesh island of its own that no walk joins to the bot (a terrace): searched from the point on a
    /// small node budget. False when that search is not decisive.
    static bool PointOffIsland(Player* bot, float x, float y, float z);

    /// The line probe TryFlyTo flies, shared with the air price: samples the ground
    /// every 25 yd, refuses on a no-fly area, on cruise - start z > 400 and on a vmap block.
    struct FlightPlan
    {
        bool Ok = false;
        std::string Refusal;
        float Cruise = 0.0f;                // highest ground on the line + 40
        float Dist2d = 0.0f;                // horizontal distance
        float Length = 0.0f;                // total spline length
        std::vector<G3D::Vector3> Path;     // start, climb point, descent point, target
        bool TargetIndoors = false;         // refused because the target is inside a building or on top of one
        bool TargetCovered = false;         // refused because the target is under a roof and no covered shape reaches it
        bool StartCovered = false;          // refused, and the start is inside a building or under a roof
        /// "open" (climb, cruise, descend), or a covered shape: "covered_entry" (the target is under a roof:
        /// a level line in from an open-sky entry point), "covered_exit" (the start is under one: a level line out to an
        /// exit point first) or "covered_both". Covered paths are flown as straight segments (Smooth false): a smoothed
        /// curve between the pillars would leave the checked lines.
        std::string Shape = "open";
        std::string ShapeDetail;            // the entry/exit points, their headings and the middle leg's kind
        bool Smooth = true;
        /// Set on a refusal for the cruise: where on the line the ground is too high or the cruise line is first blocked.
        bool HasBlock = false;
        float BlockX = 0.0f, BlockY = 0.0f;
    };
    /// \a covered: when the open shape is refused and the target or the start is under a roof (a surface within
    /// 40 yd above it), plan the covered shape instead (TryFlyTo asks for it; BotSteer's air legs do not). \a from: plan from
    /// this point instead of the bot's position (the `.bots flyplan` dry run).
    FlightPlan PlanFlightLine(Player const* bot, float x, float y, float z, bool covered = false, G3D::Vector3 const* from = nullptr) const;
    /// The open-sky point a leg from \a from to an indoor or covered target (x, y, z) lands at, the target walked from
    /// there: on the leg's approach line (target -> from) within 40 yd of the target first, else the cheapest walk of a
    /// navmesh flood from the target's polygon (150 yd, 512 polygons), else the nearest on the other headings around the
    /// target within 60 yd; open sky over it, a navmesh polygon under it and a navmesh walk from it that reaches the target.
    /// A target whose piece of navmesh has none is landed for at the near mouth of a `drop` or `walk` link onto that piece.
    /// A piece with neither is landed for at its mouth under a high overhang: 40 yd clear above, and a clear level line out to
    /// open sky.
    /// False (with \a why) when there is none, or when the flood walked the target's whole piece without one and no link enters it.
    /// The map's grids around the target are loaded first. TryFlyTo and the `.bots flyplan` dry run use it.
    /// \a reject (when set) refuses a candidate point (x, y, ground z) besides those rules (a threat's reach over it);
    /// \a walkRequired false drops the walk-to-target rule and the navmesh flood: the nearest open-sky navmesh point.
    /// \a wayOut: the search is for a way out of (x, y, z) - the walk goes from there to the point, not from the point to it -
    /// and leaves out the authored links onto the target's navmesh.
    bool CutBackToOpenSky(Player* bot, G3D::Vector3 const& from, float x, float y, float z, float& ex, float& ey, float& ez,
        std::string& why, std::function<bool(float, float, float)> const& reject = nullptr, bool walkRequired = true,
        bool wayOut = false) const;
    /// The nearest open-sky point \a point that is joined to the covered place \a covered by a walk (CutBackToOpenSky) and to
    /// \a other by a clear flight: \a wayOut - the bot walks from \a covered to it and flies to \a other (a launch point), else
    /// it flies from \a other to it and walks to \a covered (a landing). False (with \a why) when none is found within the
    /// search's plan budget. \a mountable: only a point the bot can summon its mount at.
    bool FindFlightGate(Player* bot, G3D::Vector3 const& covered, G3D::Vector3 const& other, bool wayOut, G3D::Vector3& point,
        std::string& why, bool mountable = false) const;
    /// The threats (BotAggroMap::IsThreat, one evading home included) more than Bot.Questing.MaxTargetLevelDelta levels above the bot
    /// (BotAggroMap::IsAboveLevel) within \a radius of (x, y), the map's grids there loaded first. None when the delta is
    /// negative (the check is off).
    std::vector<Creature*> AboveLevelThreats(Player* bot, float x, float y, float radius) const;
    /// Every threat (BotAggroMap::IsThreat, one evading home included) within \a radius of (x, y), whatever its level.
    std::vector<Creature*> AllThreats(Player* bot, float x, float y, float radius) const;
    /// Of \a threats, the nearest whose reach covers (x, y, z) (BotAggroMap::CoversPoint; an evading one from its home
    /// position); nullptr when none.
    /// \a reach, \a yd: its reach and its distance to the point.
    static Creature* ThreatCovering(std::vector<Creature*> const& threats, Player const* bot, float x, float y, float z,
        float* reach = nullptr, float* yd = nullptr);
    /// "entry E spawn S level L, reach R yd, at D yd" for a covering threat.
    static std::string DescribeThreat(Creature const* c, Player const* bot, float reach, float yd);
    void NoteArrival(Player* bot);

    /// Forget a bot's travel bookkeeping (logout): its `BotTravelState` (mount bookkeeping, flight leg, short-leg
    /// verdict) is reset when the bot is still in the world (a launched leg left over would make NoteArrival
    /// report a false landing); its bad hops are kept.
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (none: the per-bot state lives on
    /// the `BotAI`); \a kept receives the kept-tagged ones (`_badHops`). Under `_stateMutex`.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// \a bot's travel state on its `BotAI`, or null when it has none.
    static BotTravelState* FindState(Player const* bot);
    /// `FindState`, or a per-thread scratch state reset on every call when there is none, so a caller without a
    /// `BotAI` gets the answers of a bot that has just logged in.
    static BotTravelState& StateFor(Player const* bot);

private:
    BotTravelMgr() = default;
    ~BotTravelMgr() = default;

    /// One tick of a routed trip: a walk/fly hop moves the bot, an edge hop runs ExecutePlanHop.
    bool UpdateRoutedTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host);
    /// UpdateRoutedTrip's ordered stages and the state they share (BotTravelMgrTrip.cpp).
    struct RoutedTripRun;
    /// Open the hop row of the trip's current hop \a h into `EvHopId` (0 when the trip has no row).
    static void OpenHopSpan(BotTravelTrip& trip, BotTravelHost& host, BotRouterHop const& h);

    /// The open flight from \a s to \a t around the obstacle of a refused \a direct one: two open legs joined at a
    /// waypoint beside the block, off the line on either side; a refusal when no waypoint gives two clear legs.
    static FlightPlan PlanDetourFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
        FlightPlan const& direct);
    /// The climb/cruise/descend line from \a s to \a t (no indoor rule: PlanFlightLine's), refused on a no-fly
    /// area, the 400 yd ceiling above the leg's higher end or a vmap obstacle on any of its three segments. The line goes
    /// over every model on it; when that is refused and a model hangs over the terrain, it goes under the model.
    static FlightPlan PlanOpenFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t);
    /// One pass of PlanOpenFlight. \a under: the cruise clears the terrain alone, and the lines of sight keep it off the
    /// models. \a ground and \a terrain receive the highest ground of the pass and the highest terrain on the line.
    static FlightPlan PlanOpenFlightPass(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t, bool under,
        float& ground, float& terrain);
    /// The covered shape from \a s to \a t (either or both under a roof): level lines out of / into the cover
    /// through open-sky gate points, joined by a direct line or PlanOpenFlight.
    static FlightPlan PlanCoveredFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
        bool startCovered, bool targetCovered, float headYd);

    /// Battle.net accounts whose collection was granted the warband mount this run:
    /// each bot session loads its own CollectionMgr copy, so the account row alone cannot say
    /// that a sibling bot just granted it.
    std::unordered_set<uint32> _warbandMountGranted;
    /// Guards _warbandMountGranted and _badHops (written from the map-update threads' bot ticks).
    /// The per-bot flight leg, short-leg verdict and mount bookkeeping moved to `BotTravelState`.
    mutable std::recursive_mutex _stateMutex;
    // bot-state: kept _stateMutex the 5-minute router skip list of failed hops, outlives a step relog and expires by time
    mutable std::unordered_map<ObjectGuid, std::unordered_map<uint32, uint32>> _badHops;   // bot -> edge -> until ms
    // the gossip menu a self-bot's client was sent by a gossip hop: self-bot -> (gossip unit, sent at ms); bot-state: teardown BotTravelMgr::StopBot
    std::unordered_map<ObjectGuid, std::pair<ObjectGuid, uint32>> _clientGossipShown;

    bool _loaded = false;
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
    BotTravelMgr::PlanHop EdgeHop;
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

/// The guide side of a routed trip, implemented by the caller that holds the trip (BotQuestMgr): the mover, the step
/// budget, the stop, the way out of an enclosed place, the teleport notice and the per-update accounting spans.
class BotTravelHost
{
public:
    /// The accounting spans a trip opens and closes.
    enum class Span : uint8 { Trip, Hop };

    virtual ~BotTravelHost() = default;

    /// Move the bot toward (x, y, z) until it is within \a arrivalRange by \a metric (`MoveToArriving`).
    virtual BotMoveOutcome MoveTo(float x, float y, float z, float arrivalRange, bool allowFly, char const* caller,
        BotSteer::Issue* issue, BotArriveMetric metric) = 0;
    /// The trip took the movement: the step's own move target is gone.
    virtual void ForgetMoveTarget() = 0;
    /// A trip starts: the step's own move target and its approach are gone.
    virtual void ForgetApproach() = 0;
    /// The trip is progress: the step's interaction budget restarts at \a now.
    virtual void RefreshStepBudget(uint32 now) = 0;
    /// A hop finished at \a now: the move target is gone, the route-travel failure count restarts, the budget refreshes.
    virtual void HopFinished(uint32 now) = 0;
    /// A teleport the trip did not plan ended it: the step plans again from where the bot now stands.
    virtual void TeleportedMidTrip() = 0;
    /// The travel stop: a `bot_stopped` row kind 'route' and the logout a quest stop queues.
    virtual void Stop(char const* reason, std::string const& detail) = 0;
    /// The teleport object out of an enclosed place toward \a dest, once per guide step (false when none).
    virtual bool FindExitObject(WorldLocation const& dest, GameObject*& exit, WorldLocation& landing) = 0;
    /// The guide step walks to and uses \a exit (the trip was closed `exit_object`).
    virtual void TakeExitObject(GameObject const* exit) = 0;
    /// The island recovery (Hearthstone or graveyard / homebind teleport off a navmesh island) is still
    /// available on this guide step - once per step, as the exit object.
    virtual bool CanIslandRecover() const = 0;
    /// The step's trip is walked only (`|notravel`, `|walk`): MoveTo never flies it, so no blocked-walk flight.
    virtual bool WalksOnly() const { return false; }
    /// The island recovery was taken on this guide step.
    virtual void TookIslandRecovery() = 0;
    /// Read and clear the bot's teleport notice (BotMgr::AcknowledgeTeleport).
    virtual bool TakeTeleport() = 0;
    /// The step's diagnostic line (Bot.Questing.Debug).
    virtual void Diag(std::string const& reason) = 0;
    /// The open guide-step attempt row (0 = none): the span every trip event carries.
    virtual uint64 AttemptId() const = 0;
    /// Open span \a s at a span edge (the accounting flushed, the open segment closed, the span's counters
    /// snapshotted): \a open writes its row at the edge's time and returns the row id, stored in \a id (0 = no row, the
    /// span stays closed) before the segment that follows the edge opens, so that segment carries it.
    virtual void OpenSpan(Span s, uint64& id, std::function<uint64(int64 at)> const& open) = 0;
    /// Close span \a s at a span edge: \a close writes its row with the span's totals (null when it was not
    /// open), then \a id is cleared before the segment that follows the edge opens.
    virtual void CloseSpan(Span s, uint64& id, std::function<void(int64 at, BotSpanTotals const* totals)> const& close) = 0;
};

#define sBotTravelMgr BotTravelMgr::instance()

#endif // TRINITYCORE_BOT_TRAVEL_MGR_H
