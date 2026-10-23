/*
 * Item 688 (S1a of the LibRover C++ port, docs/librover-port.md): BotRouter core.
 * PlayerState (the live Player*), the LibRover node/link model built from the compiled
 * bot_travel_edge rows and the item 701 walk-graph side tables, the walk link rules (Node:CanWalkTo /
 * DoLinkage / AddNode), a Dijkstra search and the portal/walk link costs of the 'librover' pricing mode.
 * Gated by Bot.Travel.Router (default 0); with it 1 every questing trip is planned here and executed hop by hop by
 * BotQuestMgr::UpdateRoutedPlan (item 751), and the travel reachability questions are answered by Reach().
 */
#ifndef TRINITYCORE_BOT_ROUTER_H
#define TRINITYCORE_BOT_ROUTER_H

#include "BotTravelMgr.h"
#include "Define.h"
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Player;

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
    /// Only forcedirect and use_spells act now; the rest wait for items 747/748 (cost terms, executors).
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
};

class TC_GAME_API BotRouter
{
public:
    static BotRouter* instance();

    /// Reads Bot.Travel.Router; loads the tables when it is 1 (Plan() loads lazily regardless).
    void Load();
    bool Enabled() const { return _flag; }
    bool EnsureLoaded();
    /// The UiMap Plan() would use for a position / the continent of a UiMap (the shadow line reports both).
    uint32 UiMapOf(BotRouterPos const& p) { return EnsureLoaded() ? ResolveUiMap(p) : p.UiMap; }
    uint32 ContinentOfUiMap(uint32 uiMap) const { return ContinentOf(uiMap); }

    BotRouterResult Plan(Player* bot, BotRouterPos const& from, BotRouterPos const& to, BotRouterConfig const& cfg);
    /// Item 751: the one request builder. From the bot's position to (map, x, y, z); \a uiMap 0 = derive it;
    /// CanFly = expert riding (225) or better; a guide step's |travelcfg and |notravel when given.
    BotRouterResult Reach(Player* bot, uint32 map, float x, float y, float z, uint32 uiMap = 0,
        std::string const* travelCfg = nullptr, bool noTravel = false);

    static std::string RouteJson(std::string const& label, BotRouterResult const& r);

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
        // Item 751: the per-bot usability inputs of kinds 11 (both taxi nodes known), 9 (item held, its spell ready)
        // and 8 (spell known and ready).
        int32 TaxiSrc = 0, TaxiDst = 0;
        uint32 RefId = 0, SpellId = 0;
        uint32 DstMap = 0;              // kind 10: the instance map Map::PlayerCannotEnter is asked about
        uint32 DstNode = UINT32_MAX;    // kinds 8/9: the instant edge's landing node (linked from the start node)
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

    bool LoadTables(std::string& error);
    uint32 AddNode(Node n);
    int32 RegionOf(Node const& n, std::string const& tag) const;
    uint32 UiMapNear(uint32 map, float x, float y) const;
    uint32 ResolveUiMap(BotRouterPos const& p) const;
    bool CanCrossGreen(Player* bot, uint32 a, uint32 b) const;
    bool Walled(Player* bot, Node const& a, Node const& b) const;
    bool CanLink(Player* bot, Node const& a, uint32 ai, Node const& b, uint32 bi) const;
    bool GateOk(Player* bot, bool has, uint32 gate) const;

    bool _flag = false;
    bool _loaded = false;
    bool _loadFailed = false;
    uint32 _skippedEdges = 0;
    std::vector<uint32> _instant;       // item 751: edge indexes of kinds 8/9 (no source: usable from the start node)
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
};

#define sBotRouter BotRouter::instance()

#endif
