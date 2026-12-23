// replay.cpp: the orders the plan gives over the recorded half seconds of feed.py. Compiled once with the base's planner, once with the branch's.
#include "BotPriorityEnemy.h"
#include "BotTargetPlanner.h"
#include <cstdio>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <algorithm>
using namespace BotTargetPlan;
static ObjectGuid G(uint64 low) { ObjectGuid g; g.SetRawValue(1, low); return g; }
struct Un { uint64 G; uint32 Entry; uint64 Health; int CastLeft; };
struct De { uint64 B; uint32 Spec; float Rate; };
struct Fight
{
    BotOrder::Board Board; State St; Lane L{ Board, St }; Config Cfg;
    std::map<uint64, uint64> Prev; std::map<uint64, uint32> Since; uint32 Now = 0;
    std::map<std::pair<uint64, uint64>, uint64> Dealt, Base;
};
struct Tot { std::map<std::string, int> Turns; std::map<std::string, std::vector<float>> Held; double SecOn = 0, Sec = 0; int Eff = 0, Struck = 0; std::map<int, int> Dealers; int Visits = 0; std::set<std::pair<uint64,uint64>> Pairs; int Fights = 0; };
int main(int argc, char** argv)
{
    bool const trace = argc > 1;
    std::string line, name; Fight* f = nullptr; Tot t;
    std::vector<Un> es; std::vector<De> ds; uint32 ms = 0, fighting = 0; float area = 0; std::set<uint64> alive;
    auto step = [&]
    {
        if (!f || ds.empty()) return;
        uint32 const now = 100000 + ms;
        Snapshot s; s.NowMs = now; Party p; p.Guid = G(900); p.Trash = true; p.HasPriority = p.Summoner = true; p.Fighting = fighting;
        for (Un const& u : es)
        {
            Enemy e; e.Guid = G(u.G); e.Entry = u.Entry; e.Name = u.Entry == 245567 ? "Effigy" : "Spirit"; e.Kind = UnitKind::Priority; e.SpawnOrder = u.G; e.Health = u.Health; e.MaxHealth = u.Health;
            e.Rank = u.Entry == 245567 ? 0 : 1;
            if (u.Entry == 245567)
            {
                e.CastLossPct = 15.0f; e.CastPeriodSec = 6.0f; e.CastMaxStacks = 5; e.NextCastSec = u.CastLeft >= 0 ? float(u.CastLeft) / 1000.0f : 7.0f;
                Watched const w = f->L.Watch(e.Guid, e.Health, now);
                e.SecondCastSec = std::max(0.1f, e.NextCastSec + (float(now - w.SinceMs) / 1000.0f < 8.0f ? 6.0f : 0.0f));
                e.AreaPerSec = area; if (w.AtMs != w.SinceMs) e.OwnPerSec = w.LossPerSec; e.WatchedSec = float(w.AtMs - w.SinceMs) / 1000.0f;
                if (alive.insert(u.G).second) ++t.Eff;
            }
            p.Enemies.push_back(e);
        }
        std::map<uint64, BotOrder::Order> before;
        for (De const& d : ds)
        {
            Dealer x; x.Bot = G(d.B); x.Name = "d"; x.Ranged = d.Spec == 262; x.RatePerSec = d.Rate; x.TurnsLast = BotPriorityEnemy::TurnsLast(d.Spec); x.FocusEnemies = BotPriorityEnemy::FocusEnemies(d.Spec);
            for (Un const& u : es) x.Reaches.push_back({ G(u.G), 3.0f, true, -1.0f });
            if (auto const* o = f->L.OpenOrderOf(x.Bot)) { before[d.B] = *o; f->L.ReportDamage(o->Id, f->Dealt[{ d.B, o->Target.GetRawValue(0) }] - f->Base[{ d.B, o->Id }], now); }
            p.Dealers.push_back(x);
        }
        s.Parties.push_back(p);
        f->L.Sweep(s, f->Cfg); auto const plan = Plan(s, f->L, f->Cfg); f->L.Commit(s, plan, f->Cfg);
        for (De const& d : ds)
        {
            auto const* o = f->L.OpenOrderOf(G(d.B)); if (!o) continue;
            if (o->State == BotOrder::OrderState::Issued) { f->Base[{ d.B, o->Id }] = f->Dealt[{ d.B, o->Target.GetRawValue(0) }]; f->L.Ack(o->Id, Reason::None, now); }
            bool const eff = o->TargetEntry == 245567; t.Sec += 0.5; if (eff) t.SecOn += 0.5;
            auto const b = before.find(d.B); if (b != before.end() && b->second.Id == o->Id) continue;
            if (eff) { ++t.Visits; t.Pairs.insert({ d.B, o->Target.GetRawValue(0) }); }
            if (b != before.end())
            {
                bool const lives = std::any_of(es.begin(), es.end(), [&](Un const& u) { return G(u.G) == b->second.Target; });
                std::string const k = std::string(b->second.TargetEntry == 245567 ? "Effigy" : "Spirit") + ">" + (eff ? "Effigy" : "Spirit") + (lives ? "" : " (dead)");
                ++t.Turns[k]; t.Held[k].push_back(float(now - b->second.IssuedMs) / 1000.0f);
                if (trace) std::printf("%s %.1f spec %u %s held %.1f\n", name.c_str(), ms / 1000.0f, d.Spec, k.c_str(), float(now - b->second.IssuedMs) / 1000.0f);
            }
        }
    };
    while (std::getline(std::cin, line))
    {
        std::istringstream in(line); char c; in >> c;
        if (c == 'F' || c == 'T') { step(); es.clear(); ds.clear(); }
        if (c == 'F') { in >> name; delete f; f = new Fight; ++t.Fights; alive.clear(); }
        else if (c == 'T') { double a; in >> ms >> fighting >> a; area = float(a); }
        else if (c == 'E') { Un u; in >> u.G >> u.Entry >> u.Health >> u.CastLeft; es.push_back(u); }
        else if (c == 'D') { De d; in >> d.B >> d.Spec >> d.Rate; ds.push_back(d); }
        else if (c == 'H') { uint64 b, g, s; in >> b >> g >> s; f->Dealt[{ b, g }] = s; }
    }
    step();
    std::printf("fights %d, effigies %d, orders on an effigy %d (dealer and effigy pairs %zu), dealers' time on one %.0f s of %.0f (%.0f%%)\n", t.Fights, t.Eff, t.Visits, t.Pairs.size(), t.SecOn, t.Sec, 100 * t.SecOn / t.Sec);
    for (auto& [k, n] : t.Turns) { auto& v = t.Held[k]; std::sort(v.begin(), v.end()); std::printf("  %-22s %4d  held before it: median %.1f s, under 3 s %d\n", k.c_str(), n, v[v.size() / 2], int(std::count_if(v.begin(), v.end(), [](float x) { return x < 3.0f; }))); }
}
