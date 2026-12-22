// replay.cpp IN.txt SEEDS: the soak planner (BotSoakPlanner.cpp) on the recorded pulls of The Hoardmonger. A model: the growth times, bellows, health readings, deaths and defensives are the recording's (replay_in.py); the spots are drawn evenly
// over the room as the boss script draws them (the recording has none), the members walk at their run speed and go back to the boss, and the dispels are two cures of 8 s and one group cure of 120 s that takes a member every 1.3 s.
// With the new planner a member that still collects circles gets no single cure (health at least 45 %, the next hit more than 2.5 s away) and the bearer its spores cost most at the coming hits comes first.
// Output, a line each: THROW pull seed bellow-before role ticks-from-the-first-throw-to-3-s-after-the-last ticks-in-the-3-s-before | STEP pull seed grown role age | HIT pull seed bellow role ticks-after-the-hit ticks-in-the-3-s-before | BURST pull seed grown | AWAY pull seed role seconds
#include "BotOrderBoard.h"
#include "BotSoakPlanner.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
using namespace BotSoakPlan;
static ObjectGuid G(uint64 n) { ObjectGuid g; g.SetRawValue(1, n); return g; }
constexpr double LAG = 1.0;   // from the first spores to the first cure of them
struct Spore { double From, To; };
struct M { std::string Role; double Tick, Speed, Heal, Home, Throw, X = 0, Y = 0, HX = 0, HY = 0, Died = 1e9, Away = 0; std::vector<std::pair<double, double>> Hp; std::vector<double> Loss; std::vector<Spore> Sp; std::vector<double> Now; double Cure = 0; };
struct Pull { int Id; double End; std::vector<double> Bel, Mush; std::vector<M> Ms; };
int main(int argc, char** argv)
{
    std::vector<Pull> pulls; std::ifstream in(argv[1]); std::string line; int const seeds = std::atoi(argv[2]);
    while (std::getline(in, line))
    {
        std::istringstream s(line); std::string k; s >> k;
        if (k == "PULL") { Pull p; s >> p.Id >> p.End; pulls.push_back(p); }
        else if (k == "BEL") { double t; while (s >> t) pulls.back().Bel.push_back(t); }
        else if (k == "MUSH") { double t; while (s >> t) pulls.back().Mush.push_back(t); }
        else if (k == "MEM") { M m; s >> m.Role >> m.Tick >> m.Speed >> m.Heal >> m.Home >> m.Throw >> m.Died; pulls.back().Ms.push_back(m); }
        else if (k == "LOSS") { double t; while (s >> t) pulls.back().Ms.back().Loss.push_back(t); }
        else if (k == "HP") { double t, h; while (s >> t >> h) pulls.back().Ms.back().Hp.emplace_back(t, h); }
    }
    constexpr uint32 Aura = 1234846, Spell = 1234740; constexpr double Dt = 0.1;
    for (Pull const& base : pulls) for (int seed = 0; seed < seeds; ++seed)
    {
        Pull p = base; std::mt19937 rnd(p.Id * 1000 + seed); std::uniform_real_distribution<double> U(0, 1);
        BotOrder::Board board; State state; Lane lane(board, state); Config config; ObjectGuid const party = G(900);
#ifndef OLD_PLAN
        if (char const* e = std::getenv("RISK")) config.RiskCost = std::atof(e);
        if (char const* e = std::getenv("FLOOR")) config.RiskFloorPct = std::atof(e);
        if (char const* e = std::getenv("TANKN")) config.TankSoakStacks = std::atoi(e);
        if (char const* e = std::getenv("SPARE")) config.TankSoakSpareMs = std::atoi(e);
        if (char const* e = std::getenv("TANKHP")) config.TankSoakHealthPct = std::atof(e);
#endif
        if (char const* e = std::getenv("DEALER")) config.DamageDealerCost = std::atof(e);
        struct Mush { double At, X, Y; bool Grown = false, Gone = false; }; std::vector<Mush> mush;
        for (double t : p.Mush) { double a = U(rnd) * 2 * M_PI, r = 31 * std::sqrt(U(rnd)); mush.push_back({ t, r * std::cos(a), r * std::sin(a) }); }
        double boss = 0; double totem = 0; std::vector<double> pulses;
        double const Thrown[3] = { 1.4, 3.7, 5.9 };
        std::vector<Member> last;
        auto place = [&] { double a = U(rnd) * 2 * M_PI, bx = 9 * std::cos(boss), by = 9 * std::sin(boss); for (M& m : p.Ms) { double b = a + (m.Role == "Tank" ? 0 : m.Role == "Healer" ? 2.0 : M_PI) + 0.4 * (U(rnd) - 0.5); m.HX = bx + m.Home * std::cos(b); m.HY = by + m.Home * std::sin(b); } };
        place(); for (M& m : p.Ms) { m.X = m.HX; m.Y = m.HY; }
        std::size_t cycle = 0;
        for (double t = 0; t < p.End; t += Dt)
        {
            uint32 const now = 100000 + uint32(t * 1000 + .5);
            while (cycle < p.Bel.size() && p.Bel[cycle] < t) { ++cycle; boss = U(rnd) * 2 * M_PI; place(); }
            double const next = cycle < p.Bel.size() ? p.Bel[cycle] : (p.Bel.empty() ? 9 : p.Bel.back()) + 40.1;
            Snapshot snap; snap.NowMs = now; snap.Parties = { party };
            bool any = false;
            for (std::size_t i = 0; i < mush.size(); ++i)
            {
                Mush& u = mush[i];
                if (u.Gone || u.At > t) continue;
                u.Grown = true;
                if (t >= u.At + 12) { u.Gone = true; std::printf("BURST %d %d %.1f\n", p.Id, seed, u.At); continue; }
                Cast c; c.Party = party; c.Caster = c.CastId = G(1000 + i); c.Spell = Spell; c.Radius = 2; c.RuleSoakers = 1; c.AtCaster = c.Standing = true; c.PreferLowAura = Aura; c.RemainingMs = int32((u.At + 12 - t) * 1000); c.AgeMs = uint32((t - u.At) * 1000); c.X = u.X; c.Y = u.Y; snap.Casts.push_back(c); any = true;
            }
            for (std::size_t i = 0; i < p.Ms.size(); ++i)
            {
                M& m = p.Ms[i]; Member s; s.Guid = G(i + 1); s.Party = party; s.Alive = t < m.Died; s.Tank = m.Role == "Tank"; s.Healer = m.Role == "Healer"; s.X = m.X; s.Y = m.Y; s.RunSpeed = m.Speed;
                double hp = 1; for (auto const& [x, h] : m.Hp) { if (x > t) break; hp = h; } s.HealthPct = float(std::max(hp, .01) * 100);
                double to = 0; uint32 stacks = 0; for (Spore const& e : m.Sp) if (e.To > t) { ++stacks; to = std::max(to, e.To); }
                s.AuraStacks = { { Aura, stacks } };
#ifndef OLD_PLAN
                s.HealPctPerSec = float(m.Heal); 
                double const cast = next - 18.8; double from = 0, to2 = 0; int left = 0;
                for (double x : Thrown) if (cast + x > t && cast > 0) { if (!left++) from = cast + x; to2 = cast + x; }
                if (left) s.Hits.push_back({ uint32((from - t) * 1000), uint32((to2 - from) * 1000) + 600, float(m.Throw * left * 0.6) });
                s.Hits.push_back({ uint32((next - t) * 1000), 9000, float(cycle < m.Loss.size() ? m.Loss[cycle] : m.Loss.empty() ? 0 : m.Loss.back()) });
                s.Touches = { { Aura, stacks, uint32(std::max(0.0, to - t) * 1000), float(m.Tick), 2000, 12000, true } };
#endif
                snap.Members.push_back(s);
            }
#ifndef OLD_PLAN
            std::vector<Gathering> gathering; lane.Sweep(snap, config); lane.Commit(snap, PlanSoaks(snap, lane, config, &gathering)); lane.SetGathering(gathering); last = snap.Members;
#else
            lane.Sweep(snap, config); lane.Commit(snap, PlanSoaks(snap, lane, config));
#endif
            for (std::size_t i = 0; i < p.Ms.size(); ++i)
            {
                M& m = p.Ms[i]; if (t >= m.Died) continue;
                Order const* o = lane.OpenOrderOf(G(i + 1)); double gx = m.HX, gy = m.HY;
                if (o && o->State == OrderState::Issued) board.Ack(o->Id, Reason::None, now);
                if (o) { gx = o->Soak.X; gy = o->Soak.Y; }
                double d = std::hypot(gx - m.X, gy - m.Y), step = m.Speed * Dt; if (d > step) { m.X += (gx - m.X) / d * step; m.Y += (gy - m.Y) / d * step; } else { m.X = gx; m.Y = gy; }
                if (d > step) m.Away += Dt;
                for (std::size_t k = 0; k < mush.size(); ++k)
                {
                    Mush& u = mush[k]; if (!u.Grown || u.Gone || std::hypot(u.X - m.X, u.Y - m.Y) > 2) continue;
                    u.Gone = true; bool first = true; for (Spore& e : m.Sp) if (e.To > t) { e.To = t + 12; first = false; } if (first) m.Now.push_back(t); m.Sp.push_back({ t, t + 12 });
                    lane.Land(G(1000 + k), G(1000 + k), { G(i + 1) }, now); std::printf("STEP %d %d %.1f %s %.1f\n", p.Id, seed, u.At, m.Role.c_str(), t - u.At);
                }
            }
            // the cures: the bearer left with the least health first; LAG s after its first spores began
#ifndef OLD_PLAN
            auto worst = [&](bool single = true) -> M* { M* w = nullptr; double low = 1e9; for (std::size_t i = 0; i < p.Ms.size(); ++i) { M& m = p.Ms[i]; bool on = false; for (Spore const& e : m.Sp) if (e.To > t && e.From + LAG <= t) on = true;
                if (!on || t >= m.Died || (single && lane.Gathers(G(i + 1), Aura, now) && last[i].HealthPct >= 45 && last[i].Hits.back().InMs > 2500)) continue;
                double const v = -CarryRisk(last[i], Aura, config); if (v < low) { low = v; w = &m; } } return w; };
#else
            auto worst = [&](bool = true) -> M* { M* w = nullptr; double low = 1e9; for (M& m : p.Ms) { double loss = 0, h = 1; for (auto const& [x, v] : m.Hp) { if (x > t) break; h = v; } bool on = false; for (Spore const& e : m.Sp) if (e.To > t && e.From + LAG <= t) { on = true; loss += m.Tick * (e.To - t) / 2; } if (on && t < m.Died && h * 100 - loss < low) { low = h * 100 - loss; w = &m; } } return w; };
#endif
            auto cure = [&](M* m) { for (Spore& e : m->Sp) if (e.To > t) e.To = t; };
            for (M& m : p.Ms) if ((m.Role == "Tank" || m.Role == "Feral") && t < m.Died && t >= m.Cure) if (M* w = worst()) { cure(w); m.Cure = t + 8; }
            int poisoned = 0; for (M& m : p.Ms) for (Spore const& e : m.Sp) if (e.To > t) { ++poisoned; break; }
            for (M& m : p.Ms) if (m.Role == "Healer" && t < m.Died && t >= totem && poisoned >= 2) { totem = t + 120; pulses = { t, t + 1.3, t + 2.6, t + 3.9 }; }
            for (double& x : pulses) if (x <= t && x >= 0) { x = -1; if (M* w = worst(false)) cure(w); }
        }
        for (std::size_t b = 0; b < p.Bel.size(); ++b) for (M& m : p.Ms) if (m.Died > p.Bel[b] - .3)
        {
            int after = 0, before = 0; for (Spore const& e : m.Sp) for (int k = 1; k <= 6; ++k) { double x = e.From + 2 * k; if (x > e.To + .01) break; if (x > p.Bel[b] && x <= p.Bel[b] + 8) ++after; if (x <= p.Bel[b] && x > p.Bel[b] - 3) ++before; }
            for (double x : m.Now) { if (x > p.Bel[b] && x <= p.Bel[b] + 8) ++after; if (x <= p.Bel[b] && x > p.Bel[b] - 3) ++before; }
            std::printf("HIT %d %d %zu %s %d %d\n", p.Id, seed, b, m.Role.c_str(), after, before);
        }
        for (std::size_t b = 0; b + 1 < p.Bel.size(); ++b) for (M& m : p.Ms) if (double const s = p.Bel[b + 1] - 18.8 + Thrown[0]; m.Died > s - .3)
        {
            double const z = s + Thrown[2] - Thrown[0] + 3; int in = 0, before = 0; for (Spore const& e : m.Sp) for (int k = 1; k <= 6; ++k) { double x = e.From + 2 * k; if (x > e.To + .01) break; in += x > s && x <= z; before += x <= s && x > s - 3; }
            for (double x : m.Now) { in += x > s && x <= z; before += x <= s && x > s - 3; }
            std::printf("THROW %d %d %zu %s %d %d\n", p.Id, seed, b, m.Role.c_str(), in, before);
        }
        for (M& m : p.Ms) std::printf("AWAY %d %d %s %.1f\n", p.Id, seed, m.Role.c_str(), m.Away);
    }
}
