/*
 * Item 688 (S1a of the LibRover C++ port, docs/librover-port.md): BotRouter core.
 * PlayerState (live Player* or a case profile), the LibRover node/link model built from the compiled
 * bot_travel_edge rows and the item 701 walk-graph side tables, the walk link rules (Node:CanWalkTo /
 * DoLinkage / AddNode), a Dijkstra search and the portal/walk link costs of the 'librover' pricing mode.
 * Gated by Bot.Travel.Router (default 0); nothing calls the router but `.bots travel plan <case-file>`.
 */
#ifndef TRINITYCORE_BOT_ROUTER_H
#define TRINITYCORE_BOT_ROUTER_H

#include "BotTravelMgr.h"
#include "Define.h"
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Player;

/// Every read of player/world state the router and the gate conditions make (port doc section 4a).
class TC_GAME_API BotPlayerState
{
public:
    virtual ~BotPlayerState() = default;
    virtual uint32 Level() const = 0;
    virtual bool IsAlliance() const = 0;
    virtual uint32 ClassId() const = 0;
    virtual uint32 RaceId() const = 0;
    virtual bool SpellKnown(uint32 spell) const = 0;
    virtual bool HasAchievement(uint32 id) const = 0;
    virtual bool HasAura(uint32 spell) const = 0;
    virtual bool QuestDone(uint32 quest) const = 0;
    virtual bool QuestActive(uint32 quest) const = 0;
    virtual bool InPhase(uint32 phase) const = 0;
    virtual int64 ChromieTime() const = 0;
    virtual bool GameEventActive(uint16 event) const = 0;
    virtual bool Indoors() const = 0;
};

class TC_GAME_API BotPlayerStateLive final : public BotPlayerState
{
public:
    explicit BotPlayerStateLive(Player* p) : _p(p) { }
    uint32 Level() const override;
    bool IsAlliance() const override;
    uint32 ClassId() const override;
    uint32 RaceId() const override;
    bool SpellKnown(uint32 spell) const override;
    bool HasAchievement(uint32 id) const override;
    bool HasAura(uint32 spell) const override;
    bool QuestDone(uint32 quest) const override;
    bool QuestActive(uint32 quest) const override;
    bool InPhase(uint32 phase) const override;
    int64 ChromieTime() const override;
    bool GameEventActive(uint16 event) const override;
    bool Indoors() const override;
private:
    Player* _p;
};

struct BotRouterPos { uint32 Map = 0; float X = 0, Y = 0, Z = 0; };

struct BotRouterConfig
{
    bool ForceDirect = false;
    float PathfindingComfort = 0.0f;
    bool AvoidHighlevelZones = true;
    bool PreferTaxi = false;
};

/// A case file (tools/librover-harness/schemas/case.schema.json) and the state it implies.
class TC_GAME_API BotPlayerStateProfile final : public BotPlayerState
{
public:
    std::string CaseId;
    BotRouterPos Start, Dest;
    BotRouterConfig Config;
    std::string Pricing = "librover";
    uint32 LevelV = 1;
    bool Alliance = true;
    uint32 ClassV = 0, RaceV = 0;
    std::unordered_set<uint32> Spells, Completed, Active, Auras, Phases, Events;
    std::vector<std::string> EventNames, PhaseNames;

    /// Parse \a text; false and \a error on failure. Event names resolve to game_event ids through the world DB.
    bool Load(std::string const& text, std::string& error);

    uint32 Level() const override { return LevelV; }
    bool IsAlliance() const override { return Alliance; }
    uint32 ClassId() const override { return ClassV; }
    uint32 RaceId() const override { return RaceV; }
    bool SpellKnown(uint32 s) const override { return Spells.count(s) != 0; }
    bool HasAchievement(uint32) const override { return false; }
    bool HasAura(uint32 s) const override { return Auras.count(s) != 0; }
    bool QuestDone(uint32 q) const override { return Completed.count(q) != 0; }
    bool QuestActive(uint32 q) const override { return Active.count(q) != 0; }
    bool InPhase(uint32 p) const override { return Phases.count(p) != 0; }
    int64 ChromieTime() const override { return 0; }
    bool GameEventActive(uint16 e) const override { return Events.count(e) != 0; }
    bool Indoors() const override { return false; }
};

struct BotRouterHop
{
    std::string Kind;           // walk | fly | portal
    std::string ContentKey;     // empty = null
    std::string Title;
    BotRouterPos Src, Dst;
    double CostS = 0.0;
};

struct BotRouterResult
{
    bool Found = false;
    double TotalS = 0.0;
    std::vector<BotRouterHop> Hops;
    uint32 Expanded = 0;
};

class TC_GAME_API BotRouter
{
public:
    static BotRouter* instance();

    /// Reads Bot.Travel.Router; loads the tables when it is 1 (the plan command loads lazily regardless).
    void Load();
    bool Enabled() const { return _flag; }
    bool EnsureLoaded();

    BotRouterResult Plan(BotPlayerState const& state, BotRouterPos const& from, BotRouterPos const& to, BotRouterConfig const& cfg);
    /// `.bots travel plan <file>`: case file -> one `BotRouter route <json>` Server.log line. False and \a error on failure.
    bool PlanCaseFile(std::string const& path, std::string& summary, std::string& error);

    static std::string RouteJson(std::string const& caseId, BotRouterResult const& r);

private:
    BotRouter() = default;

    enum NodeType : uint8 { NT_NORMAL, NT_START, NT_END };
    struct Link { uint32 To; bool Portal; uint32 Edge; float Cost; };   // Edge: index in _edges, or UINT32_MAX
    struct Node
    {
        uint32 UiMap = 0;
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
    bool CanCrossGreen(BotPlayerState const& st, uint32 a, uint32 b) const;
    bool Walled(BotPlayerState const& st, Node const& a, Node const& b) const;
    bool CanLink(BotPlayerState const& st, Node const& a, uint32 ai, Node const& b, uint32 bi) const;
    bool GateOk(BotPlayerState const& st, bool has, uint32 gate) const;

    bool _flag = false;
    bool _loaded = false;
    bool _loadFailed = false;
    std::vector<Node> _nodes;           // persistent nodes (edge endpoints)
    std::vector<EdgeRow> _edges;
    std::vector<Region> _regions;
    std::vector<GreenBorder> _green;
    std::vector<Wall> _walls;
    std::unordered_map<uint32, ZoneMeta> _zone;
    std::unordered_map<uint32, BotTravelGateNode> _gates;
    std::unordered_map<uint32, std::vector<uint32>> _byMap;
};

#define sBotRouter BotRouter::instance()

#endif
