// soak_replay sets.txt [away tank healer ranged] : the soak planner over the stored sets. Members walk 7 yd a second to their circle and back to the boss, which
// stands 10 s as in the fights; no other mechanic moves them. Prints the order, not the result: circles by role, seconds from work, yards, circles lost.
#include "BotSoakPlanner.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
using namespace BotSoakPlan;
struct Mem { std::string Spec; char Role; float X, Y; }; struct Circ { float At, X, Y; std::string Who; };
struct Set { std::string Id; int Level; float T, BX, BY; std::vector<Mem> M; std::vector<Circ> C; };
static ObjectGuid G(uint64 v) { ObjectGuid g; g.SetRawValue(1, v); return g; }
template <typename M> void Work(M& m, char role, float bx, float by)
{ if constexpr (requires { m.WorkYd; }) { m.WorkX = bx; m.WorkY = by; bool st = role == 'R' || role == 'H'; m.WorkYd = st ? 30.f : 8.f; m.WorkStands = st; } }
template <typename C> void Args(C& c, int n, char** a)
{ if constexpr (requires { c.AwayCost; }) { if (n > 2) c.AwayCost = atof(a[2]); if (n > 3) c.AwayTankCost = atof(a[3]); if (n > 4) c.AwayHealerCost = atof(a[4]); if (n > 5) c.AwayRangedCost = atof(a[5]); } }
int main(int n, char** a)
{
    std::ifstream in(a[1]); std::string l; std::vector<Set> sets;
    while (std::getline(in, l)) { std::istringstream s(l); std::string k; s >> k;
        if (k == "SET") { Set x; int c; s >> x.Id >> x.Level >> x.T >> x.BX >> x.BY >> c; sets.push_back(x); }
        else if (k == "M") { Mem m; s >> m.Spec >> m.Role >> m.X >> m.Y; sets.back().M.push_back(m); }
        else { Circ c; s >> c.At >> c.X >> c.Y >> c.Who; sets.back().C.push_back(c); } }
    struct Sum { int N = 0, C = 0, MaxStacks = 0; float Yd = 0, Away = 0, Tick = 0, Fight = 0; std::map<int,int> St; }; std::map<std::string, Sum> R; int lost = 0, all = 0;
    std::map<std::string, float> loss{{"Arms",200},{"Blood",60},{"Brewmaster",40},{"Elemental",180},{"Feral",160},{"Holy",200},{"Outlaw",128},{"Restoration",180},{"Subtlety",110}};
    for (Set const& s : sets)
    {
        BotOrder::Board board; State state; Lane lane(board, state); Config cfg; Args(cfg, n, a);
        struct Now { float X, Y; std::vector<uint32> St; int Max = 0; }; std::vector<Now> p; for (Mem const& m : s.M) p.push_back({m.X, m.Y, {}});
        std::vector<int> gone(s.C.size(), 0); uint32 left[8] = {};
        for (uint32 t = 0; t < 18000; t += 50)
        {
            uint32 const now = 100000 + t; Snapshot sn; sn.NowMs = now; sn.Parties = { G(900) };
            for (std::size_t i = 0; i < s.M.size(); ++i)
            {
                if (now >= left[i]) p[i].St.clear();
                Member m; m.Guid = G(1 + i); m.Name = s.M[i].Spec; m.Party = G(900); m.Tank = s.M[i].Role == 'T'; m.Healer = s.M[i].Role == 'H'; m.X = p[i].X; m.Y = p[i].Y;
                Work(m, s.M[i].Role, s.BX, s.BY); uint32 st = uint32(p[i].St.size()); m.AuraStacks = { { 1u, st } }; m.HealPctPerSec = 12;
                float const scale = s.Level >= 24 ? 1.f : .65f; if (t < 14200) m.Hits = { { 14200 - t, 8000, loss[s.M[i].Spec] * scale } };
                m.Touches = { { 1, st, st ? left[i] - now : 0, (m.Tank ? 2.f : 5.f) * scale, 2000, 12000, true } }; sn.Members.push_back(m);
            }
            for (std::size_t c = 0; c < s.C.size(); ++c) if (!gone[c] && s.C[c].At * 1000 <= t)
            {
                int32 rem = int32(s.C[c].At * 1000) + 12000 - int32(t); if (rem <= 0) { gone[c] = 2; ++lost; continue; }
                Cast k; k.Party = G(900); k.Caster = k.CastId = G(500 + c); k.Spell = 7; k.X = s.C[c].X; k.Y = s.C[c].Y; k.Radius = 2; k.RuleSoakers = 1; k.AtCaster = k.Standing = true; k.PreferLowAura = 1; k.RemainingMs = rem; k.AgeMs = 12000 - rem; sn.Casts.push_back(k);
            }
            if (t % 100 == 0) { lane.Sweep(sn, cfg); lane.Commit(sn, PlanSoaks(sn, lane, cfg)); }
            for (std::size_t i = 0; i < s.M.size(); ++i)
            {
                Sum& r = R[s.M[i].Spec]; char const role = s.M[i].Role; bool const st = role == 'R' || role == 'H'; float const reach = st ? 30.f : 8.f;
                Order const* o = lane.OpenOrderOf(G(1 + i)); float tx = s.BX, ty = s.BY, stop = reach - .5f;
                if (o) { board.Ack(o->Id, Reason::None, now); lane.Fire(o->Id, now); tx = o->Soak.X; ty = o->Soak.Y; stop = 1.9f; }
                float d = std::hypot(tx - p[i].X, ty - p[i].Y); bool moved = false;
                if (d > stop) { float w = std::min(.35f, d - stop + .01f); p[i].X += (tx - p[i].X) / d * w; p[i].Y += (ty - p[i].Y) / d * w; r.Yd += w; moved = true; }
                if (st ? moved : std::hypot(s.BX - p[i].X, s.BY - p[i].Y) > reach + .3f) r.Away += .05f;
                r.Tick += .05f * p[i].St.size();
                for (std::size_t c = 0; c < s.C.size(); ++c) if (!gone[c] && s.C[c].At * 1000 <= t && std::hypot(s.C[c].X - p[i].X, s.C[c].Y - p[i].Y) <= 2.0f)
                { gone[c] = 1; ++r.C; p[i].St.push_back(1); left[i] = now + 12000; lane.Land(G(500 + c), G(500 + c), { G(1 + i) }, now); p[i].Max = std::max<int>(p[i].Max, p[i].St.size()); }
            }
        }
        all += s.C.size(); for (std::size_t i = 0; i < s.M.size(); ++i) { Sum& r = R[s.M[i].Spec]; ++r.N; ++r.St[p[i].Max]; r.MaxStacks = std::max(r.MaxStacks, p[i].Max); }
    }
    float w = 0; for (auto const& [k, r] : R) w += r.Away * (k == "Holy" || k == "Restoration" ? .15f : k == "Elemental" ? .5f : 1.f);
    printf("%zu sets, %d circles, %d lost, seconds from work a set %.2f (a healer's at 0.15, a ranged dealer's at 0.5)\n", sets.size(), all, lost, w / sets.size());
    for (auto const& [k, r] : R) { printf("%-12s sets %3d circles a set %.2f away s a set %.2f yd %.1f stack-seconds %.1f most stacks %d (4 or more in", k.c_str(), r.N, float(r.C) / r.N, r.Away / r.N, r.Yd / r.N, r.Tick / r.N, r.MaxStacks); int q = 0; for (auto [x, y] : r.St) if (x >= 4) q += y; printf(" %d)\n", q); }
}
