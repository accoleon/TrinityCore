/*
 * Item 688: BotRouter core. See BotRouter.h and docs/librover-port.md.
 * Engine sources (E: = Libs/LibRover-1.0): Node.lua:135 DoLinkage, :413 CanWalkTo, LibRover-1.0.lua:552 AddNode,
 * :3088 StepPath, :3396-3640 link costs, :148-164 constants.
 */
#include "BotRouter.h"
#include "AchievementMgr.h"
#include "DatabaseEnv.h"
#include "GameEventMgr.h"
#include "Config.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <queue>
#include <sstream>

// ---- PlayerStateLive ----------------------------------------------------------------------------------------------
uint32 BotPlayerStateLive::Level() const { return _p->GetLevel(); }
bool BotPlayerStateLive::IsAlliance() const { return _p->GetTeamId() == TEAM_ALLIANCE; }
uint32 BotPlayerStateLive::ClassId() const { return _p->GetClass(); }
uint32 BotPlayerStateLive::RaceId() const { return _p->GetRace(); }
bool BotPlayerStateLive::SpellKnown(uint32 s) const { return _p->HasSpell(s); }
bool BotPlayerStateLive::HasAchievement(uint32 id) const { return _p->HasAchieved(id); }
bool BotPlayerStateLive::HasAura(uint32 s) const { return _p->HasAura(s); }
bool BotPlayerStateLive::QuestDone(uint32 q) const { return _p->GetQuestRewardStatus(q); }
bool BotPlayerStateLive::QuestActive(uint32 q) const { return _p->GetQuestStatus(q) == QUEST_STATUS_INCOMPLETE; }
bool BotPlayerStateLive::InPhase(uint32 p) const { return _p->GetPhaseShift().HasPhase(p); }
int64 BotPlayerStateLive::ChromieTime() const { return _p->m_activePlayerData->UiChromieTimeExpansionID; }
bool BotPlayerStateLive::GameEventActive(uint16 e) const { return sGameEventMgr->IsActiveEvent(e); }
bool BotPlayerStateLive::Indoors() const { return !_p->IsOutdoors(); }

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

    BotRouterPos PosOf(J const* j)
    {
        BotRouterPos p;
        if (j)
        {
            p.Map = uint32(j->Num_("map"));
            p.X = float(j->Num_("x"));
            p.Y = float(j->Num_("y"));
            p.Z = float(j->Num_("z"));
        }
        return p;
    }

    double Num0(Field const& f) { return f.IsNull() ? 0.0 : atof(f.GetCString()); }
    std::string Str0(Field const& f) { return f.IsNull() ? std::string() : std::string(f.GetCString()); }

    constexpr float BASE_MOVEMENT_SPEED = 7.0f;     // E:LibRover-1.0.lua BASE_MOVEMENT_SPEED (harness stub: 7)
    constexpr float COSTMOD_WALK = 1.2f;            // E:LibRover-1.0.lua:164
    constexpr float COST_PORTAL = 10.0f;            // E:LibRover-1.0.lua:148
    constexpr float WALK_RUNSPEED = 1.0f;           // maxspeedinzone default run (E:LibRover-1.0.lua:4754)

    float Dist2D(float ax, float ay, float bx, float by) { return std::sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
}

// ---- the profile ----------------------------------------------------------------------------------------------------
bool BotPlayerStateProfile::Load(std::string const& text, std::string& error)
{
    J root;
    if (!ParseJson(text, root) || root.t != J::Obj)
    {
        error = "case file is not a JSON object";
        return false;
    }
    CaseId = root.Str_("id");
    if (CaseId.empty())
    {
        error = "case has no id";
        return false;
    }
    Start = PosOf(root.Get("start"));
    Dest = PosOf(root.Get("dest"));
    Pricing = root.Str_("pricing");
    if (J const* c = root.Get("config"))
    {
        Config.ForceDirect = c->Bool_("forcedirect");
        Config.PathfindingComfort = float(c->Num_("pathfinding_comfort"));
        Config.AvoidHighlevelZones = c->Bool_("avoid_highlevel_zones", true);
        Config.PreferTaxi = c->Bool_("prefer_taxi");
    }
    auto ids = [](J const* a, std::unordered_set<uint32>& out)
    {
        if (a) for (J const& v : a->a) if (v.t == J::Num) out.insert(uint32(v.n));
    };
    if (J const* p = root.Get("player"))
    {
        LevelV = uint32(p->Num_("level", 1));
        Alliance = p->Str_("faction") != "Horde";
        std::string const cls = p->Str_("class"), race = p->Str_("race");
        static char const* classes[] = { "", "Warrior", "Paladin", "Hunter", "Rogue", "Priest", "Death Knight", "Shaman", "Mage", "Warlock", "Monk", "Druid", "Demon Hunter", "Evoker" };
        for (uint32 i = 1; i < 14; ++i) if (cls == classes[i]) ClassV = i;
        ids(p->Get("known_spells"), Spells);
        ids(p->Get("completed_quests"), Completed);
        ids(p->Get("active_quests"), Active);
        ids(p->Get("auras"), Auras);
        (void)race;
    }
    if (J const* w = root.Get("world"))
    {
        if (J const* ev = w->Get("active_events"))
            for (J const& v : ev->a) if (v.t == J::Str) EventNames.push_back(v.s);
        if (J const* ph = w->Get("phases"))
            for (J const& v : ph->a)
            {
                if (v.t == J::Str) PhaseNames.push_back(v.s);
                else if (v.t == J::Num) Phases.insert(uint32(v.n));
            }
    }
    if (!EventNames.empty())
    {
        if (QueryResult r = WorldDatabase.Query("SELECT eventEntry, description FROM game_event"))
        {
            do
            {
                Field* f = r->Fetch();
                std::string d = f[1].GetString();
                for (std::string const& n : EventNames)
                    if (strcasecmp(d.c_str(), n.c_str()) == 0)
                        Events.insert(f[0].GetUInt8());
            }
            while (r->NextRow());
        }
        if (Events.size() < EventNames.size())
            TC_LOG_WARN("server.worldserver", "BotRouter: case {}: {} of {} active_events names have no game_event row", CaseId, EventNames.size() - Events.size(), EventNames.size());
    }
    return true;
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
    TC_LOG_INFO("server.worldserver", "BotRouter: loaded {} node(s) from {} edge(s), {} region(s), {} green border(s), {} wall(s), {} zone meta, {} gate(s) in {} ms",
        _nodes.size(), _edges.size(), _regions.size(), _green.size(), _walls.size(), _zone.size(), _gates.size(), getMSTimeDiff(t0, getMSTime()));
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
    _nodes.clear(); _edges.clear(); _regions.clear(); _green.clear(); _walls.clear(); _zone.clear(); _gates.clear(); _byMap.clear();

    if (QueryResult r = CharacterDatabase.Query("SELECT id, CAST(expr AS CHAR) FROM bot_travel_gate"))
        do
        {
            Field* f = r->Fetch();
            BotTravelGateNode g;
            if (sBotTravelMgr->ParseGateJson(f[1].GetString(), g))
                _gates.emplace(f[0].GetUInt32(), std::move(g));
        }
        while (r->NextRow());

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
        "CAST(walk_mode AS CHAR), CAST(region_tag AS CHAR), CAST(src_indoors AS CHAR), CAST(dst_indoors AS CHAR), CAST(walk_extra AS CHAR) FROM bot_travel_edge "
        "WHERE kind IN (1,2,3,4,10,12,13) AND src_map IS NOT NULL ORDER BY id");
    if (!edges)
    {
        error = "bot_travel_edge has no rows (or the walk-graph migration is missing)";
        return false;
    }
    do
    {
        Field* f = edges->Fetch();
        uint8 const kind = uint8(Num0(f[1]));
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
        uint32 const ei = uint32(_edges.size());
        _edges.push_back(row);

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
        _nodes[ai].Out.push_back({ bi, portalLike, ei, 0.0f });
        if (twoWay)
            _nodes[bi].Out.push_back({ ai, portalLike, ei, 0.0f });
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

bool BotRouter::GateOk(BotPlayerState const& st, bool has, uint32 gate) const
{
    if (!has)
        return true;
    auto it = _gates.find(gate);
    return it != _gates.end() && sBotTravelMgr->EvalGateState(st, it->second);
}

bool BotRouter::CanCrossGreen(BotPlayerState const& st, uint32 a, uint32 b) const
{
    if (a == b)
        return false;
    for (GreenBorder const& g : _green)
        if (((g.A == a && g.B == b) || (g.TwoWay && g.A == b && g.B == a)) && GateOk(st, g.HasGate, g.Gate))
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

bool BotRouter::Walled(BotPlayerState const& st, Node const& a, Node const& b) const
{
    if (a.UiMap != b.UiMap)
        return false;
    for (Wall const& w : _walls)
    {
        if (w.UiMap != a.UiMap || !GateOk(st, w.HasGate, w.Gate))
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
bool BotRouter::CanLink(BotPlayerState const& st, Node const& a, uint32 ai, Node const& b, uint32 bi) const
{
    if (ai == bi || a.Type == NT_END || b.Type == NT_START)
        return false;
    if (a.Map != b.Map)
        return false;
    if (a.NoWalk || b.NoWalk)
        return false;
    if (a.Border != -1 && a.BorderMeta && a.Border >= 0 && !_nodes[a.Border].BorderMeta && uint32(a.Border) != bi)
        return false;                                       // Node.lua:160 one-way start
    if (b.Border != -1 && !b.BorderMeta && uint32(b.Border) != ai)
        return false;                                       // Node.lua:161 one-way end
    if (a.Type == NT_NORMAL && b.Type == NT_NORMAL && (a.Dark || b.Dark))
        return false;                                       // Node.lua:439
    if (Walled(st, a, b))
        return false;                                       // Node.lua:434
    if (a.UiMap != b.UiMap && CanCrossGreen(st, a.UiMap, b.UiMap))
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

BotRouterResult BotRouter::Plan(BotPlayerState const& st, BotRouterPos const& from, BotRouterPos const& to, BotRouterConfig const& /*cfg*/)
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
    start.UiMap = UiMapNear(from.Map, from.X, from.Y);
    end.Type = NT_END; end.Map = to.Map; end.X = to.X; end.Y = to.Y; end.Z = to.Z;
    end.UiMap = UiMapNear(to.Map, to.X, to.Y);
    start.Region = RegionOf(start, ""); end.Region = RegionOf(end, "");
    auto node = [&](uint32 i) -> Node const& { return i == S ? start : (i == E ? end : _nodes[i]); };
    auto edgeOk = [&](uint32 ei)
    {
        EdgeRow const& e = _edges[ei];
        if (e.Faction == 1 && !st.IsAlliance()) return false;
        if (e.Faction == 2 && st.IsAlliance()) return false;
        return GateOk(st, e.HasGate, e.Gate);
    };

    std::vector<double> dist(n0 + 2, 1e18);
    std::vector<int64> parent(n0 + 2, -1);
    std::vector<int64> via(n0 + 2, -1);             // edge row used (-1 = implicit walk)
    std::vector<uint8> closed(n0 + 2, 0);
    using QE = std::pair<double, uint32>;
    std::priority_queue<QE, std::vector<QE>, std::greater<QE>> open;
    dist[S] = 0;
    open.emplace(0.0, S);

    std::vector<uint32> startEnd = { S, E };
    auto relax = [&](uint32 u, uint32 v, double cost, int64 edge)
    {
        if (closed[v]) return;
        double const nd = dist[u] + cost;
        if (nd < dist[v])
        {
            dist[v] = nd; parent[v] = u; via[v] = edge;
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
                Node const& b = node(l.To);
                double c;
                if (l.Portal)
                    c = e.HasCost ? e.Cost : COST_PORTAL;                                              // :3420
                else if (e.HasCost)
                    c = e.Cost * COSTMOD_WALK;                                                          // :3396 explicit cost, :3540
                else
                    c = Dist2D(a.X, a.Y, b.X, b.Y) / (WALK_RUNSPEED * BASE_MOVEMENT_SPEED) * COSTMOD_WALK;   // :3444-3451, :3540
                relax(u, l.To, c, l.Edge);
            }

        auto it = _byMap.find(a.Map);
        auto tryLink = [&](uint32 v)
        {
            if (closed[v] || !CanLink(st, a, u, node(v), v)) return;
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
            for (Link const& l : a.Out) if (l.Edge == uint32(e) && l.To == path[i]) portal = l.Portal;
            h.Title = row.Title;
            if (portal) h.ContentKey = row.ContentKey;
        }
        else
            h.Title = "walk";
        h.Kind = portal ? "portal" : "walk";
        res.Hops.push_back(std::move(h));
    }
    return res;
}

std::string BotRouter::RouteJson(std::string const& caseId, BotRouterResult const& r)
{
    auto pos = [](BotRouterPos const& p) { return Trinity::StringFormat("{{\"map\":{},\"x\":{},\"y\":{},\"z\":{}}}", p.Map, Num(p.X), Num(p.Y), Num(p.Z)); };
    std::string o = Trinity::StringFormat("{{\"case_id\":{},\"oracle\":\"cpp\",\"found\":{},\"total_cost_s\":{},\"hops\":[", JStr(caseId), r.Found ? "true" : "false", Num(r.TotalS));
    for (size_t i = 0; i < r.Hops.size(); ++i)
    {
        BotRouterHop const& h = r.Hops[i];
        if (i) o += ",";
        o += Trinity::StringFormat("{{\"kind\":\"{}\",\"content_key\":{},\"title\":{},\"src\":{},\"dst\":{},\"cost_s\":{}}}",
            h.Kind, h.ContentKey.empty() ? std::string("null") : JStr(h.ContentKey), JStr(h.Title), pos(h.Src), pos(h.Dst), Num(h.CostS));
    }
    return o + "]}";
}

bool BotRouter::PlanCaseFile(std::string const& path, std::string& summary, std::string& error)
{
    std::ifstream in(path);
    if (!in)
    {
        error = "cannot open " + path;
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    BotPlayerStateProfile profile;
    if (!profile.Load(ss.str(), error))
        return false;
    uint32 const t0 = getMSTime();
    bool const wasLoaded = _loaded;
    if (!EnsureLoaded())
    {
        error = "router tables failed to load (see Server.log)";
        return false;
    }
    uint32 const loadMs = wasLoaded ? 0 : getMSTimeDiff(t0, getMSTime());
    uint32 const t1 = getMSTime();
    BotRouterResult r = Plan(profile, profile.Start, profile.Dest, profile.Config);
    uint32 const planMs = getMSTimeDiff(t1, getMSTime());
    TC_LOG_INFO("server.worldserver", "BotRouter route {}", RouteJson(profile.CaseId, r));
    TC_LOG_INFO("server.worldserver", "BotRouter plan case={} found={} hops={} cost_s={:.2f} expanded={} plan_ms={} load_ms={}",
        profile.CaseId, r.Found, r.Hops.size(), r.TotalS, r.Expanded, planMs, loadMs);
    summary = Trinity::StringFormat("{}: found={} cost={:.1f}s hops={} plan_ms={}", profile.CaseId, r.Found, r.TotalS, r.Hops.size(), planMs);
    return true;
}
