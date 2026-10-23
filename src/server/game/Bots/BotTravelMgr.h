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

#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Player;
class Transport;
enum SpellCastResult : int32;

/// Why a candidate travel mode can (not) be used for a destination. Doubles as
/// the stable part of the guide hook's log throttle: a change of state re-logs
/// the estimate, while the prices themselves (which shrink as the bot walks)
/// deliberately do not.
enum class BotTravelState : uint8
{
    Ready = 0,          // the mode could be started right now
    LevelTooLow,        // mount: below the riding level
    OnCooldown,         // hearth: the hearthstone spell is cooling down
    MissingItem,        // hearth: the bot does not carry a hearthstone
    DifferentMap,       // destination or homebind is on another map
    DestinationFar,     // hearth: the destination is not closer to the homebind
    NoFlightMaster,     // taxi: no flight-master node near the bot
    NoTaxiRoute,        // taxi: no taxi route from there to a node near the destination
    MissingMoney,       // taxi: the bot cannot pay the fare
    MissingMount,       // mount: the mount spell's data is not loaded
    NoPortal,           // portal: no portal from the bot's map lands towards the destination
    NoTeleport,         // teleport: no carried item and no known spell teleports towards the destination
    NoTransit,          // transit: no transport links the bot's map to the destination's
    NotDocked,          // transit: the transport the mode picked is not at the dock (execution)
    NoFlight,           // air: flight is off, not known, refused by the area, or the hop is too short
};

/// Which candidate mode the caller should execute. The controller only has to
/// branch on this: the walk is what it already does, the hearth and the taxi
/// need an action (`BotTravelMgr` performs the taxi plan with the controller's
/// own movement helpers).
enum class BotTravelMode : uint8
{
    None = 0,   // no usable mode: the destination is not reachable with what the bot has
    Walk,       // the movement generators do it; the caller just walks
    Mount,      // summon the bot's mount and walk there faster
    Taxi,       // walk to the flight master, then fly
    Hearth,     // cast the hearthstone
    Portal,     // walk to a portal gameobject and step through it
    Teleport,   // cast a teleport spell (a carried item's on-use, or a spell the bot knows)
    Transit,    // walk to a dock, board the boat/zeppelin/tram, ride across
    Air,        // summon a flying-capable mount; MoveToArriving's TryFlyTo then flies the leg
    Planned,    // one hop of the multi-hop planner (Bot.Travel.Planner, item 521)
    Routed,     // a BotRouter trip run hop by hop by the bot (Bot.Travel.Router, item 751)
};

/// What a measured hop is (the `kind` of `characters.bot_travel_hop`).
enum class BotTravelKind : uint8
{
    Taxi = 1,       // a flight: source/destination are taxi node ids
    Transit = 2,    // a boat/zeppelin/tram ride: source is the transport spawn, destination its entry
};

/// One priced candidate mode.
struct BotTravelModeEstimate
{
    BotTravelState State = BotTravelState::Ready;
    /// Travel time in seconds; only meaningful while the mode is `Ready`.
    float Seconds = 0.0f;
    /// Parenthetical detail for the log line ("" = nothing to add).
    std::string Note;

    bool IsReady() const { return State == BotTravelState::Ready; }
};

/// The candidate modes for one destination, priced in seconds.
struct BotTravelEstimate
{
    WorldLocation Destination;
    BotTravelModeEstimate Walk;
    BotTravelModeEstimate Mount;
    BotTravelModeEstimate Hearth;
    BotTravelModeEstimate Taxi;
    BotTravelModeEstimate Portal;
    BotTravelModeEstimate Teleport;
    BotTravelModeEstimate Transit;
    BotTravelModeEstimate Air;
    /// Item 521: the multi-hop planner's total (only filled with Bot.Travel.Planner = 1).
    BotTravelModeEstimate Planned;

    /// False when the caller must not walk to the destination (the guide marks
    /// the hop `|noway`: a flight path, a portal or a boat covers it). The walk
    /// is still *priced* - it is the comparison the other modes are logged
    /// against - but `PickTravelMode` will not choose it.
    bool WalkAllowed = true;

    /// Taxi plan, only meaningful while `Taxi.IsReady()`: the node the bot walks
    /// to (the flight master) and the node it flies to.
    uint32 TaxiSourceNode = 0;
    uint32 TaxiDestNode = 0;
    /// Number of taxi hops the price covers (1 = a direct flight).
    uint32 TaxiHops = 0;

    /// Portal plan, only meaningful while `Portal.IsReady()`: the portal
    /// gameobject entry the bot walks to and the map its spawn is on (the same
    /// entry can exist on several maps - e.g. a `Portal to Hellfire Peninsula` in
    /// both continents - so the pair is the key).
    uint32 PortalEntry = 0;
    uint32 PortalSourceMap = 0;

    /// Teleport plan, only meaningful while `Teleport.IsReady()`: the spell to cast. Its
    /// destination is the spell's own (a teleport lands where its data says), so no source
    /// location has to be remembered - unlike the portal, which the bot has to walk to.
    uint32 TeleportSpellId = 0;

    /// Transit plan, only meaningful while `Transit.IsReady()`: the transport
    /// (`transports` spawn id + gameobject entry) and the dock indexes along its
    /// path the bot boards at and disembarks at.
    uint64 TransitSpawnId = 0;
    uint32 TransitEntry = 0;
    uint32 TransitSourceStop = 0;
    uint32 TransitDestStop = 0;

    /// Path length the walk and mount prices were derived from, in yards.
    float PathLength = 0.0f;
    /// True when the mmaps path could not be used and the great-circle distance
    /// was priced instead (also recorded in the mode notes).
    bool Approximate = false;

    /// One compact line, e.g. `travel estimate to (-9375, -2303) map 0:
    /// walk 42 s, mount n/a (needs level 10, Apprentice Riding), hearth
    /// n/a (on cooldown 30 s), taxi 31 s (node 2 -> 582, 1 hop)`.
    std::string Describe() const;

    /// Stable key for the log throttle: the destination plus each mode's
    /// availability (the guide hook prefixes the step index). The prices are not
    /// part of it, so a bot that keeps walking towards an unchanged destination
    /// with unchanged mode availability logs its estimate once.
    std::string ThrottleKey() const;
};

/// Travel time estimates for a bot heading to a destination (roadmap item 5,
/// first slice): price the candidate modes - walk, mount, hearthstone - in
/// seconds without executing any of them, so the estimates can be compared with
/// what actually happens before there is an executor.
///
/// This mirrors the LibRover model the guide uses on the client side (a Zygor
/// step only names *where* to go; LibRover's Dijkstra decides *how*): every mode
/// is a cost in seconds, a mode that cannot be used right now is dropped instead
/// of being chosen, and fixed penalties (a mount-up, Zygor's deliberately
/// uncompetitive hearthstone price) keep a mode from winning on raw distance
/// alone.
///
/// The prices come from the core's own data - the bot's `Player::GetSpeed`, the
/// mmaps path to the destination (`PathGenerator`), the DB2 taxi graph the
/// flight master's own menu uses, the world DB's portal gameobjects (type 22
/// casting a teleport spell with a `spell_target_position` row) and the
/// transport paths the core already builds for ships/zeppelins/trams - so this
/// compiles no addon data at all. What is deliberately *not* modelled: mage
/// teleports and teleport items (`useitem`, e.g. the Argent Crusade tabard),
/// which are spells a bot would have to learn or carry and whose gates the
/// condition layer does not express yet.
class TC_GAME_API BotTravelMgr
{
public:
    static BotTravelMgr* instance();

    BotTravelMgr(BotTravelMgr const&) = delete;
    BotTravelMgr(BotTravelMgr&&) = delete;
    BotTravelMgr& operator=(BotTravelMgr const&) = delete;
    BotTravelMgr& operator=(BotTravelMgr&&) = delete;

    /// Resolve the mode parameters, build the portal and transit edge indexes
    /// (world DB + DB2) and log them (called once from BotMgr::Initialize).
    void Load();

    bool IsLoaded() const { return _loaded; }

    /// Price walk/mount/hearth/taxi/portal/transit for \a bot heading to \a dest.
    /// Read-only: moves nothing, casts nothing, uses no taxi, no hearthstone, no
    /// portal and no boat. Each returned mode reports whether it could be used at
    /// all and, if so, its travel time in seconds.
    ///
    /// \a dest may be on another map than the bot: the modes that cannot cross a
    /// map (walk, mount, taxi, hearthstone) then report `DifferentMap`, while
    /// portal and transit - which exist precisely to cross one - are priced
    /// against the destination map.
    ///
    /// \a walkAllowed = false marks a hop the guide says cannot be walked
    /// (`|noway`): the walk is still priced for comparison, but
    /// `PickTravelMode` will not choose it.
    BotTravelEstimate EstimateTravelTime(Player* bot, WorldLocation const& dest, bool walkAllowed = true) const;

    /// Which mode the caller should use for \a estimate: the cheapest ready
    /// mode that beats the walk by its own margin, or `Walk` when walking is
    /// what the bot would do anyway, or `None` when nothing usable is left (a
    /// hop that must not be walked with no flight/portal/boat available).
    BotTravelMode PickTravelMode(BotTravelEstimate const& estimate) const;

    /// The `Bot.Travel.Taxi` gate (the taxi executor).
    bool TaxiEnabled() const;

    /// The `Bot.Travel.Portal` gate (the portal executor).
    bool PortalEnabled() const;
    bool TeleportEnabled() const;

    /// Where a teleport spell lands (false when the spell is not in the index).
    bool GetTeleportLanding(uint32 spellId, WorldLocation& landing) const;

    /// A hop the bots have actually travelled: the *measured* wall-clock seconds, averaged over the
    /// trips that produced them (roadmap item 5's last slice). The estimator prices a taxi flight
    /// and a transit ride from the core's own data; a real hop replaces that estimate for the exact
    /// hop once it has been seen.
    void RecordTravelHop(BotTravelKind kind, uint64 source, uint64 destination, uint32 stopA, uint32 stopB, uint32 seconds);

    /// Forget a teleport spell whose cast did not move the bot: the effect data cannot tell a
    /// travel teleport from a `Portal: <city>` (which moves whoever walks into the object it
    /// creates), so the mode learns from what actually happened. Session-scoped.
    void MarkTeleportSpellBad(uint32 spellId) { _badTeleports.insert(spellId); }

    /// The `Bot.Travel.Transit` gate (the ship/zeppelin/tram executor).
    bool TransitEnabled() const;

    /// World position of a taxi node, on the node's own map.
    static bool GetTaxiNodePosition(uint32 nodeId, WorldLocation& pos);

    /// How close the bot has to be to the flight master's node to board (yd).
    static float TaxiBoardRange();

    /// Board the flight from \a sourceNode to \a destNode: resolve the core's own
    /// taxi route for the bot, record the nodes it flies (the bot's taximask,
    /// which is what the flight master's menu would have taught it) and start
    /// the flight. Returns false - with \a summary as the reason - when there is
    /// no route, the bot cannot pay, or the core refused the flight.
    bool BoardTaxi(Player* bot, uint32 sourceNode, uint32 destNode, std::string& summary);

    /// Where a portal's spawn stands (the point the bot walks to) and where the
    /// teleport lands. The pair (entry, sourceMap) identifies the edge, because
    /// the same portal entry can be spawned on several maps.
    bool GetPortalSource(uint32 entry, uint32 map, WorldLocation& pos) const;
    bool GetPortalDestination(uint32 entry, uint32 map, WorldLocation& pos) const;

    /// How close the bot has to be to a portal to use it (yd): the rule the
    /// client's own `HandleGameObjectUseOpcode` applies (`IsWithinDistInMap`).
    static float PortalUseRange();

    /// World position of the *live* spawn of portal entry \a entry nearest the bot
    /// (a phase-filtered grid search), false when the grid holds none. The plan
    /// walks here rather than to the indexed world-DB row, because the row can sit
    /// beside the object the map actually holds.
    bool GetLivePortalPosition(Player* bot, uint32 entry, WorldLocation& pos) const;

    /// How far the grid search for a portal's live spawn reaches (yd): the radius
    /// within which the plan prefers the live gameobject over the indexed row.
    static float PortalSearchRange();

    /// Horizontal (2D) distance from \a obj to \a pos. The portal walk and its use
    /// range are measured this way on purpose: a gameobject's world row can sit
    /// above the ground the bot walks on (a portal on a platform - observed live as
    /// a bot stuck 4 yd "away" from a mole machine whose row is 4 yd higher than the
    /// terrain), and walking to a portal is a horizontal act.
    static float HorizontalDistance(WorldObject const* obj, Position const& pos);

    /// Use the portal \a entry on the bot's map: resolve the nearest live spawn,
    /// and - if the bot is already in range - run the same `GameObject::Use` a
    /// client's right-click runs (the gameobject casts its teleport spell, which
    /// moves the bot and starts the far/near teleport the framework acknowledges
    /// in `BotMgr::Update`). Returns true when a teleport started, false with the
    /// reason in \a summary when there is no spawn, the bot is too far, the
    /// gameobject cannot be interacted with or nothing happened.
    bool UsePortal(Player* bot, uint32 entry, std::string& summary);

    /// Whether a mode can move \a bot from its current map to \a mapId at all: a
    /// portal whose spawn is on the bot's map and whose landing is there, or a
    /// transport route with a dock on each. A structural check that prices
    /// nothing - the controller asks it before it commits the bot to a cross-map
    /// guide, so a continent with no way over is refused up front (and recorded in
    /// the ledger) instead of stranding the bot.
    bool CanTravelTo(Player* bot, uint32 mapId) const;

    // ---- Item 521: the multi-hop planner (Bot.Travel.Planner) ----------------------------------
    /// One planned hop: an edge of `bot_travel_edge` (or a synthetic portal edge), in the direction used.
    struct PlanHop
    {
        uint32 EdgeId = 0;
        bool Reverse = false;
        uint8 Kind = 0;
        bool HasSrc = false;            // false = instant travel from wherever the bot stands
        bool HasDstZ = true;            // false = dst_z was NULL (compare in 2D)
        WorldLocation Src;
        WorldLocation Dst;
        uint8 RefType = 0;
        uint32 RefId = 0;
        uint32 SpellId = 0;
        float Seconds = 0.0f;           // priced cost of this hop (incl. the walk to its source)
        std::string Title;
        std::string ContentKey;         // item 748: the ban key (bot_travel_edge.content_key, or a synthetic key)
        uint32 TaxiSrcNode = 0;         // kind 11, already swapped for a reverse hop
        uint32 TaxiDstNode = 0;
        uint32 GossipMenuId = 0;        // kind 4
        uint32 GossipOptionId = 0;
        bool HasGossip = false;
        bool WalkPortal = false;        // kind 12/13 with walk_mode 'PORTAL': a walk-on areatrigger
    };

    /// Item 748: the executable shape of an edge (HopExecutable's one input).
    struct HopShape
    {
        uint8 Kind = 0;
        uint8 RefType = 0;
        bool HasSrc = false;
        uint32 SpellId = 0;
        bool HasTaxiNodes = false;
        bool HasGossip = false;
        bool WalkPortal = false;
    };

    /// Item 748: what ExecutePlanHop did.
    enum class HopOutcome : uint8 { Executed, Walk, Failed };

    /// Item 748 (docs/librover-port.md section 8): why a hop failed. A deterministic reason bans the edge globally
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

    bool PlannerEnabled() const;
    /// Dijkstra from the bot's position to any node on \a destMap. Fills \a hops (empty = none found).
    bool PlanTravel(Player* bot, uint32 destMap, std::vector<PlanHop>& hops, float* totalSeconds = nullptr, WorldLocation const* destPos = nullptr) const;
    /// Re-resolve a hop from its edge id (state keeps only the id and direction).
    bool GetPlanHop(uint32 edgeId, bool reverse, PlanHop& hop) const;
    /// The one executor rule (item 744): can ExecutePlanHop run an edge of this shape? Used by the planner.
    static bool HopExecutable(uint8 kind, uint8 refType, bool hasSrc, uint32 spellId);
    /// Item 751: the router's own predicate (which kinds BotRouter::LoadTables loads): every kind the HopOutcome
    /// executor runs (item 748). The old planner keeps HopExecutable above.
    static bool RouterHopExecutable(HopShape const& shape);
    static HopShape ShapeOf(PlanHop const& hop);
    /// Item 751: \a node is a valid TaxiNodes id inside the bot's taximask and known to the bot (node <= 0: no).
    static bool KnowsTaxiNode(Player* bot, int32 node);
    /// Execute one hop: returns false with \a summary on failure. \a walkTo is set (and true returned
    /// with \a needsWalk) while the bot must still walk to the hop's source.
    /// A hop that failed for \a bot: the edge is skipped by that bot's plans for a while.
    void MarkPlanHopBad(Player* bot, uint32 edgeId);
    bool ExecutePlanHop(Player* bot, PlanHop const& hop, bool& needsWalk, WorldLocation& walkTo, std::string& summary);
    /// A bot-state failure for \a bot (item 748: per-bot backoff): the edge is skipped by that bot's plans for a while.
    void BackOffPlanHop(Player* bot, uint32 edgeId);
    /// Item 751: the edges \a bot is backed off from now (BotRouter::Plan skips them).
    std::unordered_set<uint32> BackedOffHops(Player* bot) const;
    /// A deterministic failure (item 748): ban the edge's content key globally, persist the defect row, log it.
    void BanPlanHop(Player* bot, PlanHop const& hop, HopFailReason reason, std::string const& detail);
    /// Route a failure to the ban (deterministic) or the per-bot backoff (bot state).
    void ReportPlanHopFailure(Player* bot, PlanHop const& hop, HopFailReason reason, std::string const& detail);
    /// Execute one hop. Walk: \a walkTo is where the bot must go first. Failed: \a reason says why, \a summary the detail.
    /// UsePortal with the failure classified (item 748); the legacy overload above drops the reason.
    bool UsePortal(Player* bot, uint32 entry, std::string& summary, HopFailReason& reason);
    bool UsePortalImpl(Player* bot, uint32 entry, std::string& summary, HopFailReason& reason, bool classify);
    HopOutcome ExecutePlanHop(Player* bot, PlanHop const& hop, WorldLocation& walkTo, std::string& summary, HopFailReason& reason);

    // ---- Item 748: the global ban set (read by BotRouter only; the old planner never sees a ban) ----
    struct BanSnapshot
    {
        std::unordered_set<std::string> Keys;           // the banned keys plus their portal twins' keys
    };
    std::shared_ptr<BanSnapshot const> GetBans() const;
    bool IsContentKeyBanned(std::string const& key) const;
    /// `.bots travel unban <key|all>`: banned = 0 (rows kept). Returns how many keys were lifted.
    uint32 UnbanTravelEdges(std::string const& keyOrAll);
    /// The synthetic edges' key: sha256("synthetic|<refType>:<refId>"), first 16 hex characters.
    static std::string SyntheticContentKey(uint8 refType, uint32 refId);

    /// Whether the hearthstone is the way to \a mapId: the bot's homebind is on it
    /// (the bot is not), the bot carries the item and its charge is ready. This is
    /// the way out of a class hall or a finished continent (item 497).
    bool CanHearthTo(Player* bot, uint32 mapId) const;

    /// Starts the hearthstone cast for the cross-map trip: stops the walk, dismounts
    /// and casts. True while a cast is running or was just started.
    bool CastHearth(Player* bot);

    /// A dock of a transport route: where the bot waits for the boat/zeppelin/
    /// tram to arrive.
    bool GetTransitDock(uint64 spawnId, uint32 stopIndex, WorldLocation& pos) const;

    /// Record a transit ride the bots have actually taken (the route's entry is looked up here, so a
    /// caller never needs the private route structure).
    void RecordTransitHop(uint64 spawnId, uint32 boardStop, uint32 landStop, uint32 seconds);

    /// How close the bot has to be to a dock to board (yd).
    static float TransitBoardRange();

    /// Whether the transport of \a spawnId is standing at dock \a stopIndex on
    /// the bot's map right now, with \a docked false when it exists on the map
    /// but is elsewhere on its route (used for the log, so a bot waiting at a
    /// dock says why).
    bool IsTransitAtDock(Player* bot, uint64 spawnId, uint32 stopIndex, bool& docked) const;

    /// Board the transport at \a stopIndex: the bot becomes a passenger and the
    /// transport carries it (a cross-map route teleports it along, which the
    /// framework's far-teleport acknowledgement completes). Returns true when the
    /// bot is a passenger afterwards.
    bool BoardTransit(Player* bot, uint64 spawnId, uint32 stopIndex, std::string& summary);

    /// Disembark the transport the bot is riding.
    bool LeaveTransit(Player* bot, uint64 spawnId, std::string& summary);

    /// The transport the bot is riding, as the framework's `Transport` type:
    /// `WorldObject::GetTransport` hands back the `TransportBase` interface, which
    /// a *vehicle* also implements, and only a real transport is a boat.
    static Transport* GetRidingTransport(Player* bot);

    /// Give the bot the riding and the ground mount a level-10 character has in
    /// retail (the client teaches Apprentice Riding at 10, and every account owns
    /// a ground mount). Bots have no trainer and no mount journal, so the
    /// framework grants both - the same "the bot has what the client would have
    /// given it" model as the granted off-hand flags (patch 0054). Idempotent and
    /// cheap; called from the bot AI tick.
    void EnsureMountAbility(Player* bot);

    /// Summon the bot's mount if it is not already riding. Only the mount spell
    /// is cast - the speed comes from the mount's capability aura, so nothing is
    /// faked. Returns true (with \a summary) when the bot is riding afterwards.
    /// Dismounts the way a player's cancel does: removes the SPELL_AURA_MOUNTED aura (display, speed
    /// aura and flight capability go with it); without an aura falls back to Unit::Dismount().
    static void Dismount(Player* bot);
    bool TryStartMount(Player* bot, BotTravelEstimate const& estimate, std::string& summary);

    /// Item 472: fly a mounted bot to (x,y,z) on a straight climb/cruise/descend spline when
    /// the mount has a flying capability here and the line is clear. True = the bot is in
    /// the air leg (caller must not issue a ground move); false = ground travel.
    bool TryFlyTo(Player* bot, float x, float y, float z);

    /// Item 474: the line probe TryFlyTo flies, shared with the air price: samples the ground
    /// every 25 yd, refuses on a no-fly area, on cruise - min(z) > 400 and on a vmap block.
    struct FlightPlan
    {
        bool Ok = false;
        std::string Refusal;
        float Cruise = 0.0f;                // highest ground on the line + 40
        float Dist2d = 0.0f;                // horizontal distance
        float Length = 0.0f;                // total spline length
        std::vector<G3D::Vector3> Path;     // start, climb point, descent point, target
    };
    FlightPlan PlanFlightLine(Player const* bot, float x, float y, float z) const;
    void NoteArrival(Player* bot);

    /// Forget a bot's travel bookkeeping (logout).
    void StopBot(ObjectGuid guid);

    /// The `Bot.Travel.Estimates` gate for the guide hook.
    bool EstimatesEnabled() const;

    /// The `Bot.Travel.Enabled` gate for the executor.
    bool TravelEnabled() const;

    /// Start the hearthstone for \a estimate's destination.
    ///
    /// The walk is what the movement generators do anyway and the mount is not
    /// executable yet (bots own no mount - see the class comment), so the
    /// hearthstone is the only mode this entry point starts; the taxi is a
    /// *plan* (walk to the flight master, then fly) and is driven by the caller
    /// with `BoardTaxi` + its own movement helpers, after `PickTravelMode`
    /// selected it. The hearthstone is cast only when it beats the best mode that
    /// needs no action by `HEARTH_EXECUTE_SAVING_SECONDS`, so a marginal saving
    /// does not spend a 30 minute cooldown.
    ///
    /// Returns true when the cast was started, and fills \a summary with the
    /// one-line decision for the log (`hearth 75 s beats walk 1780 s (...)`) or
    /// an empty line when the mode is not worth it. A caller that gets true must
    /// forget its current move target: the bot is about to be teleported to its
    /// homebind, from where the destination is a different walk.
    bool TryStartTravel(Player* bot, BotTravelEstimate const& estimate, std::string& summary);

private:
    BotTravelMgr() = default;
    ~BotTravelMgr() = default;

    /// One portal edge: a `gameobject_template` of type `SPELLCASTER` whose spell
    /// teleports to a `spell_target_position` row, at a spawn in the world DB.
    struct PortalEdge
    {
        uint32 Entry = 0;           // gameobject_template entry (the spawn key)
        uint32 SourceMap = 0;
        WorldLocation Source;       // the spawn position (the point to walk to)
        WorldLocation Dest;         // `spell_target_position`
        uint32 SpellId = 0;
        std::string Name;           // gameobject_template.name, for the log
    };

    /// One dock of a transport's path (a `TaxiPathNode` with the STOP flag).
    struct TransitStop
    {
        uint32 Index = 0;           // position along the path node list (the key)
        uint32 MapId = 0;
        WorldLocation Pos;
        /// Scheduled arrival and departure inside the transport's cycle, in
        /// milliseconds (accumulated over the path legs, exactly the timestamps
        /// `TransportTemplate::Segments` carries), and 0 when the leg data could
        /// not be mapped - the wait is then priced conservatively.
        uint32 ArrivalMs = 0;
        uint32 DepartureMs = 0;
        bool HasTimestamp = false;
        /// Time the transport spends getting here from the previous stop, in
        /// seconds (path length at the transport's own speed plus the scheduled
        /// waits). 0 for the first stop of the route.
        float RideSeconds = 0.0f;
    };

    /// One transport route (a `transports` row): the ship/zeppelin/tram and its
    /// docks, in path order.
    struct TransitRoute
    {
        uint64 SpawnId = 0;
        uint32 Entry = 0;
        std::string Name;
        float PeriodSeconds = 0.0f;
        float Speed = 0.0f;
        std::vector<TransitStop> Stops;
    };

    /// Index every teleport spell (`spell_target_position` + a real `TELEPORT_UNITS` effect).
    /// Which of them a *bot* can use is decided per bot at price time: the spell has to be one it
    /// knows, or the on-use spell of an item it carries.
    void LoadTeleports();

    /// Price a teleport towards \a dest. \a spellId is set to the spell the bot would cast.
    BotTravelModeEstimate PriceTeleport(Player* bot, WorldLocation const& dest, float runSpeed, uint32& spellId) const;

    /// Load `characters.bot_travel_hop` into `_measuredHops`.
    void LoadTravelHops();

    /// The measured seconds for a hop, 0 when it has never been travelled.
    float MeasuredHop(BotTravelKind kind, uint64 source, uint64 destination, uint32 stopA, uint32 stopB) const;

    /// kind, source, destination, stop_a, stop_b -> the averaged wall-clock seconds.
    std::map<std::tuple<uint8, uint64, uint64, uint32, uint32>, float> _measuredHops;

    /// spell id -> where it lands (and its name, for the log line).
    struct TeleportSpell
    {
        WorldLocation Dest;
        std::string Name;
    };

    std::unordered_map<uint32, TeleportSpell> _teleports;

    /// Teleport spells that cast without moving the bot (see MarkTeleportSpellBad).
    std::unordered_set<uint32> _badTeleports;

    /// Why a spell the client has a `spell_target_position` row for is not in `_teleports` - the
    /// diagnostic behind "the bot knows a teleport spell but the mode says it has none".
    std::unordered_map<uint32, char const*> _teleportSkipReasons;

    void LoadPortals();
    void LoadTransit();

    /// Price the portal mode for \a bot heading to \a dest: the cheapest portal
    /// whose spawn the bot can walk to and whose landing is on the destination's
    /// map. Fills \a entry / \a sourceMap with the chosen edge.
    BotTravelModeEstimate PricePortal(Player* bot, WorldLocation const& dest, float runSpeed,
        uint32& entry, uint32& sourceMap) const;

    /// Price the transit mode (boat/zeppelin/tram) for \a bot heading to \a dest:
    /// the cheapest (pier, wait, ride, landing) combination over the transport
    /// routes that touch both maps.
    BotTravelModeEstimate PriceTransit(Player* bot, WorldLocation const& dest, float runSpeed,
        uint64& spawnId, uint32& sourceStop, uint32& destStop) const;

    /// Time the transport spends sailing from the pier at \a board to the pier at
    /// \a land (indexes into `TransitRoute::Stops`), wrapping around its cycle
    /// when the landing pier comes first on the path.
    static float RideSeconds(TransitRoute const& route, std::size_t board, std::size_t land);

    /// The live transport of \a spawnId if it is in the world on \a bot's map
    /// right now (a transport exists as an object on every map of its path but
    /// only the one it is currently on is in the world), else null.
    Transport* GetLiveTransport(Player* bot, uint64 spawnId) const;

    /// Seconds until the transport at \a route stands at stop \a stopIndex, from
    /// the live transport's own cycle timer. When the transport is on its other
    /// map the wait cannot be known, so half the cycle is used and \a estimated
    /// says so.
    float EstimateDockWait(Player* bot, TransitRoute const& route, TransitStop const& stop, bool& estimated) const;

    /// Length of the navmesh path from (\a srcX, \a srcY, \a srcZ) to \a dest, in
    /// yards, measured on the bot's map by the core's own `PathGenerator` (the
    /// same one the movement generators use). Falls back to the great-circle
    /// distance with `approximate` set when no navmesh path can be built (maps
    /// without mmaps, an unloaded tile, coordinates off the navmesh).
    float MeasurePathLength(Player* bot, float srcX, float srcY, float srcZ, WorldLocation const& dest,
        bool& approximate) const;

    /// Cast time of the hearthstone spell in seconds, from `SpellInfo` when the
    /// spell is there and `HEARTH_CAST_SECONDS` otherwise.
    float _hearthCastSeconds = 10.0f;

    /// The portal edges, indexed by the map their spawn is on (the map the bot
    /// must be standing on to use them).
    std::vector<PortalEdge> _portals;
    std::unordered_map<uint32, std::vector<PortalEdge const*>> _portalsBySourceMap;

    /// The transport routes, indexed by their `transports` spawn id (what
    /// `Map::GetTransport` needs) and by entry (for the load log).
    std::unordered_map<uint64, TransitRoute> _transitRoutes;

    struct FlightLeg { float X = 0, Y = 0, Z = 0; bool Done = false; bool Refused = false; uint32 AtMs = 0; };
    std::unordered_map<ObjectGuid, FlightLeg> _flightByBot;

    /// Per-bot mount bookkeeping: the summon spell the bot can use here (`0` = no
    /// mount resolvable in this area yet) and when the next check may run. Mutable
    /// because the estimator reports the mount mode's availability from it while
    /// the AI tick fills it (`EnsureMountAbility`).
    mutable std::unordered_map<ObjectGuid, uint32> _mountSpellByBot;
    /// Battle.net accounts whose collection was granted the warband mount this run (item 474):
    /// each bot session loads its own CollectionMgr copy, so the account row alone cannot say
    /// that a sibling bot just granted it.
    std::unordered_set<uint32> _warbandMountGranted;
    std::unordered_map<ObjectGuid, uint32> _nextMountCheckMs;
    /// Item 436: guards _measuredHops / _mountSpellByBot / _nextMountCheckMs (written from
    /// the map-update threads' bot ticks).
    mutable std::recursive_mutex _stateMutex;

    // ---- Item 521 planner data (loaded once; read-only afterwards) ----
    struct PlannerEdge
    {
        uint32 Id = 0;
        uint8 Kind = 0;
        bool HasSrc = false;
        WorldLocation Src;
        WorldLocation Dst;
        bool TwoWay = false;
        uint8 Faction = 0;
        uint32 GateId = 0;
        bool HasGate = false;
        bool HasDstZ = true;
        uint8 RefType = 0;
        uint32 RefId = 0;
        uint32 SpellId = 0;
        float CostS = -1.0f;
        std::string Title;
        std::string ContentKey;
        uint32 TaxiSrcNode = 0;
        uint32 TaxiDstNode = 0;
        bool HasTaxiNodes = false;
        uint32 GossipMenuId = 0;
        uint32 GossipOptionId = 0;
        bool HasGossip = false;
        bool WalkPortal = false;
        uint32 SrcNode = UINT32_MAX;
        uint32 DstNode = UINT32_MAX;
    };
    struct PlannerNode { uint32 Map = 0; float X = 0, Y = 0, Z = 0; };
    void LoadPlanner();
    uint32 PlannerNodeFor(uint32 map, float x, float y, float z);
    bool EdgeUsable(Player* bot, PlannerEdge const& edge) const;
    float EdgeSeconds(Player* bot, PlannerEdge const& edge, bool reverse, float runSpeed) const;
    bool HasPlannerExecutor(PlannerEdge const& e) const;
    bool _plannerOn = false;        // Bot.Travel.Planner, read once at Load (not hot-reloaded)
    uint32 _plannerRefused = 0;     // edges loaded but not traversable (no executor yet)
    uint32 _plannerMalformed = 0;
    std::vector<PlannerEdge> _plannerEdges;
    /// Static adjacency: node -> edge indexes leaving it (forward, or backward for two_way); instant edges apart.
    struct PlannerOut { uint32 Edge; bool Reverse; };
    std::vector<std::vector<PlannerOut>> _plannerOut;
    std::vector<uint32> _plannerInstant;
    std::unordered_map<uint32, std::vector<uint32>> _plannerByMap;
    struct PlanCacheEntry { uint32 ExpiresMs = 0; bool Found = false; float Total = 0.0f; std::vector<PlanHop> Hops; };
    mutable std::map<std::tuple<uint64, uint32, int32, int32>, PlanCacheEntry> _planCache;
    mutable std::unordered_map<ObjectGuid, std::unordered_map<uint32, uint32>> _badHops;   // bot -> edge -> until ms
    // Item 748: banned content keys (bot_travel_edge_defect.banned = 1) and the derived per-edge snapshot.
    std::unordered_set<std::string> _bannedKeys;
    std::shared_ptr<BanSnapshot const> _bans;
    void LoadTravelBans();
    void RebuildBansLocked();                           // _stateMutex held
    void FillPlanHop(PlannerEdge const& e, bool reverse, PlanHop& h) const;
    std::vector<PlannerNode> _plannerNodes;

    bool _loaded = false;
};

#define sBotTravelMgr BotTravelMgr::instance()

#endif // TRINITYCORE_BOT_TRAVEL_MGR_H
