/*
 * Item 688: BotRouter core. See BotRouter.h and docs/librover-port.md.
 * Engine sources (E: = Libs/LibRover-1.0): Node.lua:135 DoLinkage, :413 CanWalkTo, LibRover-1.0.lua:552 AddNode,
 * :3088 StepPath, :3396-3640 link costs, :148-164 constants.
 */
#include "BotRouter.h"
#include "BotEventLog.h"
#include "BotGuideCondition.h"
#include "AchievementMgr.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameEventMgr.h"
#include "Config.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Map.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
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
    constexpr float WALK_RUNSPEED = 1.0f;           // maxspeedinzone default run (E:LibRover-1.0.lua:4754)

    float Dist2D(float ax, float ay, float bx, float by) { return std::sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
}

// ---- the router -----------------------------------------------------------------------------------------------------
BotRouter* BotRouter::instance()
{
    static BotRouter inst;
    return &inst;
}

void BotRouter::Load()
{
    _flag = sConfigMgr->GetBoolDefault("Bot.Travel.Router", false);
    if (_flag)
        EnsureLoaded();
}

bool BotRouter::EnsureLoaded()
{
    if (_loaded)
        return true;
    if (_loadFailed)
        return false;
    uint32 const t0 = getMSTime();
    std::string error;
    if (!LoadTables(error))
    {
        _loadFailed = true;
        TC_LOG_ERROR("server.worldserver", "BotRouter: load failed: {}", error);
        return false;
    }
    _loaded = true;
    // Item 745: gate_id is a bot_condition cond_id (owner 'travel'); a gate with no rows keeps its edge closed.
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
    TC_LOG_INFO("server.worldserver", "BotRouter: loaded {} node(s) from {} edge(s), {} region(s), {} green border(s), {} wall(s), {} zone meta, gated: {} edge(s) {} green border(s) {} wall(s) over {} bot_condition gate(s) ({} missing: closed), {} uimap continent(s), {} edge(s) skipped (no executor), by kind [{}] in {} ms",
        _nodes.size(), _edges.size(), _regions.size(), _green.size(), _walls.size(), _zone.size(), gatedEdges, gatedGreen, gatedWalls, gateIds.size(), gatesMissing, _uiContinent.size(), _skippedEdges, byKind, getMSTimeDiff(t0, getMSTime()));
    return true;
}

uint32 BotRouter::AddNode(Node n)
{
    uint32 const idx = uint32(_nodes.size());
    _byMap[n.Map].push_back(idx);
    _nodes.push_back(std::move(n));
    return idx;
}

bool BotRouter::LoadTables(std::string& error)
{
    _nodes.clear(); _edges.clear(); _regions.clear(); _green.clear(); _walls.clear(); _zone.clear(); _byMap.clear(); _uiContinent.clear(); _skippedEdges = 0;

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

    // Edges: portal-like kinds 1-4 and 10 become portal links; 12/13 (border / floor crossing) become hardwired walk links.
    // Kinds 5-7 (ship/zeppelin/tram), 8, 9 and 11 (taxi) are slice 689.
    QueryResult edges = CharacterDatabase.Query(
        "SELECT CAST(id AS CHAR), CAST(kind AS CHAR), CAST(src_map AS CHAR), CAST(src_x AS CHAR), CAST(src_y AS CHAR), CAST(src_z AS CHAR), "
        "CAST(dst_map AS CHAR), CAST(dst_x AS CHAR), CAST(dst_y AS CHAR), CAST(dst_z AS CHAR), CAST(two_way AS CHAR), CAST(faction AS CHAR), "
        "CAST(gate_id AS CHAR), CAST(cost_s AS CHAR), CAST(title AS CHAR), CAST(content_key AS CHAR), CAST(src_uimap AS CHAR), CAST(dst_uimap AS CHAR), "
        "CAST(walk_mode AS CHAR), CAST(region_tag AS CHAR), CAST(src_indoors AS CHAR), CAST(dst_indoors AS CHAR), CAST(walk_extra AS CHAR), CAST(db_ref_type AS CHAR), CAST(spell_id AS CHAR), "
        "CAST(taxi_src_node AS CHAR), CAST(taxi_dst_node AS CHAR), CAST(gossip_menu_id AS CHAR), CAST(db_ref_id AS CHAR) FROM bot_travel_edge "
        "WHERE (kind IN (1,2,3,4,10,11,12,13) AND src_map IS NOT NULL) OR kind IN (8,9) ORDER BY id");
    if (!edges)
    {
        error = "bot_travel_edge has no rows (or the walk-graph migration is missing)";
        return false;
    }
    do
    {
        Field* f = edges->Fetch();
        uint8 const kind = uint8(Num0(f[1]));
        bool const walkPortal = Str0(f[18]) == "PORTAL";
        bool const walkKind = (kind == 12 || kind == 13) && !walkPortal;   // a plain border / floor crossing: walked
        BotTravelMgr::HopShape shape;
        shape.Kind = kind;
        shape.RefType = f[23].IsNull() ? 0 : uint8(Num0(f[23]));
        shape.HasSrc = !f[2].IsNull();
        shape.SpellId = f[24].IsNull() ? 0 : uint32(Num0(f[24]));
        shape.HasTaxiNodes = Num0(f[25]) > 0 && Num0(f[26]) > 0;     // a negative id = a node the compiler could not resolve
        shape.HasGossip = !f[27].IsNull();
        shape.WalkPortal = walkPortal;                                  // item 748: the walk-on areatrigger executor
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
        uint32 const ei = uint32(_edges.size());
        _edges.push_back(row);
        ++_loadedByKind[kind];

        if (!shape.HasSrc)
        {
            // Item 751: a spell / item teleport is cast from anywhere: only its landing is a node; Plan links it from the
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
        a.Region = RegionOf(a, tag);
        b.Region = RegionOf(b, tag);
        bool const twoWay = Num0(f[10]) != 0;
        bool const walkLink = kind == 12 || kind == 13;
        bool const portalLike = !walkLink || Str0(f[18]) == "PORTAL";
        uint32 const ai = AddNode(std::move(a));
        uint32 const bi = AddNode(std::move(b));
        _nodes[ai].Out.push_back({ bi, portalLike, ei, 0.0f, false });
        // A clicked or talked-to creature, an areatrigger and a dungeon entrance sit at the source: only a portal
        // gameobject, a flight and a walk link run from their far end (item 748's executor rule).
        if (twoWay && (walkLink || kind == 1 || kind == 11))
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

    for (Node& n : _nodes)
        n.Continent = ContinentOf(n.UiMap);
    for (Node& n : _nodes)
        if (auto it = _zone.find(n.UiMap); it != _zone.end() && it->second.Dark)
            n.Dark = true;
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
    // Override; they wait for items 747/748 (cost terms, executors).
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

bool BotRouter::GateOk(Player* bot, bool has, uint32 gate) const
{
    if (!has)
        return true;
    // Item 745: the shared evaluator; an Unknown/unparsed row (or a missing gate) keeps the edge closed.
    std::vector<BotGuideStepCondition> const* rows = FindBotCondition(BotConditionOwner::Travel, gate);
    return rows && EvaluateBotConditionRows(bot, *rows, /*unknownValue*/ false);
}

bool BotRouter::CanCrossGreen(Player* bot, uint32 a, uint32 b) const
{
    if (a == b)
        return false;
    for (GreenBorder const& g : _green)
        if (((g.A == a && g.B == b) || (g.TwoWay && g.A == b && g.B == a)) && GateOk(bot, g.HasGate, g.Gate))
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

bool BotRouter::Walled(Player* bot, Node const& a, Node const& b) const
{
    if (a.UiMap != b.UiMap)
        return false;
    for (Wall const& w : _walls)
    {
        if (w.UiMap != a.UiMap || !GateOk(bot, w.HasGate, w.Gate))
            continue;
        size_t const n = w.Pts.size();
        for (size_t i = 0; i + 1 < n + (w.Loop ? 1 : 0); ++i)
        {
            auto const& p = w.Pts[i];
            auto const& q = w.Pts[(i + 1) % n];
            if (SegmentsCross(a.X, a.Y, b.X, b.Y, p.first, p.second, q.first, q.second))
                return true;
        }
    }
    return false;
}

// E:Node.lua:135 DoLinkage + :413 CanWalkTo, ground player (no flight: the smoke cases and the port doc section 10 item 6).
bool BotRouter::CanLink(Player* bot, Node const& a, uint32 ai, Node const& b, uint32 bi) const
{
    if (ai == bi || a.Type == NT_END || b.Type == NT_START)
        return false;
    if (a.Map != b.Map)
        return false;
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
    if (Walled(bot, a, b))
        return false;                                       // Node.lua:434
    if (a.UiMap != b.UiMap && CanCrossGreen(bot, a.UiMap, b.UiMap))
        return true;                                        // Node.lua:442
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

uint32 BotRouter::ResolveUiMap(BotRouterPos const& p) const
{
    if (p.UiMap)
        return p.UiMap;
    uint32 ui = 0;
    // areaId 0: an AreaID-0 assignment outranks a matching one, DB2Stores.cpp:3183
    if (DB2Manager::GetUiMapPosition(p.X, p.Y, p.Z, int32(p.Map), 0, 0, 0, UI_MAP_SYSTEM_WORLD, false, &ui) && ui)
        return ui;
    return UiMapNear(p.Map, p.X, p.Y);
}

BotRouterResult BotRouter::Plan(Player* bot, BotRouterPos const& from, BotRouterPos const& to, BotRouterConfig const& cfg)
{
    BotRouterResult res;
    if (!EnsureLoaded())
        return res;

    // Search nodes: the persistent ones plus a start node and an end node (E:LibRover-1.0.lua:552: start links only
    // FROM, end only TO).
    uint32 const n0 = uint32(_nodes.size());
    uint32 const S = n0, E = n0 + 1;
    Node start, end;
    start.Type = NT_START; start.Map = from.Map; start.X = from.X; start.Y = from.Y; start.Z = from.Z;
    start.UiMap = ResolveUiMap(from);
    end.Type = NT_END; end.Map = to.Map; end.X = to.X; end.Y = to.Y; end.Z = to.Z;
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
        if (!backedOff.empty() && backedOff.count(e.Id)) return false;                 // item 748: this bot's backoff
        if (!GateOk(bot, e.HasGate, e.Gate)) return false;
        return EdgeUsableFor(bot, e);                                                   // item 751: kinds 11 / 9 / 8
    };

    if (cfg.ForceDirect)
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

    std::vector<double> dist(n0 + 2, 1e18);
    std::vector<int64> parent(n0 + 2, -1);
    std::vector<int64> via(n0 + 2, -1);             // edge row used (-1 = implicit walk)
    std::vector<uint8> viaPortal(n0 + 2, 0), viaReverse(n0 + 2, 0);
    std::vector<uint8> closed(n0 + 2, 0);
    using QE = std::pair<double, uint32>;
    std::priority_queue<QE, std::vector<QE>, std::greater<QE>> open;
    dist[S] = 0;
    open.emplace(0.0, S);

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

        // Item 751: a spell / item teleport (kinds 8/9) is cast where the bot stands - from the start node.
        if (u == S)
            for (uint32 ei : _instant)
            {
                EdgeRow const& e = _edges[ei];
                if (e.DstNode == UINT32_MAX || !edgeOk(ei)) continue;
                if (!cfg.UseSpells && e.Kind == 8) continue;
                relax(u, e.DstNode, e.HasCost ? e.Cost : COST_PORTAL, ei, true, false);
            }

        auto it = _byMap.find(a.Map);
        auto tryLink = [&](uint32 v)
        {
            if (closed[v] || !CanLink(bot, a, u, node(v), v)) return;
            Node const& b = node(v);
            relax(u, v, Dist2D(a.X, a.Y, b.X, b.Y) / (WALK_RUNSPEED * BASE_MOVEMENT_SPEED) * COSTMOD_WALK, -1);
        };
        if (it != _byMap.end())
            for (uint32 v : it->second) tryLink(v);
        for (uint32 v : startEnd) if (v != u) tryLink(v);
    }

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
            return !Map::PlayerCannotEnter(e.DstMap, bot);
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
    cfg.CanFly = bot->GetSkillValue(SKILL_RIDING) >= 225;       // flight needs expert riding or better
    if (travelCfg)
        cfg.ApplyTravelCfg(*travelCfg, noTravel);
    uint32 const t0 = getMSTime();
    BotRouterResult r = Plan(bot, from, to, cfg);
    BotEvent("Travel", "plan", "planned").Bot(bot)
        .UInt("from_map", from.Map).Real("from_x", from.X).Real("from_y", from.Y).Real("from_z", from.Z).UInt("from_uimap", r.FromUiMap)
        .UInt("to_map", map).Real("to_x", x).Real("to_y", y).Real("to_z", z).UInt("to_uimap", r.ToUiMap)
        .Bool("found", r.Found).UInt("hops", r.Hops.size()).UInt("expanded", r.Expanded)
        .UInt("ms", getMSTimeDiff(t0, getMSTime())).Real("cost_s", r.TotalS)
        .Emit();
    return r;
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
