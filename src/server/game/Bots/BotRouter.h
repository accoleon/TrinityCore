/*
 * BotRouter core.
 * PlayerState (the live Player*), the LibRover node/link model built from the compiled
 * bot_travel_edge rows and the walk-graph side tables, the walk link rules (Node:CanWalkTo /
 * DoLinkage / AddNode), a Dijkstra search and the portal/walk link costs of the 'librover' pricing mode.
 * Every questing trip is planned here and executed hop by hop by BotTravelMgr::UpdateTrip, and the
 * travel reachability questions are answered by Reach().
 */
#ifndef TRINITYCORE_BOT_ROUTER_H
#define TRINITYCORE_BOT_ROUTER_H

#include "Define.h"
#include <future>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Player;
struct BotTravelPlanHop;

/// UiMap: 0 = derive it (DB2 GetUiMapPosition with areaId 0, else the nearest node); non-zero = given (a guide step's loc_uimap).
struct BotRouterPos { uint32 Map = 0; float X = 0, Y = 0, Z = 0; uint32 UiMap = 0; };

struct BotRouterConfig
{
    bool ForceDirect = false;
    float PathfindingComfort = 0.0f;
    bool AvoidHighlevelZones = true;
    bool PreferTaxi = false;
    bool UseSpells = true;      // LibRover use_spells: false drops the kind-8 (spell) edges
    bool CanFly = false;        // the bot can fly (forcedirect picks fly over walk when the start zone is flyable)
    /// Step overrides (|travelcfg `field=0|1`, GetCFG precedence: step override, then this struct).
    /// Only forcedirect and use_spells act now; the rest wait for cost terms and executors.
    std::map<std::string, int> Override;
    /// Parses "a=1,b=0" into Override and applies forcedirect / use_spells.
    void ApplyTravelCfg(std::string const& cfg, bool noTravel);
};

struct BotRouterHop
{
    std::string Kind;           // walk | fly | portal
    std::string ContentKey;     // empty = null
    std::string Title;
    BotRouterPos Src, Dst;
    double CostS = 0.0;
    uint32 EdgeId = 0;          // bot_travel_edge.id of a portal hop (0 = walk / fly)
    bool Reverse = false;       // the hop used the edge dst->src
};

struct BotRouterResult
{
    bool Found = false;
    double TotalS = 0.0;
    std::vector<BotRouterHop> Hops;
    uint32 Expanded = 0;
    uint32 FromUiMap = 0;                   // the UiMaps Plan resolved for its start and end node
    uint32 ToUiMap = 0;
    uint32 Links = 0;                       // implicit-link checks made (CanLink calls, or precomputed entries tried)
    // The navmesh island rule (a walk link between two floors of one place is dropped). Searches = island
    // floods run; Dropped = walk links it cut; Shaped = the start is on such an island, a link was cut and the plan uses a
    // same-map portal hop (the exit-object branch leaves such a plan alone).
    uint32 IslandSearches = 0;
    uint32 IslandDropped = 0;
    bool IslandStart = false;               // the start's island is complete and holds a same-map portal endpoint
    bool IslandEnd = false;
    bool IslandShaped = false;
};

class TC_GAME_API BotRouter
{
public:
    static BotRouter* instance();

    /// Loads the tables at startup (Plan() loads lazily regardless).
    /// Reads the travel tables and the entrances' terrain on a thread; Load() waits for it. The terrain manager and the vmaps load
    /// without a lock, so no other thread may read terrain between the two calls.
    void StartLoad();
    void Load();
    bool EnsureLoaded();
    /// The UiMap Plan() would use for a position / the continent of a UiMap (the shadow line reports both).
    uint32 UiMapOf(BotRouterPos const& p) { return EnsureLoaded() ? ResolveUiMap(p) : p.UiMap; }
    /// The UiMap a plan starts from: the one of the area \a bot stands in, else of its position's box.
    uint32 UiMapOf(Player const* bot);
    uint32 ContinentOfUiMap(uint32 uiMap) const { return ContinentOf(uiMap); }

    /// \a reference selects the per-pair CanLink scan over _byMap with no gate memo (the parity command's reference path).
    BotRouterResult Plan(Player* bot, BotRouterPos const& from, BotRouterPos const& to, BotRouterConfig const& cfg, bool reference = false);

    /// One `.bots router parity` request: the bot and the destination the way Reach takes them.
    struct ParityTarget
    {
        Player* Bot = nullptr;
        uint32 Map = 0; float X = 0, Y = 0, Z = 0; uint32 UiMap = 0;
        std::string TravelCfg; bool HasTravelCfg = false; bool NoTravel = false;
        char const* Source = "";            // "trip" | "step"
    };
    /// Plans every target both ways; returns one line per target and the summary line, emits Travel.plan.parity.
    std::vector<std::string> Parity(std::vector<ParityTarget> const& targets);
    /// The one request builder. From the bot's position to (map, x, y, z); \a uiMap 0 = derive it;
    /// CanFly = BotTravelMgr::CanFlyByTravel (Skyriding Basics known, or expert riding 225); a guide step's |travelcfg and |notravel when given.
    BotRouterResult Reach(Player* bot, uint32 map, float x, float y, float z, uint32 uiMap = 0,
        std::string const* travelCfg = nullptr, bool noTravel = false);

    static std::string RouteJson(std::string const& label, BotRouterResult const& r);

    /// The executor's view of a planned edge hop (BotRouterHop::EdgeId, used dst->src when \a reverse); false when
    /// the edge is not one the router loaded.
    bool GetHop(uint32 edgeId, bool reverse, BotTravelPlanHop& hop) const;

    /// True when a loaded edge leaves \a mapId - a link (a row's own direction, or the reverse of a
    /// two-way row the router walks back) from a node on the map to a node on another map. True when the
    /// router could not load: an unknown graph counts as "has an exit", so the caller drops the cursor as before.
    /// With \a bot, a spell or item teleport (kind 8/9, cast from any map) the bot can use now that lands on another
    /// map counts as an exit too, as Plan links it from the bot's start.
    bool MapHasExit(uint32 mapId, Player* bot = nullptr);

    /// The first loaded entrance (a kind 10 edge with a source) into \a instanceMap: \a src where it is entered from,
    /// \a dst where it lands. False when the router knows none.
    bool DungeonEntrance(uint32 instanceMap, WorldLocation& src, WorldLocation& dst, std::string* node = nullptr);
    /// Where \a bot stands outside \a instanceMap to take the first loaded edge of any kind into it (a door, a creature that
    /// takes a player on a quest in). False when the router knows no way in from another map.
    bool WayIn(Player const* bot, uint32 instanceMap, WorldLocation& src);

    /// The RefType of a kind 10 edge built from a static server-side areatrigger spawn (RefId = its SpawnId), and the
    /// edge id base above every bot_travel_edge id (the edge's id is the base + the spawn id).
    static constexpr uint8 AT_SPAWN_REF_TYPE = 6;
    static constexpr uint32 AT_SPAWN_EDGE_BASE = 0x70000000;

private:
    BotRouter() = default;

    enum NodeType : uint8 { NT_NORMAL, NT_START, NT_END };
    struct Link { uint32 To; bool Portal; uint32 Edge; float Cost; bool Reverse; };   // Edge: index in _edges, or UINT32_MAX
    struct Node
    {
        uint32 UiMap = 0;
        uint32 Continent = 0;
        uint32 Map = 0;
        float X = 0, Y = 0, Z = 0;
        NodeType Type = NT_NORMAL;
        int32 Region = -1;
        bool Dark = false;
        bool Indoors = false;
        int32 Border = -1;          // partner node of a border/floor crossing, -1 none, -2 several
        bool BorderMeta = false;    // this node owns the link towards its partner
        bool NoWalk = false;        // node exists only as a portal/taxi anchor
        std::vector<Link> Out;
    };
    struct EdgeRow
    {
        uint32 Id; uint8 Kind; uint8 Faction; bool HasGate; uint32 Gate; float Cost; bool HasCost;
        std::string Title, ContentKey;
        // The per-bot usability inputs of kinds 11 (both taxi nodes known), 9 (item held, its spell ready)
        // and 8 (spell known and ready).
        int32 TaxiSrc = 0, TaxiDst = 0;
        uint32 RefId = 0, SpellId = 0;
        uint32 DstMap = 0;              // kind 10: the instance map Map::PlayerCannotEnter is asked about
        uint32 DstNode = UINT32_MAX;    // kinds 8/9: the instant edge's landing node (linked from the start node)
        uint32 SrcNode = UINT32_MAX;    // a server-side areatrigger entrance's source node (DungeonEntrance's report)
        // What the executor runs the edge with (GetHop).
        bool HasSrc = false, HasSrcZ = true, HasDstZ = true, HasGossip = false, WalkPortal = false, MapCrossing = false;
        WorldLocation Src, Dst;
        uint8 RefType = 0;
        uint32 GossipMenuId = 0, GossipOptionId = 0;
        std::string SrcLine;
    };
    struct Region
    {
        std::string Name; uint32 CenterUiMap = 0; float CX = 0, CY = 0, Radius = 0;
        bool HasCenter = false, HasZoneMatch = false;
        int Indoors = -1; bool Dark = false;
        std::vector<uint32> GreenBorders;
    };
    struct GreenBorder { uint32 A, B; bool TwoWay; bool HasGate; uint32 Gate; };
    struct Wall { uint32 UiMap; std::vector<std::pair<float, float>> Pts; bool Loop; bool HasGate; uint32 Gate; };
    struct ZoneMeta { bool Dark = false; bool Flyable = true; std::unordered_set<uint32> Ms; };

    bool LoadTables();
    uint32 AddNode(Node n);
    void LoadAreaTriggerEntrances();
    int32 RegionOf(Node const& n, std::string const& tag) const;
    uint32 UiMapNear(uint32 map, float x, float y) const;
    uint32 ResolveUiMap(BotRouterPos const& p, Player const* bot = nullptr) const;
    bool UiMapLinks(uint32 map, uint32 uiMap) const;
    uint32 NodelessToParent(uint32 map, uint32 uiMap) const;
    void BuildGreenPairs();
    /// Per-plan state: the bot, the path (reference = old scans, no memo) and the gate memo (a local, never a member).
    struct PlanCtx
    {
        Player* Bot = nullptr;
        bool Reference = false;
        uint32 Links = 0;
        std::unordered_map<uint32, bool> Memo;
    };
    /// A precomputed implicit walk link u -> To between persistent nodes. Mode 0 static; 1 open unless a gate of the
    /// walls that cross it is open; 2 open only when a gate of the green borders that join its UiMaps is open.
    struct ImplicitLink { uint32 To; float Cost; uint32 GateFirst; uint8 Mode; uint8 GateCount; };
    struct GateRef { bool Has; uint32 Gate; };
    void BuildImplicitLinks();
    bool LinkOpen(PlanCtx& cx, ImplicitLink const& l) const;
    bool StaticLink(Node const& a, uint32 ai, Node const& b, uint32 bi, ImplicitLink& out, std::vector<uint32>& gates) const;
    bool CanCrossGreen(PlanCtx& cx, uint32 a, uint32 b) const;
    bool Walled(PlanCtx& cx, Node const& a, Node const& b) const;
    bool CanLink(PlanCtx& cx, Node const& a, uint32 ai, Node const& b, uint32 bi) const;
    bool InstanceMapLink(Node const& a, Node const& b) const;
    bool GateOk(PlanCtx& cx, bool has, uint32 gate) const;
    bool RestOfLink(Node const& a, Node const& b) const;

    std::future<bool> _tables;              // StartLoad's result, taken by EnsureLoaded
    std::string _error;                     // why LoadTables failed
    bool _loaded = false;
    bool _loadFailed = false;
    uint32 _skippedEdges = 0;
    uint32 _closedCrossings = 0;        // border / floor crossings between two maps with no bot_travel_map_crossing row
    std::vector<uint32> _instant;       // edge indexes of kinds 8/9 (no source: usable from the start node)
    std::map<uint8, uint32> _loadedByKind;
    bool EdgeUsableFor(Player* bot, EdgeRow const& e) const;
    std::vector<Node> _nodes;           // persistent nodes (edge endpoints)
    std::vector<EdgeRow> _edges;
    std::vector<Region> _regions;
    std::vector<GreenBorder> _green;
    std::vector<Wall> _walls;
    std::unordered_map<uint32, ZoneMeta> _zone;
    std::unordered_map<uint32, uint32> _uiContinent;   // bot_travel_uimap: uimap -> continent
    uint32 ContinentOf(uint32 uiMap) const;
    std::unordered_map<uint32, std::vector<uint32>> _byMap;
    std::unordered_map<uint32, std::vector<uint32>> _portalNodes;      // per map, the persistent nodes that end a same-map portal-like edge
    std::vector<std::vector<ImplicitLink>> _links;                      // per persistent node, in _byMap order
    std::vector<uint32> _linkGates;
    std::unordered_map<uint64, std::vector<GateRef>> _greenByPair;     // (A<<32|B) -> rows, TwoWay reverse included
    std::unordered_map<uint32, std::vector<uint32>> _wallsByUi;        // UiMap -> indexes in _walls
    uint64 _linkCount = 0, _linkBytes = 0; uint32 _linkBuildMs = 0;
};

#define sBotRouter BotRouter::instance()

#endif
