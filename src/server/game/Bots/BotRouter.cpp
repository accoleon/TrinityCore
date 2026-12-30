/*
 * BotRouter core. See BotRouter.h and docs/librover-port.md.
 * Engine sources (E: = Libs/LibRover-1.0): Node.lua:135 DoLinkage, :413 CanWalkTo, LibRover-1.0.lua:552 AddNode,
 * :3088 StepPath, :3396-3640 link costs, :148-164 constants.
 */
#include "BotRouter.h"
#include "BotEventLog.h"
#include "BotGuideCondition.h"
#include "BotTravelMgr.h"
#include "AchievementMgr.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameEventMgr.h"
#include "Config.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Map.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "TerrainMgr.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <queue>
#include <sstream>

// ---- a small JSON reader (case files and the walk-graph side-table columns) -----------------------------------------
namespace
{
    struct J
    {
        enum T { Null, Bool, Num, Str, Arr, Obj } t = Null;
        double n = 0;
        bool b = false;
        std::string s;
        std::vector<J> a;
        std::vector<std::string> ok_;
        std::vector<J> ov;
        J const* Get(char const* k) const
        {
            for (size_t i = 0; i < ok_.size(); ++i) if (ok_[i] == k) return &ov[i];
            return nullptr;
        }
        double Num_(char const* k, double d = 0) const { J const* v = Get(k); return v && v->t == Num ? v->n : d; }
        bool Bool_(char const* k, bool d = false) const { J const* v = Get(k); return v ? (v->t == Bool ? v->b : (v->t == Num ? v->n != 0 : d)) : d; }
        std::string Str_(char const* k) const { J const* v = Get(k); return v && v->t == Str ? v->s : std::string(); }
    };

    struct JP
    {
        std::string const& s;
        size_t i = 0;
        bool ok = true;
        explicit JP(std::string const& str) : s(str) { }
        void Ws() { while (i < s.size() && isspace(uint8(s[i]))) ++i; }
        J Parse()
        {
            Ws();
            J v;
            if (i >= s.size()) { ok = false; return v; }
            char c = s[i];
            if (c == '{')
            {
                ++i; v.t = J::Obj; Ws();
                if (i < s.size() && s[i] == '}') { ++i; return v; }
                while (ok)
                {
                    Ws();
                    J k = Parse();
                    if (!ok || k.t != J::Str) { ok = false; break; }
                    Ws();
                    if (i >= s.size() || s[i] != ':') { ok = false; break; }
                    ++i;
                    J val = Parse();
                    v.ok_.push_back(k.s); v.ov.push_back(std::move(val));
                    Ws();
                    if (i < s.size() && s[i] == ',') { ++i; continue; }
                    if (i < s.size() && s[i] == '}') { ++i; break; }
                    ok = false;
                }
            }
            else if (c == '[')
            {
                ++i; v.t = J::Arr; Ws();
                if (i < s.size() && s[i] == ']') { ++i; return v; }
                while (ok)
                {
                    v.a.push_back(Parse());
                    Ws();
                    if (i < s.size() && s[i] == ',') { ++i; continue; }
                    if (i < s.size() && s[i] == ']') { ++i; break; }
                    ok = false;
                }
            }
            else if (c == '"')
            {
                ++i; v.t = J::Str;
                while (i < s.size() && s[i] != '"')
                {
                    if (s[i] == '\\' && i + 1 < s.size())
                    {
                        ++i;
                        char e = s[i];
                        v.s += e == 'n' ? '\n' : e == 't' ? '\t' : e;
                        if (e == 'u') i += 4;
                    }
                    else
                        v.s += s[i];
                    ++i;
                }
                if (i >= s.size()) ok = false; else ++i;
            }
            else if (s.compare(i, 4, "true") == 0) { v.t = J::Bool; v.b = true; i += 4; }
            else if (s.compare(i, 5, "false") == 0) { v.t = J::Bool; v.b = false; i += 5; }
            else if (s.compare(i, 4, "null") == 0) { i += 4; }
            else
            {
                size_t j = i;
                while (j < s.size() && (isdigit(uint8(s[j])) || s[j] == '-' || s[j] == '+' || s[j] == '.' || s[j] == 'e' || s[j] == 'E')) ++j;
                if (j == i) { ok = false; return v; }
                v.t = J::Num; v.n = atof(s.substr(i, j - i).c_str()); i = j;
            }
            return v;
        }
    };

    bool ParseJson(std::string const& text, J& out)
    {
        JP p(text);
        out = p.Parse();
        return p.ok;
    }

    std::string JStr(std::string const& in)
    {
        std::string o = "\"";
        for (char c : in)
        {
            if (c == '"' || c == '\\') { o += '\\'; o += c; }
            else if (uint8(c) < 0x20) o += ' ';
            else o += c;
        }
        return o + "\"";
    }

    std::string Num(double v)
    {
        if (!std::isfinite(v)) v = 0;
        return Trinity::StringFormat("{:.4f}", v);
    }

    double Num0(Field const& f) { return f.IsNull() ? 0.0 : atof(f.GetCString()); }
    std::string Str0(Field const& f) { return f.IsNull() ? std::string() : std::string(f.GetCString()); }

    constexpr float BASE_MOVEMENT_SPEED = 7.0f;     // E:LibRover-1.0.lua BASE_MOVEMENT_SPEED (harness stub: 7)
    constexpr float COSTMOD_WALK = 1.2f;            // E:LibRover-1.0.lua:164
    constexpr float COST_FORCED = -1000000.0f;      // E:LibRover-1.0.lua:129/154, guaranteed best
    constexpr float COST_PORTAL = 10.0f;            // E:LibRover-1.0.lua:148
    constexpr float SHORT_TRIP_YD = 500.0f;             // on one map, a trip a player walks
    constexpr double COST_SHORT_TRIP_TELEPORT = 120.0;  // added to a spell or item teleport on such a trip
    constexpr float WALK_RUNSPEED = 1.0f;           // maxspeedinzone default run (E:LibRover-1.0.lua:4754)

    constexpr float ISLAND_RULE_YD = 150.0f;        // A same-map portal endpoint this near starts the island rule
    constexpr uint32 ISLAND_RULE_POLYS = 4096;      // its flood budget (BotTravelMgr's ISLAND_QUICK_NODES)
    float Dist2D(float ax, float ay, float bx, float by) { return std::sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
}

// ---- the router -----------------------------------------------------------------------------------------------------
BotRouter* BotRouter::instance()
{
    static BotRouter inst;
    return &inst;
}

void BotRouter::StartLoad()
{
    _tables = std::async(std::launch::async, [this] { return LoadTables(); });
}

void BotRouter::Load()
{
    EnsureLoaded();
}

bool BotRouter::GetHop(uint32 edgeId, bool reverse, BotTravelMgr::PlanHop& h) const
{
    // _edges is in id order (LoadTables reads ORDER BY id).
    auto itr = std::lower_bound(_edges.begin(), _edges.end(), edgeId, [](EdgeRow const& e, uint32 id) { return e.Id < id; });
    if (itr == _edges.end() || itr->Id != edgeId)
        return false;
    EdgeRow const& e = *itr;
    // A negative id is a node the compiler could not resolve; a node must exist in TaxiNodes.db2 to index a taximask.
    bool const taxi = e.TaxiSrc > 0 && e.TaxiDst > 0 && sTaxiNodesStore.LookupEntry(uint32(e.TaxiSrc)) && sTaxiNodesStore.LookupEntry(uint32(e.TaxiDst));
    uint32 const taxiSrc = taxi ? uint32(e.TaxiSrc) : 0, taxiDst = taxi ? uint32(e.TaxiDst) : 0;
    h = BotTravelMgr::PlanHop();
    h.EdgeId = e.Id; h.Reverse = reverse; h.Kind = e.Kind; h.HasSrc = e.HasSrc;
    // The z flags follow the ends they describe (a reverse hop's source is the edge's dst).
    h.HasSrcZ = reverse ? e.HasDstZ : e.HasSrcZ; h.HasDstZ = reverse ? e.HasSrcZ : e.HasDstZ;
    h.Src = reverse ? e.Dst : e.Src; h.Dst = reverse ? e.Src : e.Dst;
    h.RefType = e.RefType; h.RefId = e.RefId; h.SpellId = e.SpellId; h.Title = e.Title;
    h.ContentKey = e.ContentKey;
    h.TaxiSrcNode = reverse ? taxiDst : taxiSrc;
    h.TaxiDstNode = reverse ? taxiSrc : taxiDst;
    h.HasGossip = e.HasGossip; h.GossipMenuId = e.GossipMenuId; h.GossipOptionId = e.GossipOptionId;
    h.WalkPortal = e.WalkPortal;
    h.MapCrossing = e.MapCrossing;
    h.SrcLine = e.SrcLine;
    return true;
}

bool BotRouter::MapHasExit(uint32 mapId, Player* bot)
{
    if (!EnsureLoaded())
        return true;
    for (Node const& n : _nodes)
    {
        if (n.Map != mapId)
            continue;
        for (Link const& l : n.Out)
            if (l.To < _nodes.size() && _nodes[l.To].Map != mapId)
                return true;
    }
    // A spell or item teleport (kinds 8/9) is cast where the bot stands, so Plan links it from any map
    // (the start node); one the bot can use now, landing on another map, is an exit too.
    if (bot)
    {
        PlanCtx cx;
        cx.Bot = bot;
        for (uint32 ei : _instant)
        {
            EdgeRow const& e = _edges[ei];
            if (e.DstNode == UINT32_MAX || _nodes[e.DstNode].Map == mapId)
                continue;
            if ((e.Faction == 1 && bot->GetTeamId() != TEAM_ALLIANCE) || (e.Faction == 2 && bot->GetTeamId() == TEAM_ALLIANCE))
                continue;
            if (GateOk(cx, e.HasGate, e.Gate) && EdgeUsableFor(bot, e))
                return true;
        }
    }
    return false;
}

bool BotRouter::EnsureLoaded()
{
    if (_loaded)
        return true;
    if (_loadFailed)
        return false;
    uint32 const t0 = getMSTime();
    if (!(_tables.valid() ? _tables.get() : LoadTables()))
    {
        _loadFailed = true;
        TC_LOG_ERROR("server.worldserver", "BotRouter: load failed: {}", _error);
        return false;
    }
    _loaded = true;
    // Gate_id is a bot_condition cond_id (owner 'travel'); a gate with no rows keeps its edge closed.
    uint32 gatedEdges = 0, gatedGreen = 0, gatedWalls = 0, gatesMissing = 0;
    std::unordered_set<uint32> gateIds;
    auto countGate = [&](bool has, uint32 gate, uint32& n)
    {
        if (!has)
            return;
        ++n;
        if (gateIds.insert(gate).second && !FindBotCondition(BotConditionOwner::Travel, gate))
            ++gatesMissing;
    };
    for (EdgeRow const& e : _edges) countGate(e.HasGate, e.Gate, gatedEdges);
    for (GreenBorder const& g : _green) countGate(g.HasGate, g.Gate, gatedGreen);
    for (Wall const& w : _walls) countGate(w.HasGate, w.Gate, gatedWalls);
    std::string byKind;
    for (auto const& [kind, n] : _loadedByKind)
        byKind += (byKind.empty() ? "" : " ") + std::to_string(uint32(kind)) + ":" + std::to_string(n);
    TC_LOG_INFO("server.worldserver", "BotRouter: loaded {} node(s) from {} edge(s), {} region(s), {} green border(s), {} wall(s), {} zone meta, gated: {} edge(s) {} green border(s) {} wall(s) over {} bot_condition gate(s) ({} missing: closed), {} uimap continent(s), {} edge(s) skipped (no executor), {} border(s) between two maps closed (no crossing), by kind [{}] in {} ms; implicit links: {} precomputed in {} ms, ~{} KiB",
        _nodes.size(), _edges.size(), _regions.size(), _green.size(), _walls.size(), _zone.size(), gatedEdges, gatedGreen, gatedWalls, gateIds.size(), gatesMissing, _uiContinent.size(), _skippedEdges, _closedCrossings, byKind, getMSTimeDiff(t0, getMSTime()), _linkCount, _linkBuildMs, _linkBytes / 1024);
    return true;
}

static uint32 UiMapFromAreaChain(uint32 areaId, BotRouterPos const& p);

// A dungeon or raid entrance with no client AreaTrigger.db2 row is a static server-side areatrigger spawn (`areatrigger`)
// whose template's TELEPORT action (areatrigger_template_actions ActionType 2) ports the entering unit to a
// world_safe_locs point on the instance map (AreaTrigger::DoActions). bot_travel_edge holds only the compiled LibRover
// rows, so each such spawn on an open-world map becomes a kind 10 edge here: source = the spawn's centre, destination =
// the safe location, RefType AT_SPAWN_REF_TYPE with RefId = the spawn id (the executor walks into the spawn's shape).
void BotRouter::LoadAreaTriggerEntrances()
{
    QueryResult r = WorldDatabase.Query(
        "SELECT CAST(a.SpawnId AS CHAR), CAST(a.MapId AS CHAR), CAST(a.PosX AS CHAR), CAST(a.PosY AS CHAR), CAST(a.PosZ AS CHAR), "
        "CAST(w.ID AS CHAR), CAST(w.MapID AS CHAR), CAST(w.LocX AS CHAR), CAST(w.LocY AS CHAR), CAST(w.LocZ AS CHAR), CAST(a.Comment AS CHAR) "
        "FROM areatrigger a "
        "JOIN areatrigger_create_properties cp ON cp.Id = a.AreaTriggerCreatePropertiesId AND cp.IsCustom = a.IsCustom "
        "JOIN areatrigger_template_actions act ON act.AreaTriggerId = cp.AreaTriggerId AND act.IsCustom = cp.IsAreatriggerCustom "
        "JOIN world_safe_locs w ON w.ID = act.ActionParam "
        "WHERE act.ActionType = 2 AND w.MapID <> a.MapId ORDER BY a.SpawnId");
    if (!r)
        return;
    uint32 added = 0;
    // The terrain manager keeps no terrain alive by itself, and a terrain drops its grids with it: held here, a map with many
    // entrances is built once and a grid is read once.
    std::unordered_map<uint32, std::shared_ptr<TerrainInfo>> terrains;
    do
    {
        Field* f = r->Fetch();
        uint32 const spawnId = uint32(Num0(f[0]));
        uint32 const srcMap = uint32(Num0(f[1]));
        uint32 const dstMap = uint32(Num0(f[6]));
        MapEntry const* const src = sMapStore.LookupEntry(srcMap);
        MapEntry const* const dst = sMapStore.LookupEntry(dstMap);
        if (!src || !dst || src->Instanceable() || !dst->Instanceable())
            continue;
        EdgeRow row;
        row.Id = AT_SPAWN_EDGE_BASE + spawnId;
        row.Kind = 10;
        row.Faction = 0;
        row.HasGate = false;
        row.Gate = 0;
        row.HasCost = false;
        row.Cost = 0.0f;
        row.Title = Str0(f[10]);
        row.RefType = AT_SPAWN_REF_TYPE;
        row.RefId = spawnId;
        row.DstMap = dstMap;
        row.HasSrc = true;
        row.Src = WorldLocation(srcMap, float(Num0(f[2])), float(Num0(f[3])), float(Num0(f[4])));
        row.Dst = WorldLocation(dstMap, float(Num0(f[7])), float(Num0(f[8])), float(Num0(f[9])));
        row.SrcLine = Trinity::StringFormat("areatrigger:{}", spawnId);
        uint32 const ei = uint32(_edges.size());
        _edges.push_back(row);
        ++_loadedByKind[10];

        Node a, b;
        a.Map = srcMap; a.X = row.Src.GetPositionX(); a.Y = row.Src.GetPositionY(); a.Z = row.Src.GetPositionZ();
        // The source's own zone: its area chain, as a bot standing there resolves it. The position-only DB2 answer can
        // be an older zone whose region overlaps (the Den of Nalorakk portal resolves to Eastern Plaguelands 23, the bot
        // walking there to Zul'Aman 2437), and the walk link between the two would never form.
        if (auto const [terrain, first] = terrains.try_emplace(a.Map); first)
            terrain->second = sTerrainMgr.LoadTerrain(a.Map);
        BotRouterPos const srcPos{ a.Map, a.X, a.Y, a.Z, 0 };
        a.UiMap = NodelessToParent(a.Map, UiMapFromAreaChain(sTerrainMgr.GetAreaId(PhasingHandler::GetEmptyPhaseShift(), a.Map, a.X, a.Y, a.Z), srcPos));
        if (!a.UiMap)
            a.UiMap = ResolveUiMap(srcPos);
        b.Map = dstMap; b.X = row.Dst.GetPositionX(); b.Y = row.Dst.GetPositionY(); b.Z = row.Dst.GetPositionZ();
        b.UiMap = ResolveUiMap(BotRouterPos{ b.Map, b.X, b.Y, b.Z, 0 });
        a.Region = RegionOf(a, std::string());
        b.Region = RegionOf(b, std::string());
        uint32 const ai = AddNode(std::move(a));
        uint32 const bi = AddNode(std::move(b));
        _nodes[ai].Out.push_back({ bi, true, ei, 0.0f, false });
        _edges[ei].SrcNode = ai;
        ++added;
    }
    while (r->NextRow());
    TC_LOG_INFO("server.worldserver", "BotRouter: {} dungeon entrance edge(s) from server-side teleport areatrigger spawns", added);
}

bool BotRouter::WayIn(Player const* bot, uint32 instanceMap, WorldLocation& src)
{
    if (!EnsureLoaded())
        return false;
    uint8 const otherFaction = bot->GetTeamId() == TEAM_ALLIANCE ? 2 : 1;
    for (EdgeRow const& e : _edges)
        if (e.HasSrc && e.HasSrcZ && e.Faction != otherFaction && e.Src.GetMapId() != instanceMap && e.Dst.GetMapId() == instanceMap)
        {
            src = e.Src;
            return true;
        }
    return false;
}

bool BotRouter::DungeonEntrance(uint32 instanceMap, WorldLocation& src, WorldLocation& dst, std::string* node)
{
    if (!EnsureLoaded())
        return false;
    for (EdgeRow const& e : _edges)
        if (e.Kind == 10 && e.HasSrc && e.DstMap == instanceMap)
        {
            src = e.Src;
            dst = e.Dst;
            if (node && e.SrcNode < _nodes.size())
            {
                Node const& n = _nodes[e.SrcNode];
                *node = Trinity::StringFormat("edge {} source node uimap {} continent {} region {} dark {} links {}", e.Id, n.UiMap, n.Continent,
                    n.Region, n.Dark, e.SrcNode < _links.size() ? _links[e.SrcNode].size() : 0);
            }
            return true;
        }
    return false;
}

uint32 BotRouter::AddNode(Node n)
{
    uint32 const idx = uint32(_nodes.size());
    _byMap[n.Map].push_back(idx);
    _nodes.push_back(std::move(n));
    return idx;
}

bool BotRouter::LoadTables()
{
    _nodes.clear(); _edges.clear(); _regions.clear(); _green.clear(); _walls.clear(); _zone.clear(); _byMap.clear(); _links.clear(); _linkGates.clear(); _greenByPair.clear(); _wallsByUi.clear(); _uiContinent.clear(); _skippedEdges = 0; _closedCrossings = 0;

    if (QueryResult r = CharacterDatabase.Query("SELECT CAST(id AS CHAR), CAST(name AS CHAR), CAST(center_uimap AS CHAR), CAST(center_x AS CHAR), CAST(center_y AS CHAR), CAST(radius AS CHAR), CAST(zonematch AS CHAR), CAST(indoors AS CHAR), CAST(dark AS CHAR), CAST(greenborders AS CHAR) FROM bot_travel_region ORDER BY id"))
        do
        {
            Field* f = r->Fetch();
            Region g;
            g.Name = Str0(f[1]);
            g.HasCenter = !f[2].IsNull() && !f[3].IsNull();
            g.CenterUiMap = uint32(Num0(f[2]));
            g.CX = float(Num0(f[3])); g.CY = float(Num0(f[4])); g.Radius = float(Num0(f[5]));
            g.HasZoneMatch = !f[6].IsNull() && Str0(f[6]) != "*/*/*/*";
            g.Indoors = f[7].IsNull() ? -1 : int(Num0(f[7]));
            g.Dark = !f[8].IsNull() && Num0(f[8]) != 0;
            J gb;
            if (!f[9].IsNull() && ParseJson(Str0(f[9]), gb) && gb.t == J::Arr)
                for (J const& v : gb.a) if (v.t == J::Num) g.GreenBorders.push_back(uint32(v.n));
            _regions.push_back(std::move(g));
        }
        while (r->NextRow());

    if (QueryResult r = CharacterDatabase.Query("SELECT CAST(uimap_a AS CHAR), CAST(uimap_b AS CHAR), CAST(two_way AS CHAR), CAST(gate_id AS CHAR) FROM bot_travel_greenborder"))
        do
        {
            Field* f = r->Fetch();
            _green.push_back({ uint32(Num0(f[0])), uint32(Num0(f[1])), Num0(f[2]) != 0, !f[3].IsNull(), uint32(Num0(f[3])) });
        }
        while (r->NextRow());

    if (QueryResult r = CharacterDatabase.Query("SELECT CAST(uimap AS CHAR), CAST(points AS CHAR), CAST(is_loop AS CHAR), CAST(gate_id AS CHAR) FROM bot_travel_wall"))
        do
        {
            Field* f = r->Fetch();
            Wall w;
            w.UiMap = uint32(Num0(f[0]));
            w.Loop = Num0(f[2]) != 0;
            w.HasGate = !f[3].IsNull();
            w.Gate = uint32(Num0(f[3]));
            J pts;
            if (ParseJson(Str0(f[1]), pts) && pts.t == J::Arr)
                for (J const& p : pts.a)
                    if (p.t == J::Arr && p.a.size() >= 4)
                        w.Pts.emplace_back(float(p.a[2].n), float(p.a[3].n));    // world x, y
            _walls.push_back(std::move(w));
        }
        while (r->NextRow());

    // E:LibRover GetMapContinent: uimap -> continent (bot_travel_uimap); an unknown uimap is its own continent.
    if (QueryResult r = CharacterDatabase.Query("SELECT CAST(uimap AS CHAR), CAST(continent AS CHAR) FROM bot_travel_uimap"))
        do
        {
            Field* f = r->Fetch();
            _uiContinent[uint32(Num0(f[0]))] = uint32(Num0(f[1]));
        }
        while (r->NextRow());

    if (QueryResult r = CharacterDatabase.Query("SELECT CAST(scope AS CHAR), CAST(uimap AS CHAR), CAST(dark AS CHAR), CAST(flyable AS CHAR), CAST(ms AS CHAR) FROM bot_travel_zone_meta"))
        do
        {
            Field* f = r->Fetch();
            if (Str0(f[0]) != "zone")
                continue;
            ZoneMeta& z = _zone[uint32(Num0(f[1]))];
            z.Dark = !f[2].IsNull() && Num0(f[2]) != 0;
            z.Flyable = f[3].IsNull() || Num0(f[3]) != 0;
            J ms;
            if (!f[4].IsNull() && ParseJson(Str0(f[4]), ms) && ms.t == J::Arr)
                for (J const& v : ms.a) if (v.t == J::Num) z.Ms.insert(uint32(v.n));
        }
        while (r->NextRow());

    // The places where a border or floor crossing between two maps moves a player from one to the other, by the edge's
    // content key: the terrain is on both maps there, and the row holds the floor at each end (the compiled edge has none).
    std::unordered_map<std::string, std::pair<float, float>> crossings;
    if (QueryResult r = CharacterDatabase.Query("SELECT CAST(content_key AS CHAR), CAST(src_z AS CHAR), CAST(dst_z AS CHAR) FROM bot_travel_map_crossing"))
        do
        {
            Field* f = r->Fetch();
            crossings[Str0(f[0])] = { float(Num0(f[1])), float(Num0(f[2])) };
        }
        while (r->NextRow());

    // Edges: portal-like kinds 1-4 and 10 become portal links; 12/13 (border / floor crossing) become hardwired walk links.
    // Kinds 5-7 (ship/zeppelin/tram), 8, 9 and 11 (taxi) are not routed yet.
    QueryResult edges = CharacterDatabase.Query(
        "SELECT CAST(id AS CHAR), CAST(kind AS CHAR), CAST(src_map AS CHAR), CAST(src_x AS CHAR), CAST(src_y AS CHAR), CAST(src_z AS CHAR), "
        "CAST(dst_map AS CHAR), CAST(dst_x AS CHAR), CAST(dst_y AS CHAR), CAST(dst_z AS CHAR), CAST(two_way AS CHAR), CAST(faction AS CHAR), "
        "CAST(gate_id AS CHAR), CAST(cost_s AS CHAR), CAST(title AS CHAR), CAST(content_key AS CHAR), CAST(src_uimap AS CHAR), CAST(dst_uimap AS CHAR), "
        "CAST(walk_mode AS CHAR), CAST(region_tag AS CHAR), CAST(src_indoors AS CHAR), CAST(dst_indoors AS CHAR), CAST(walk_extra AS CHAR), CAST(db_ref_type AS CHAR), CAST(spell_id AS CHAR), "
        "CAST(taxi_src_node AS CHAR), CAST(taxi_dst_node AS CHAR), CAST(gossip_menu_id AS CHAR), CAST(db_ref_id AS CHAR), "
        "CAST(gossip_option_id AS CHAR), CAST(src_line AS CHAR) FROM bot_travel_edge "
        "WHERE (kind IN (1,2,3,4,10,11,12,13) AND src_map IS NOT NULL) OR kind IN (8,9) ORDER BY id");
    if (!edges)
    {
        _error = "bot_travel_edge has no rows (or the walk-graph migration is missing)";
        return false;
    }
    do
    {
        Field* f = edges->Fetch();
        uint8 const kind = uint8(Num0(f[1]));
        bool const walkPortal = Str0(f[18]) == "PORTAL";
        bool const border = (kind == 12 || kind == 13) && !walkPortal;     // a plain border / floor crossing
        bool const mapCrossing = border && Num0(f[2]) != Num0(f[6]);        // between two maps: no walk leads over it
        bool const walkKind = border && !mapCrossing;                       // on one map: walked
        auto const crossing = mapCrossing ? crossings.find(Str0(f[15])) : crossings.end();
        if (mapCrossing && crossing == crossings.end())
        {
            ++_closedCrossings;                                             // nothing moves a player there
            continue;
        }
        BotTravelMgr::HopShape shape;
        shape.Kind = kind;
        shape.RefType = f[23].IsNull() ? 0 : uint8(Num0(f[23]));
        shape.HasSrc = !f[2].IsNull();
        shape.SpellId = f[24].IsNull() ? 0 : uint32(Num0(f[24]));
        shape.HasTaxiNodes = Num0(f[25]) > 0 && Num0(f[26]) > 0;     // a negative id = a node the compiler could not resolve
        shape.HasGossip = !f[27].IsNull();
        shape.MapCrossing = mapCrossing;
        shape.WalkPortal = walkPortal;                                  // The walk-on areatrigger executor
        if (!walkKind && !BotTravelMgr::RouterHopExecutable(shape))
        {
            ++_skippedEdges;                                            // no executor: a plan through it could not be run
            continue;
        }
        EdgeRow row;
        row.Id = uint32(Num0(f[0]));
        row.Kind = kind;
        row.Faction = uint8(Num0(f[11]));
        row.HasGate = !f[12].IsNull();
        row.Gate = uint32(Num0(f[12]));
        row.HasCost = !f[13].IsNull();
        row.Cost = float(Num0(f[13]));
        if (!f[22].IsNull())
        {
            J extra;
            if (ParseJson(Str0(f[22]), extra) && extra.Get("cost") && extra.Get("cost")->t == J::Num)
            {
                row.HasCost = true;                                     // {cost:N} on a border row (data_borders.lua:68)
                row.Cost = float(extra.Get("cost")->n);
            }
        }
        row.Title = Str0(f[14]);
        row.ContentKey = Str0(f[15]);
        row.TaxiSrc = f[25].IsNull() ? 0 : int32(Num0(f[25]));
        row.TaxiDst = f[26].IsNull() ? 0 : int32(Num0(f[26]));
        row.RefId = f[28].IsNull() ? 0 : uint32(Num0(f[28]));
        row.SpellId = shape.SpellId;
        row.DstMap = uint32(Num0(f[6]));
        // What ExecutePlanHop runs the edge with (GetHop).
        row.HasSrc = shape.HasSrc;
        if (row.HasSrc)
            row.Src = WorldLocation(uint32(Num0(f[2])), float(Num0(f[3])), float(Num0(f[4])), float(Num0(f[5])));
        row.HasSrcZ = !f[5].IsNull();
        row.HasDstZ = !f[9].IsNull();
        row.Dst = WorldLocation(row.DstMap, float(Num0(f[7])), float(Num0(f[8])), float(Num0(f[9])));
        row.RefType = shape.RefType;
        row.HasGossip = shape.HasGossip;
        row.GossipMenuId = uint32(Num0(f[27]));
        row.GossipOptionId = uint32(Num0(f[29]));
        row.WalkPortal = walkPortal;
        row.MapCrossing = mapCrossing;
        if (mapCrossing)
        {
            row.HasSrcZ = row.HasDstZ = true;
            row.Src.m_positionZ = crossing->second.first;
            row.Dst.m_positionZ = crossing->second.second;
        }
        row.SrcLine = Str0(f[30]);
        uint32 const ei = uint32(_edges.size());
        _edges.push_back(row);
        ++_loadedByKind[kind];

        if (!shape.HasSrc)
        {
            // A spell / item teleport is cast from anywhere: only its landing is a node; Plan links it from the
            // start node when the bot can use it now.
            Node b;
            b.Map = uint32(Num0(f[6])); b.X = float(Num0(f[7])); b.Y = float(Num0(f[8])); b.Z = float(Num0(f[9]));
            b.UiMap = uint32(Num0(f[17])); b.Indoors = !f[21].IsNull() && Num0(f[21]) != 0;
            b.Region = RegionOf(b, Str0(f[19]));
            _edges[ei].DstNode = AddNode(std::move(b));
            _instant.push_back(ei);
            continue;
        }

        std::string const tag = Str0(f[19]);
        Node a, b;
        a.Map = uint32(Num0(f[2])); a.X = float(Num0(f[3])); a.Y = float(Num0(f[4])); a.Z = float(Num0(f[5]));
        a.UiMap = uint32(Num0(f[16])); a.Indoors = !f[20].IsNull() && Num0(f[20]) != 0;
        b.Map = uint32(Num0(f[6])); b.X = float(Num0(f[7])); b.Y = float(Num0(f[8])); b.Z = float(Num0(f[9]));
        b.UiMap = uint32(Num0(f[17])); b.Indoors = !f[21].IsNull() && Num0(f[21]) != 0;
        if (mapCrossing)
        {
            a.Z = crossing->second.first;
            b.Z = crossing->second.second;
        }
        // The compiled row has one region tag for both ends, and a crossing's ends are in two regions (a tunnel's half on each
        // map): the tag would cut the end it does not belong to off from its zone.
        a.Region = RegionOf(a, mapCrossing ? std::string() : tag);
        b.Region = RegionOf(b, mapCrossing ? std::string() : tag);
        bool const twoWay = Num0(f[10]) != 0;
        bool const walkLink = kind == 12 || kind == 13;
        bool const portalLike = !walkLink || walkPortal || mapCrossing;
        uint32 const ai = AddNode(std::move(a));
        uint32 const bi = AddNode(std::move(b));
        _nodes[ai].Out.push_back({ bi, portalLike, ei, 0.0f, false });
        // A clicked or talked-to creature, an areatrigger and a dungeon entrance sit at the source: only a portal
        // gameobject, a flight and a walk link run from their far end (executor rule).
        // And a two-way dungeon entrance by areatrigger (Deadmines 78): its far end is the instance, whose own
        // exit trigger (119) the executor walks into on the reverse hop (BotTravelMgr's kind 10 reverse). Without it a
        // guide bot that entered the Deadmines for 26320 had no route out (no_route, stop).
        MapEntry const* const farMap = sMapStore.LookupEntry(_nodes[bi].Map);
        bool const instanceExit = kind == 10 && shape.RefType == 4 && farMap && farMap->Instanceable();
        if (twoWay && (walkLink || kind == 1 || kind == 11 || instanceExit))
            _nodes[bi].Out.push_back({ ai, portalLike, ei, 0.0f, true });
        if (walkLink)
        {
            // E:LibRover-1.0.lua:870-916: the pair knows each other; a one-way (-to-) row owns only its start side.
            _nodes[ai].Border = _nodes[ai].Border == -1 ? int32(bi) : -2;
            _nodes[ai].BorderMeta = true;
            _nodes[bi].Border = _nodes[bi].Border == -1 ? int32(ai) : -2;
            _nodes[bi].BorderMeta = twoWay;
        }
        else
        {
            // Portal source/destination nodes are reachable but the destination only walks onward.
        }
    }
    while (edges->NextRow());

    BuildGreenPairs();                  // NodelessToParent reads it while the entrances load
    LoadAreaTriggerEntrances();

    for (Node& n : _nodes)
        n.Continent = ContinentOf(n.UiMap);
    for (Node& n : _nodes)
        if (auto it = _zone.find(n.UiMap); it != _zone.end() && it->second.Dark)
            n.Dark = true;
    BuildImplicitLinks();
    return true;
}

int32 BotRouter::RegionOf(Node const& n, std::string const& tag) const
{
    if (!tag.empty())
        for (uint32 i = 0; i < _regions.size(); ++i)
            if (_regions[i].Name == tag)
                return int32(i);
    for (uint32 i = 0; i < _regions.size(); ++i)
    {
        Region const& r = _regions[i];
        if (!r.HasCenter || r.HasZoneMatch || r.CenterUiMap != n.UiMap)
            continue;
        if (Dist2D(r.CX, r.CY, n.X, n.Y) >= r.Radius)
            continue;
        if (r.Indoors != -1 && (r.Indoors != 0) != n.Indoors)    // Region.lua:81
            continue;
        return int32(i);
    }
    return -1;
}

uint32 BotRouter::ContinentOf(uint32 uiMap) const
{
    auto it = _uiContinent.find(uiMap);
    return it != _uiContinent.end() ? it->second : uiMap;
}

void BotRouterConfig::ApplyTravelCfg(std::string const& cfg, bool noTravel)
{
    // |travelcfg is "field=0|1" pairs joined by commas (bot_guide_step.travelcfg). A step override beats the
    // config (E:LibRover-1.0.lua:217 GetCFG). Keys other than forcedirect and use_spells are parsed and kept in
    // Override; they are reserved for cost terms and executors.
    size_t pos = 0;
    while (pos < cfg.size())
    {
        size_t end = cfg.find(',', pos);
        if (end == std::string::npos) end = cfg.size();
        std::string const pair = cfg.substr(pos, end - pos);
        size_t const eq = pair.find('=');
        if (eq != std::string::npos && eq > 0)
            Override[pair.substr(0, eq)] = atoi(pair.c_str() + eq + 1);
        pos = end + 1;
    }
    if (noTravel)
        Override["forcedirect"] = 1;                            // |notravel -> forcedirect (E:LibRover-1.0.lua:2646)
    if (auto it = Override.find("forcedirect"); it != Override.end())
        ForceDirect = it->second != 0;
    if (auto it = Override.find("use_spells"); it != Override.end())
        UseSpells = it->second != 0;
}

uint32 BotRouter::UiMapNear(uint32 map, float x, float y) const
{
    auto it = _byMap.find(map);
    if (it == _byMap.end())
        return 0;
    float best = 1e30f;
    uint32 ui = 0;
    for (uint32 i : it->second)
    {
        Node const& n = _nodes[i];
        if (!n.UiMap)
            continue;
        float const d = Dist2D(n.X, n.Y, x, y);
        if (d < best) { best = d; ui = n.UiMap; }
    }
    return ui;
}

bool BotRouter::GateOk(PlanCtx& cx, bool has, uint32 gate) const
{
    if (!has)
        return true;
    if (!cx.Reference)
        if (auto m = cx.Memo.find(gate); m != cx.Memo.end())
            return m->second;
    // The shared evaluator; an Unknown/unparsed row (or a missing gate) keeps the edge closed.
    std::vector<BotGuideStepCondition> const* rows = FindBotCondition(BotConditionOwner::Travel, gate);
    bool const ok = rows && EvaluateBotConditionRows(cx.Bot, *rows, /*unknownValue*/ false);
    if (!cx.Reference)
        cx.Memo.emplace(gate, ok);
    return ok;
}

bool BotRouter::CanCrossGreen(PlanCtx& cx, uint32 a, uint32 b) const
{
    if (a == b)
        return false;
    if (cx.Reference)
    {
        for (GreenBorder const& g : _green)
            if (((g.A == a && g.B == b) || (g.TwoWay && g.A == b && g.B == a)) && GateOk(cx, g.HasGate, g.Gate))
                return true;
        return false;
    }
    auto it = _greenByPair.find((uint64(a) << 32) | b);
    if (it == _greenByPair.end())
        return false;
    for (GateRef const& g : it->second)
        if (GateOk(cx, g.Has, g.Gate))
            return true;
    return false;
}

namespace
{
    // E:LibRover-1.0.lua:686 doesIntersect (segment vs segment)
    bool SegmentsCross(float ax1, float ay1, float ax2, float ay2, float bx1, float by1, float bx2, float by2)
    {
        auto orient = [](float px, float py, float qx, float qy, float rx, float ry) { return (qx - px) * (ry - py) - (qy - py) * (rx - px); };
        float const d1 = orient(bx1, by1, bx2, by2, ax1, ay1), d2 = orient(bx1, by1, bx2, by2, ax2, ay2);
        float const d3 = orient(ax1, ay1, ax2, ay2, bx1, by1), d4 = orient(ax1, ay1, ax2, ay2, bx2, by2);
        return ((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0));
    }
}

bool BotRouter::Walled(PlanCtx& cx, Node const& a, Node const& b) const
{
    if (a.UiMap != b.UiMap)
        return false;
    auto test = [&](Wall const& w)
    {
        if (w.UiMap != a.UiMap || !GateOk(cx, w.HasGate, w.Gate))
            return false;
        size_t const n = w.Pts.size();
        for (size_t i = 0; i + 1 < n + (w.Loop ? 1 : 0); ++i)
        {
            auto const& p = w.Pts[i];
            auto const& q = w.Pts[(i + 1) % n];
            if (SegmentsCross(a.X, a.Y, b.X, b.Y, p.first, p.second, q.first, q.second))
                return true;
        }
        return false;
    };
    if (cx.Reference)
    {
        for (Wall const& w : _walls)
            if (test(w))
                return true;
        return false;
    }
    auto it = _wallsByUi.find(a.UiMap);
    if (it == _wallsByUi.end())
        return false;
    for (uint32 wi : it->second)
        if (test(_walls[wi]))
            return true;
    return false;
}

// The part of CanLink after the green-border crossing (Node.lua:448-454): the region rules and the zone Ms table.
bool BotRouter::RestOfLink(Node const& a, Node const& b) const
{
    if (a.Region >= 0)
        for (uint32 g : _regions[a.Region].GreenBorders)
            if (g == b.UiMap) return true;                  // Node.lua:448
    if (b.Region >= 0)
        for (uint32 g : _regions[b.Region].GreenBorders)
            if (g == a.UiMap) return true;                  // Node.lua:449
    if (a.Region != b.Region)
        return false;                                       // Node.lua:451-452
    if (a.UiMap == b.UiMap)
        return true;
    auto it = _zone.find(b.UiMap);
    return it != _zone.end() && it->second.Ms.count(a.UiMap) != 0;   // Node.lua:454
}

// Two nodes on one instance map are linked by a walk. LibRover's continent, region and zone rules know the open
// world's UiMaps only; an instance's floors are separate UiMaps (the Deadmines' mine 291 and Ironclad Cove 292) with no
// such table, so the entrance's landing node (291) never linked to a point the map resolves to its own UiMap (292) and
// 'Enter the Deadmines' found no route. Inside an instance the navmesh walks the bot, as the dungeon run does.
bool BotRouter::InstanceMapLink(Node const& a, Node const& b) const
{
    if (a.Map != b.Map || a.NoWalk || b.NoWalk)
        return false;
    MapEntry const* const entry = sMapStore.LookupEntry(a.Map);
    return entry && entry->Instanceable();
}

// E:Node.lua:135 DoLinkage + :413 CanWalkTo, ground player (no flight: the smoke cases and the port doc section 10 item 6).
bool BotRouter::CanLink(PlanCtx& cx, Node const& a, uint32 ai, Node const& b, uint32 bi) const
{
    ++cx.Links;
    if (ai == bi || a.Type == NT_END || b.Type == NT_START)
        return false;
    if (a.Map != b.Map)
        return false;
    if (InstanceMapLink(a, b))
        return true;
    if (a.Continent != b.Continent && !((a.Continent == 13 && b.Continent == 2537) || (a.Continent == 2537 && b.Continent == 13)))
        return false;                                       // Node.lua:151-156: both rules, same TC map AND same continent
    if (a.NoWalk || b.NoWalk)
        return false;
    if (a.Border != -1 && a.BorderMeta && a.Border >= 0 && !_nodes[a.Border].BorderMeta && uint32(a.Border) != bi)
        return false;                                       // Node.lua:160 one-way start
    if (b.Border != -1 && !b.BorderMeta && uint32(b.Border) != ai)
        return false;                                       // Node.lua:161 one-way end
    if (a.Type == NT_NORMAL && b.Type == NT_NORMAL && (a.Dark || b.Dark))
        return false;                                       // Node.lua:439
    if (Walled(cx, a, b))
        return false;                                       // Node.lua:434
    if (a.UiMap != b.UiMap && CanCrossGreen(cx, a.UiMap, b.UiMap))
        return true;                                        // Node.lua:442
    return RestOfLink(a, b);
}

// The bot-independent half of CanLink for two persistent nodes. False: no bot state links them. Otherwise \a out says what
// is left for plan time: a wall's gates (the link needs all closed) or a green border's gates (it needs one open).
bool BotRouter::StaticLink(Node const& a, uint32 ai, Node const& b, uint32 bi, ImplicitLink& out, std::vector<uint32>& gates) const
{
    gates.clear();
    out.Mode = 0;
    if (ai == bi || a.Map != b.Map)
        return false;
    if (InstanceMapLink(a, b))
        return true;
    if (a.Continent != b.Continent && !((a.Continent == 13 && b.Continent == 2537) || (a.Continent == 2537 && b.Continent == 13)))
        return false;
    if (a.NoWalk || b.NoWalk)
        return false;
    if (a.Border != -1 && a.BorderMeta && a.Border >= 0 && !_nodes[a.Border].BorderMeta && uint32(a.Border) != bi)
        return false;
    if (b.Border != -1 && !b.BorderMeta && uint32(b.Border) != ai)
        return false;
    if (a.Dark || b.Dark)
        return false;
    if (a.UiMap == b.UiMap)
    {
        if (auto it = _wallsByUi.find(a.UiMap); it != _wallsByUi.end())
            for (uint32 wi : it->second)
            {
                Wall const& w = _walls[wi];
                size_t const n = w.Pts.size();
                bool crosses = false;
                for (size_t i = 0; i + 1 < n + (w.Loop ? 1 : 0) && !crosses; ++i)
                {
                    auto const& p = w.Pts[i];
                    auto const& q = w.Pts[(i + 1) % n];
                    crosses = SegmentsCross(a.X, a.Y, b.X, b.Y, p.first, p.second, q.first, q.second);
                }
                if (!crosses)
                    continue;
                if (!w.HasGate)
                    return false;                   // an ungated wall blocks every bot
                gates.push_back(w.Gate);
            }
        if (!RestOfLink(a, b))
            return false;
        out.Mode = gates.empty() ? 0 : 1;
        return true;
    }
    if (auto it = _greenByPair.find((uint64(a.UiMap) << 32) | b.UiMap); it != _greenByPair.end())
    {
        for (GateRef const& g : it->second)
            if (!g.Has)
                return true;                        // an ungated crossing: open for every bot
        if (RestOfLink(a, b))
            return true;
        for (GateRef const& g : it->second)
            gates.push_back(g.Gate);
        out.Mode = 2;
        return !gates.empty();
    }
    return RestOfLink(a, b);
}

bool BotRouter::LinkOpen(PlanCtx& cx, ImplicitLink const& l) const
{
    if (l.Mode == 0)
        return true;
    bool anyOk = false;
    for (uint32 i = 0; i < l.GateCount && !anyOk; ++i)
        anyOk = GateOk(cx, true, _linkGates[l.GateFirst + i]);
    return l.Mode == 1 ? !anyOk : anyOk;
}

void BotRouter::BuildGreenPairs()
{
    _greenByPair.clear();
    for (GreenBorder const& g : _green)
    {
        _greenByPair[(uint64(g.A) << 32) | g.B].push_back({ g.HasGate, g.Gate });
        if (g.TwoWay)
            _greenByPair[(uint64(g.B) << 32) | g.A].push_back({ g.HasGate, g.Gate });
    }
}

void BotRouter::BuildImplicitLinks()
{
    uint32 const t0 = getMSTime();
    _wallsByUi.clear();
    for (uint32 i = 0; i < _walls.size(); ++i)
        _wallsByUi[_walls[i].UiMap].push_back(i);

    _portalNodes.clear();
    for (auto const& [map, list] : _byMap)
        for (uint32 u : list)
            for (Link const& l : _nodes[u].Out)
            {
                if (!l.Portal || l.Edge >= _edges.size() || _nodes[l.To].Map != map)
                    continue;
                uint8 const k = _edges[l.Edge].Kind;
                if (!((k >= 1 && k <= 4) || k == 10))
                    continue;
                for (uint32 x : { u, l.To })
                {
                    auto& v = _portalNodes[map];
                    if (std::find(v.begin(), v.end(), x) == v.end())
                        v.push_back(x);
                }
            }

    _links.assign(_nodes.size(), {});
    _linkGates.clear();
    _linkCount = 0;
    std::vector<uint32> gates;
    for (auto const& [map, list] : _byMap)
        for (uint32 u : list)
        {
            Node const& a = _nodes[u];
            for (uint32 v : list)
            {
                Node const& b = _nodes[v];
                ImplicitLink l{};
                if (!StaticLink(a, u, b, v, l, gates))
                    continue;
                l.To = v;
                l.Cost = Dist2D(a.X, a.Y, b.X, b.Y) / (WALK_RUNSPEED * BASE_MOVEMENT_SPEED) * COSTMOD_WALK;
                l.GateFirst = uint32(_linkGates.size());
                l.GateCount = uint8(gates.size());
                _linkGates.insert(_linkGates.end(), gates.begin(), gates.end());
                _links[u].push_back(l);
                ++_linkCount;
            }
            _links[u].shrink_to_fit();
        }
    _linkBytes = _linkCount * sizeof(ImplicitLink) + _linkGates.size() * sizeof(uint32) + _nodes.size() * sizeof(std::vector<ImplicitLink>);
    _linkBuildMs = getMSTimeDiff(t0, getMSTime());
}

extern DB2Storage<UiMapAssignmentEntry> sUiMapAssignmentStore;

// The UiMap of the zone the bot is really in: walk the bot's area chain (own area first, then each ParentAreaID) and
// take the World-system assignment on the bot's map for that area whose region contains the position. Among several
// for one area, TC's order: the smallest Region/UiSize scale, then the nearest region centre. 0 when none matches.
static uint32 UiMapFromAreaChain(uint32 areaId, BotRouterPos const& p)
{
    for (uint32 depth = 0; areaId && depth < 16; ++depth)
    {
        UiMapAssignmentEntry const* best = nullptr;
        float bestScale = 0.0f, bestCentre = 0.0f;
        for (UiMapAssignmentEntry const* a : sUiMapAssignmentStore)
        {
            if (uint32(a->AreaID) != areaId || a->MapID != int32(p.Map) || a->WmoGroupID || a->WmoDoodadPlacementID)
                continue;
            UiMapEntry const* ui = sUiMapStore.LookupEntry(a->UiMapID);
            if (!ui || ui->System != UI_MAP_SYSTEM_WORLD)
                continue;
            if (p.X < a->Region[0].X || p.X > a->Region[1].X || p.Y < a->Region[0].Y || p.Y > a->Region[1].Y
                || p.Z < a->Region[0].Z || p.Z > a->Region[1].Z)
                continue;
            float const sx = a->UiMax.X - a->UiMin.X;
            float const scale = sx > 1e-6f ? (a->Region[1].X - a->Region[0].X) / sx : 1e30f;
            float const cx = p.X - (a->Region[0].X + a->Region[1].X) * 0.5f, cy = p.Y - (a->Region[0].Y + a->Region[1].Y) * 0.5f;
            float const centre = cx * cx + cy * cy;
            if (!best || scale < bestScale || (scale == bestScale && centre < bestCentre))
            {
                best = a; bestScale = scale; bestCentre = centre;
            }
        }
        if (best)
            return best->UiMapID;
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
        if (!area)
            break;
        areaId = area->ParentAreaID;
    }
    return 0;
}

// Whether a point in the UiMap links to a router node of the map: a node in the UiMap itself, or on its continent in a
// UiMap a green border, a zone Ms entry or a region's green border joins to it (CanLink's and RestOfLink's rules).
bool BotRouter::UiMapLinks(uint32 map, uint32 uiMap) const
{
    auto it = _byMap.find(map);
    if (it == _byMap.end())
        return false;
    uint32 const continent = ContinentOf(uiMap);
    auto const own = _zone.find(uiMap);
    return std::any_of(it->second.begin(), it->second.end(), [&](uint32 i)
    {
        Node const& n = _nodes[i];
        if (n.UiMap == uiMap)
            return true;
        if (ContinentOf(n.UiMap) != continent)
            return false;
        if (_greenByPair.count((uint64(uiMap) << 32) | n.UiMap) || _greenByPair.count((uint64(n.UiMap) << 32) | uiMap))
            return true;
        if (own != _zone.end() && own->second.Ms.count(n.UiMap))
            return true;
        if (auto z = _zone.find(n.UiMap); z != _zone.end() && z->second.Ms.count(uiMap))
            return true;
        return n.Region >= 0 && std::ranges::find(_regions[n.Region].GreenBorders, uiMap) != _regions[n.Region].GreenBorders.end();
    });
}

// A point in a UiMap that links to no router node of the map (a sub-zone the travel data has no row for, an orphan UiMap
// that is its own continent) would have no route. It takes the nearest parent UiMap that links to one, and leaves through
// the parent's own nodes and borders. A continent holds no place of its own, so only an orphan UiMap takes it.
uint32 BotRouter::NodelessToParent(uint32 map, uint32 uiMap) const
{
    if (!uiMap || UiMapLinks(map, uiMap))
        return uiMap;
    uint32 at = uiMap;
    for (uint32 depth = 0; depth < 16; ++depth)
    {
        UiMapEntry const* const ui = sUiMapStore.LookupEntry(at);
        UiMapEntry const* const parent = ui ? sUiMapStore.LookupEntry(ui->ParentUiMapID) : nullptr;
        if (!parent || (parent->Type < UI_MAP_TYPE_ZONE && ui->Type != UI_MAP_TYPE_ORPHAN))
            break;
        at = parent->ID;
        if (UiMapLinks(map, at))
            return at;
    }
    return uiMap;
}

uint32 BotRouter::UiMapOf(Player const* bot)
{
    BotRouterPos const p{ bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0 };
    return EnsureLoaded() ? ResolveUiMap(p, bot) : 0;
}

uint32 BotRouter::ResolveUiMap(BotRouterPos const& p, Player const* bot) const
{
    if (p.UiMap)
        return NodelessToParent(p.Map, p.UiMap);
    if (bot)
        if (uint32 byArea = UiMapFromAreaChain(bot->GetAreaId(), p))
            return NodelessToParent(p.Map, byArea);
    uint32 ui = 0;
    // areaId 0: an AreaID-0 assignment outranks a matching one, DB2Stores.cpp:3183
    if (DB2Manager::GetUiMapPosition(p.X, p.Y, p.Z, int32(p.Map), 0, 0, 0, UI_MAP_SYSTEM_WORLD, false, &ui) && ui)
        return NodelessToParent(p.Map, ui);
    return NodelessToParent(p.Map, UiMapNear(p.Map, p.X, p.Y));
}

BotRouterResult BotRouter::Plan(Player* bot, BotRouterPos const& from, BotRouterPos const& to, BotRouterConfig const& cfg, bool reference)
{
    BotRouterResult res;
    PlanCtx cx;
    cx.Bot = bot;
    cx.Reference = reference;
    if (!EnsureLoaded())
        return res;

    // Search nodes: the persistent ones plus a start node and an end node (E:LibRover-1.0.lua:552: start links only
    // FROM, end only TO).
    uint32 const n0 = uint32(_nodes.size());
    uint32 const S = n0, E = n0 + 1;
    Node start, end;
    start.Type = NT_START; start.Map = from.Map; start.X = from.X; start.Y = from.Y; start.Z = from.Z;
    start.UiMap = ResolveUiMap(from, bot);
    end.Type = NT_END; end.Map = to.Map; end.X = to.X; end.Y = to.Y; end.Z = to.Z;
    // The zones' boxes overlap at their borders, so a point's own box can be its neighbour's: on the bot's map the
    // terrain tells the area it stands in.
    if (!to.UiMap && bot && to.Map == bot->GetMapId() && to.Z != 0.0f)
        end.UiMap = NodelessToParent(to.Map, UiMapFromAreaChain(bot->GetMap()->GetAreaId(bot->GetPhaseShift(), to.X, to.Y, to.Z), to));
    if (!end.UiMap)
        end.UiMap = ResolveUiMap(to);
    res.FromUiMap = start.UiMap;
    res.ToUiMap = end.UiMap;
    start.Continent = ContinentOf(start.UiMap); end.Continent = ContinentOf(end.UiMap);
    start.Region = RegionOf(start, ""); end.Region = RegionOf(end, "");
    auto node = [&](uint32 i) -> Node const& { return i == S ? start : (i == E ? end : _nodes[i]); };
    std::unordered_set<uint32> const backedOff = sBotTravelMgr->BackedOffHops(bot);
    auto edgeOk = [&](uint32 ei)
    {
        EdgeRow const& e = _edges[ei];
        if (e.Faction == 1 && bot->GetTeamId() != TEAM_ALLIANCE) return false;
        if (e.Faction == 2 && bot->GetTeamId() == TEAM_ALLIANCE) return false;
        if (!backedOff.empty() && backedOff.count(e.Id)) return false;                 // This bot's backoff
        if (!GateOk(cx, e.HasGate, e.Gate)) return false;
        return EdgeUsableFor(bot, e);                                                   // Kinds 11 / 9 / 8
    };

    // A forced direct hop is a walk on one map; a step on another map (a `|walk` row outside the Deadmines,
    // planned from inside) is planned through the travel data, else the one walk hop is on the wrong map and the
    // executor replans it every tick.
    if (cfg.ForceDirect && start.Map == end.Map)
    {
        // E:Node.lua:146 / LibRover-1.0.lua:2646 forcedirect: one start->end hop at COST_FORCED; fly when the start
        // zone is flyable and the bot can fly, else walk.
        auto zi = _zone.find(start.UiMap);
        bool const fly = cfg.CanFly && (zi != _zone.end() && zi->second.Flyable);
        BotRouterHop h;
        h.Src = { start.Map, start.X, start.Y, start.Z };
        h.Dst = { end.Map, end.X, end.Y, end.Z };
        h.CostS = COST_FORCED;
        h.Kind = fly ? "fly" : "walk";
        h.Title = "forcedirect";
        res.Found = true;
        res.TotalS = COST_FORCED;
        res.Hops.push_back(std::move(h));
        return res;
    }

    // The navmesh island rule. A walk link is dropped when one end lies on a complete navmesh island that
    // holds a same-map portal endpoint and the other end's polygon is not on it (the Quel'Danas Armory's top floor).
    // Only a plan with a same-map portal endpoint within ISLAND_RULE_YD of its start or end searches, and it searches
    // only from the start, the end and those endpoints, before the search below: every other node is a polygon lookup.
    // A plan whose searches find no such island runs the rest exactly as before. Incomplete (unknown) islands restrict
    // nothing; a node with no z (z 0: a travel row or a guide point without one) has no polygon and is never restricted.
    std::vector<PathGenerator::IslandFlood> islands;
    std::unordered_map<uint64, uint32> islandByPoly;      // a polygon -> index in islands (islands holding a portal endpoint)
    std::unordered_map<uint32, uint64> nodePoly;          // node -> its polygon (0 none)
    bool islandRule = false;
    std::unique_ptr<PathGenerator> islandPath;
    std::vector<uint32> seeds;
    std::vector<uint32> const* portalNodes = nullptr;
    if (bot && bot->IsInWorld() && bot->GetMapId() == start.Map)
        if (auto pit = _portalNodes.find(start.Map); pit != _portalNodes.end())
        {
            portalNodes = &pit->second;
            for (uint32 pn : pit->second)
            {
                Node const& p = _nodes[pn];
                if ((Dist2D(p.X, p.Y, start.X, start.Y) < ISLAND_RULE_YD) || (end.Map == start.Map && Dist2D(p.X, p.Y, end.X, end.Y) < ISLAND_RULE_YD))
                    seeds.push_back(pn);
            }
        }
    auto polyOf = [&](uint32 i) -> uint64
    {
        auto it = nodePoly.find(i);
        if (it != nodePoly.end())
            return it->second;
        Node const& nd = node(i);
        uint64 const poly = nd.Map == start.Map && (i == S || nd.Z != 0.0f) ? islandPath->PolyOf(G3D::Vector3(nd.X, nd.Y, nd.Z)) : 0;
        nodePoly[i] = poly;
        return poly;
    };
    auto islandOf = [&](uint32 i) -> int32
    {
        uint64 const poly = polyOf(i);
        if (!poly)
            return -1;
        auto it = islandByPoly.find(poly);
        return it == islandByPoly.end() ? -1 : int32(it->second);
    };
    if (!seeds.empty())
    {
        islandPath = std::make_unique<PathGenerator>(bot);
        seeds.insert(seeds.begin(), S);
        if (end.Map == start.Map)
            seeds.insert(seeds.begin() + 1, E);
        std::unordered_set<uint64> searched;              // polygons of islands already searched (any outcome)
        for (uint32 seed : seeds)
        {
            uint64 const poly = polyOf(seed);
            if (!poly || searched.count(poly))
                continue;
            Node const& nd = node(seed);
            PathGenerator::IslandFlood f = islandPath->FloodIsland(G3D::Vector3(nd.X, nd.Y, nd.Z), ISLAND_RULE_POLYS);
            ++res.IslandSearches;
            searched.insert(poly);
            if (!f.Ran || !f.Complete)
                continue;
            searched.insert(f.Polys.begin(), f.Polys.end());
            bool holdsPortal = false;
            for (uint32 pn : *portalNodes)
                if (uint64 const pp = polyOf(pn); pp && f.Polys.count(pp))
                {
                    holdsPortal = true;
                    break;
                }
            if (!holdsPortal)
                continue;
            uint32 const idx = uint32(islands.size());
            for (uint64 m : f.Polys)
                islandByPoly.emplace(m, idx);
            islands.push_back(std::move(f));
        }
        islandRule = !islands.empty();
        res.IslandStart = islandOf(S) >= 0;
        res.IslandEnd = end.Map == start.Map && islandOf(E) >= 0;
    }
    auto islandBlocked = [&](uint32 u, uint32 v) -> bool
    {
        if (!islandRule)
            return false;
        if (node(u).Map != start.Map || node(v).Map != start.Map)
            return false;
        int32 const ia = islandOf(u), ib = islandOf(v);
        if (ia == ib || (ia < 0 && ib < 0))
            return false;
        // One end is on an island holding a portal endpoint; the other is elsewhere, unless its polygon is unknown.
        if ((ia >= 0 && !polyOf(v)) || (ib >= 0 && !polyOf(u)))
            return false;
        ++res.IslandDropped;
        return true;
    };

    std::vector<double> dist(n0 + 2, 1e18);
    std::vector<int64> parent(n0 + 2, -1);
    std::vector<int64> via(n0 + 2, -1);             // edge row used (-1 = implicit walk)
    std::vector<uint8> viaPortal(n0 + 2, 0), viaReverse(n0 + 2, 0);
    std::vector<uint8> closed(n0 + 2, 0);
    using QE = std::pair<double, uint32>;
    std::priority_queue<QE, std::vector<QE>, std::greater<QE>> open;
    dist[S] = 0;
    open.emplace(0.0, S);

    // A teleport away and back is no way across a city: on a short trip it is left to a start no walk leads out of.
    bool const shortTrip = !reference && start.Map == end.Map && Dist2D(start.X, start.Y, end.X, end.Y) <= SHORT_TRIP_YD;
    double const shortTripCost = shortTrip ? COST_SHORT_TRIP_TELEPORT : 0.0;

    std::vector<uint32> startEnd = { S, E };
    auto relax = [&](uint32 u, uint32 v, double cost, int64 edge, bool portal = false, bool reverse = false)
    {
        if (closed[v]) return;
        double const nd = dist[u] + cost;
        if (nd < dist[v])
        {
            dist[v] = nd; parent[v] = u; via[v] = edge; viaPortal[v] = portal; viaReverse[v] = reverse;
            open.emplace(nd, v);
        }
    };

    while (!open.empty())
    {
        auto [d, u] = open.top();
        open.pop();
        if (closed[u] || d > dist[u]) continue;
        closed[u] = 1;
        ++res.Expanded;
        if (u == E) break;
        Node const& a = node(u);

        if (u < n0)
            for (Link const& l : a.Out)
            {
                if (!edgeOk(l.Edge)) continue;
                EdgeRow const& e = _edges[l.Edge];
                if (!cfg.UseSpells && e.Kind == 8) continue;    // E:LibRover-1.0.lua:2218 use_spells=0
                Node const& b = node(l.To);
                double c;
                if (l.Portal)
                    c = e.HasCost ? e.Cost : COST_PORTAL;                                              // :3420
                else if (e.HasCost)
                    c = e.Cost * COSTMOD_WALK;                                                          // :3396 explicit cost, :3540
                else
                    c = Dist2D(a.X, a.Y, b.X, b.Y) / (WALK_RUNSPEED * BASE_MOVEMENT_SPEED) * COSTMOD_WALK;   // :3444-3451, :3540
                relax(u, l.To, c, l.Edge, l.Portal, l.Reverse);
            }

        // A spell / item teleport (kinds 8/9) is cast where the bot stands - from the start node.
        if (u == S)
            for (uint32 ei : _instant)
            {
                EdgeRow const& e = _edges[ei];
                if (e.DstNode == UINT32_MAX || !edgeOk(ei)) continue;
                if (!cfg.UseSpells && e.Kind == 8) continue;
                relax(u, e.DstNode, (e.HasCost ? e.Cost : COST_PORTAL) + shortTripCost, ei, true, false);
            }

        auto tryLink = [&](uint32 v)
        {
            if (closed[v] || !CanLink(cx, a, u, node(v), v) || islandBlocked(u, v)) return;
            Node const& b = node(v);
            relax(u, v, Dist2D(a.X, a.Y, b.X, b.Y) / (WALK_RUNSPEED * BASE_MOVEMENT_SPEED) * COSTMOD_WALK, -1);
        };
        if (!reference && u < n0)
        {
            // The persistent -> persistent walk links were decided at load; only their gates are asked here.
            for (ImplicitLink const& l : _links[u])
            {
                if (closed[l.To]) continue;
                ++cx.Links;
                if (LinkOpen(cx, l) && !islandBlocked(u, l.To)) relax(u, l.To, l.Cost, -1);
            }
        }
        else if (auto it = _byMap.find(a.Map); it != _byMap.end())
            for (uint32 v : it->second) tryLink(v);
        for (uint32 v : startEnd) if (v != u) tryLink(v);
    }

    res.Links = cx.Links;
    if (dist[E] >= 1e17)
        return res;
    res.Found = true;
    res.TotalS = dist[E];
    std::vector<uint32> path;
    for (int64 c = E; c >= 0; c = parent[c]) path.push_back(uint32(c));
    std::reverse(path.begin(), path.end());
    for (size_t i = 1; i < path.size(); ++i)
    {
        Node const& a = node(path[i - 1]);
        Node const& b = node(path[i]);
        BotRouterHop h;
        h.Src = { a.Map, a.X, a.Y, a.Z };
        h.Dst = { b.Map, b.X, b.Y, b.Z };
        h.CostS = dist[path[i]] - dist[path[i - 1]];
        int64 const e = via[path[i]];
        bool portal = false;
        if (e >= 0)
        {
            EdgeRow const& row = _edges[e];
            bool const reverse = viaReverse[path[i]] != 0;
            portal = viaPortal[path[i]] != 0;
            h.Title = row.Title;
            if (portal)
            {
                h.ContentKey = row.ContentKey;
                h.EdgeId = row.Id;
                h.Reverse = reverse;
            }
        }
        else
            h.Title = "walk";
        h.Kind = portal ? "portal" : "walk";
        res.Hops.push_back(std::move(h));
    }
    // The plan leaves the start's island through a same-map portal the rule made it take.
    if (res.IslandStart && res.IslandDropped)
        for (BotRouterHop const& h : res.Hops)
            if (h.Kind == "portal" && h.Src.Map == h.Dst.Map)
                res.IslandShaped = true;
    return res;
}

bool BotRouter::EdgeUsableFor(Player* bot, EdgeRow const& e) const
{
    switch (e.Kind)
    {
        case 11:    // a flight: the bot knows both nodes and can pay the fare (the core refuses a flight it cannot)
        {
            if (!BotTravelMgr::KnowsTaxiNode(bot, e.TaxiSrc) || !BotTravelMgr::KnowsTaxiNode(bot, e.TaxiDst))
                return false;
            uint32 path = 0, cost = 0;
            sObjectMgr->GetTaxiPath(uint32(e.TaxiSrc), uint32(e.TaxiDst), path, cost);
            return path && bot->GetMoney() >= cost;
        }
        case 9:     // an item: held, and its spell off cooldown
        {
            if (!e.RefId || !bot->HasItemCount(e.RefId))
                return false;
            SpellInfo const* info = e.SpellId ? sSpellMgr->GetSpellInfo(e.SpellId, DIFFICULTY_NONE) : nullptr;
            return info && bot->GetSpellHistory()->IsReady(info, e.RefId);
        }
        case 8:     // a spell: known and off cooldown
        {
            if (!e.SpellId || !bot->HasSpell(e.SpellId))
                return false;
            SpellInfo const* info = sSpellMgr->GetSpellInfo(e.SpellId, DIFFICULTY_NONE);
            return info && bot->GetSpellHistory()->IsReady(info);
        }
        case 10:    // a dungeon entrance: the instance must let the bot in (level, expansion, difficulty, group)
        {
            // A bot already on the dungeon's map is inside it and can re-enter its own instance. It is
            // never asked: Map::PlayerCannotEnter finds the instance the bot is bound to, which is the one it stands
            // in, and InstanceMap::CannotEnter ABORTs for a player already on it ("already in map"). The bot reaches
            // this edge from inside: Plan relaxes the start node's kind 8/9 teleports (a Teleport: Stormwind, a guild
            // cloak) onto the entrance's own map, and that landing node's out-links include this entrance's forward
            // link. Both the map id and the current map are checked: a bot between maps keeps its map reference on
            // the instance until the transfer lands.
            Map const* const current = bot->FindMap();
            if (bot->GetMapId() == e.DstMap || (current && current->GetId() == e.DstMap))
                return true;
            return !Map::PlayerCannotEnter(e.DstMap, bot);
        }
        default:
            return true;
    }
}

BotRouterResult BotRouter::Reach(Player* bot, uint32 map, float x, float y, float z, uint32 uiMap, std::string const* travelCfg, bool noTravel)
{
    if (!bot)
        return BotRouterResult();
    BotRouterPos const from{ bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0 };
    BotRouterPos const to{ map, x, y, z, uiMap };
    BotRouterConfig cfg;
    cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);            // Skyriding Basics known (or expert riding)
    if (travelCfg)
        cfg.ApplyTravelCfg(*travelCfg, noTravel);
    uint32 const t0 = getMSTime();
    auto const c0 = std::chrono::steady_clock::now();
    BotRouterResult r = Plan(bot, from, to, cfg);
    uint64 const us = uint64(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - c0).count());
    BotEvent("Travel", "plan", "planned").Bot(bot)
        .UInt("from_map", from.Map).Real("from_x", from.X).Real("from_y", from.Y).Real("from_z", from.Z).UInt("from_uimap", r.FromUiMap)
        .UInt("to_map", map).Real("to_x", x).Real("to_y", y).Real("to_z", z).UInt("to_uimap", r.ToUiMap)
        .Bool("found", r.Found).UInt("hops", r.Hops.size()).UInt("expanded", r.Expanded)
        .UInt("ms", getMSTimeDiff(t0, getMSTime())).UInt("us", us).UInt("links", r.Links).Real("cost_s", r.TotalS)
        .UInt("island_searches", r.IslandSearches).UInt("island_dropped", r.IslandDropped).Bool("island_start", r.IslandStart)
        .Bool("island_end", r.IslandEnd).Bool("island_shaped", r.IslandShaped)
        .Emit();
    return r;
}

std::vector<std::string> BotRouter::Parity(std::vector<ParityTarget> const& targets)
{
    std::vector<std::string> lines;
    std::vector<uint64> fastUs, refUs;
    uint32 mismatches = 0;
    auto us = [](auto t0) { return uint64(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count()); };
    auto posEq = [](BotRouterPos const& a, BotRouterPos const& b) { return a.Map == b.Map && a.X == b.X && a.Y == b.Y && a.Z == b.Z; };
    for (ParityTarget const& t : targets)
    {
        Player* bot = t.Bot;
        BotRouterPos const from{ bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0 };
        BotRouterPos const to{ t.Map, t.X, t.Y, t.Z, t.UiMap };
        BotRouterConfig cfg;
        cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);
        if (t.HasTravelCfg)
            cfg.ApplyTravelCfg(t.TravelCfg, t.NoTravel);
        auto c0 = std::chrono::steady_clock::now();
        BotRouterResult const f = Plan(bot, from, to, cfg, false);
        uint64 const fu = us(c0);
        c0 = std::chrono::steady_clock::now();
        BotRouterResult const r = Plan(bot, from, to, cfg, true);
        uint64 const ru = us(c0);
        fastUs.push_back(fu); refUs.push_back(ru);

        std::string why;
        if (f.Found != r.Found) why = "found";
        else if (f.Hops.size() != r.Hops.size()) why = "hops";
        else if (f.TotalS != r.TotalS) why = "total";
        else
            for (size_t i = 0; i < f.Hops.size() && why.empty(); ++i)
            {
                BotRouterHop const& x = f.Hops[i]; BotRouterHop const& y = r.Hops[i];
                if (x.Kind != y.Kind || x.EdgeId != y.EdgeId || x.Reverse != y.Reverse) why = Trinity::StringFormat("hop {} kind/edge", i);
                else if (!posEq(x.Src, y.Src) || !posEq(x.Dst, y.Dst)) why = Trinity::StringFormat("hop {} src/dst", i);
            }
        bool const mismatch = !why.empty();
        mismatches += mismatch ? 1 : 0;
        lines.push_back(Trinity::StringFormat("router parity: {} [{}] map {} ({:.0f}, {:.0f}) found={} hops={} cost {:.3f}s fast {} us ({} links, {} expanded) reference {} us ({} links, {} expanded) {}",
            bot->GetName(), t.Source, t.Map, t.X, t.Y, f.Found ? 1 : 0, f.Hops.size(), f.TotalS, fu, f.Links, f.Expanded, ru, r.Links, r.Expanded,
            mismatch ? "MISMATCH " + why : "ok"));
        BotEvent("Travel", "plan", "parity").Bot(bot)
            .Str("source", t.Source).UInt("to_map", t.Map).Real("to_x", t.X).Real("to_y", t.Y)
            .Bool("found", f.Found).UInt("hops", f.Hops.size()).Real("cost_s", f.TotalS)
            .UInt("fast_us", fu).UInt("ref_us", ru).UInt("fast_links", f.Links).UInt("ref_links", r.Links)
            .Bool("match", !mismatch).Str("why", why)
            .Emit();
    }
    auto p99 = [](std::vector<uint64> v) -> uint64
    {
        if (v.empty()) return 0;
        std::sort(v.begin(), v.end());
        return v[(v.size() * 99 + 99) / 100 - 1];
    };
    lines.push_back(Trinity::StringFormat("router parity: {} plan(s), {} mismatch(es), fast p99 {} us, reference p99 {} us",
        targets.size(), mismatches, p99(fastUs), p99(refUs)));
    return lines;
}

std::string BotRouter::RouteJson(std::string const& label, BotRouterResult const& r)
{
    auto pos = [](BotRouterPos const& p) { return Trinity::StringFormat("{{\"map\":{},\"x\":{},\"y\":{},\"z\":{}}}", p.Map, Num(p.X), Num(p.Y), Num(p.Z)); };
    std::string o = Trinity::StringFormat("{{\"case_id\":{},\"oracle\":\"cpp\",\"found\":{},\"total_cost_s\":{},\"hops\":[", JStr(label), r.Found ? "true" : "false", Num(r.TotalS));
    for (size_t i = 0; i < r.Hops.size(); ++i)
    {
        BotRouterHop const& h = r.Hops[i];
        if (i) o += ",";
        o += Trinity::StringFormat("{{\"kind\":\"{}\",\"content_key\":{},\"title\":{},\"edge_id\":{},\"reverse\":{},\"src\":{},\"dst\":{},\"cost_s\":{}}}",
            h.Kind, h.ContentKey.empty() ? std::string("null") : JStr(h.ContentKey), JStr(h.Title), h.EdgeId, h.Reverse ? "true" : "false", pos(h.Src), pos(h.Dst), Num(h.CostS));
    }
    return o + "]}";
}
