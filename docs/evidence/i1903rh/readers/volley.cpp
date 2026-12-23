// volley.cpp IN.txt SEEDS: the recorded +24 volleys of Rotten Mushrooms (volley_in.py), each played SEEDS times through the real soak and dispel planners:
// circles drawn by the script's law (one a tick, or two; evenly over a disk of 31 yd), members walk at their orders, a touch leaves
// a stack, the cures come as the planner orders them. The recorded health changes of each member run on, its recorded Toxic Spores taken out
// and the played ones put in. -DOLD_RULE: the planners before the change, Anti-Magic Shell and Blessing of Sacrifice at their recorded times.
#include "BotDispelPlanner.h"
#include "BotOrderBoard.h"
#include "BotSoakPlanner.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
namespace SP = BotSoakPlan; namespace DP = BotDispelPlan; namespace BO = BotOrder;
constexpr uint32 Spores = 1234846, Cleanse = 4987, Stoneform = 20594, Totem = 383013, T0 = 10000000;
constexpr float Tick[] = { 5.3f, 11.4f, 9.9f, 11.4f, 11.4f };  // the recorded lower quartile of a tick: one stack
ObjectGuid G(uint64 n) { ObjectGuid g; g.SetRawValue(1, n); return g; }
struct Ev { int At; float Pct; int Spore; };  // 1: a recorded Toxic Spores tick, 2: a heal of the healer at one member: it goes to the lowest one
struct Mem { float Start = 100; bool Dead = false; float Loss = 120, Heal = 5, Rec = 100, RecSpore = 0; std::vector<Ev> Evs; };
struct Volley { int N = 0, Land = 0, Circles = 6, Soaks = 0, BurstEnd = 0; std::vector<std::pair<int, int>> Sac; std::vector<int> Ams; Mem M[5]; };
struct Pull { std::string Id; std::vector<Volley> V; };
struct Body { float X = 0, Y = 0, HX = 0, HY = 0, Hp = 100; uint32 Stacks = 0; int Left = 0, Next = 0, Immune = 0, Delay = 0; float Took = 0; uint32 Gains = 0, Refused = 0; };
int main(int argc, char** argv)
{
    std::ifstream in(argv[1]); std::vector<Pull> pulls; std::string line; int member = 0;
    while (std::getline(in, line))
    {
        std::istringstream s(line); std::string k; s >> k;
        if (k == "pull") { pulls.push_back({}); s >> pulls.back().Id; }
        else if (k == "volley") { Volley v; s >> v.N >> v.Land >> v.Circles >> v.Soaks >> v.BurstEnd; pulls.back().V.push_back(v); }
        else if (k == "sac") { int a, b; s >> a >> b; pulls.back().V.back().Sac.push_back({ a, b }); }
        else if (k == "ams") { int a; s >> a; pulls.back().V.back().Ams.push_back(a); }
        else if (k == "member") { s >> member; Mem& m = pulls.back().V.back().M[member]; int d; s >> m.Start >> d >> m.Loss >> m.Heal >> m.Rec >> m.RecSpore; m.Dead = d; }
        else if (k == "ev") { std::string e; while (s >> e) { Ev v; int sp; if (sscanf(e.c_str(), "%d:%f:%d", &v.At, &v.Pct, &sp) == 3) { v.Spore = sp; pulls.back().V.back().M[member].Evs.push_back(v); } } }
    }
    int const seeds = argc > 2 ? atoi(argv[2]) : 50;
    SP::Config const soakConfig; DP::Config const dispelConfig;
    for (Pull const& p : pulls)
        for (int seed = 0; seed < seeds; ++seed)
        {
            std::map<std::pair<int, uint32>, int64> ready;     // (member, spell) -> pull time
            for (Volley const& v : p.V)
            {
                std::mt19937 rng(uint32(seed * 1000 + v.N)); std::uniform_real_distribution<float> u(0.f, 1.f);
                auto const disk = [&](float r) { float const a = u(rng) * 6.2832f, d = std::sqrt(u(rng)) * r; return std::pair{ std::cos(a) * d, std::sin(a) * d }; };
                Body b[5]; auto const [bx, by] = disk(12.f);
                for (int i = 0; i < 5; ++i)
                {
                    float const a = u(rng) * 6.2832f, d = i == 1 || i == 2 ? 10.f + 12.f * u(rng) : 4.f;
                    b[i].X = b[i].HX = bx + std::cos(a) * d; b[i].Y = b[i].HY = by + std::sin(a) * d; b[i].Hp = v.M[i].Start;
                }
                struct Circle { float X, Y; int At; bool Gone = false; }; std::vector<Circle> cs;
                for (int t = 0; t < 6; ++t) for (int n = 0; n < v.Circles / 6; ++n) { auto const [x, y] = disk(31.f); cs.push_back({ x, y, -17500 + t * 1100 }); }
                BO::Board board; SP::State soakState; DP::State dispelState; SP::Lane soak(board, soakState); DP::Lane dispel(board, dispelState);
                std::map<uint64, int> fireAt; std::vector<int> pulses; int gcd[5] = {}; float recHp[5]; std::size_t next[5] = {}; bool sacDone = false; bool down[5] = {};
                for (int i = 0; i < 5; ++i) recHp[i] = v.M[i].Start;
                auto const cureAll = [&](int i, uint32 now) { b[i].Stacks = 0; b[i].Left = 0; dispel.AuraEnded(G(i + 1), Spores, G(99), false, now); };
                for (int t = -18300; t < 0; t += 50)
                {
                    uint32 const now = T0 + uint32(v.Land + t); int64 const at = v.Land + t;
                    for (int i = 0; i < 5; ++i)
                    {
                        for (; next[i] < v.M[i].Evs.size() && v.M[i].Evs[next[i]].At <= t; ++next[i])
                        {
                            Ev const& e = v.M[i].Evs[next[i]];
                            recHp[i] = std::clamp(recHp[i] + e.Pct, 0.f, 100.f);
                            if (e.Spore == 2) { int low = i; for (int j = 1; j < 5; ++j) if (!v.M[j].Dead && !down[j] && b[j].Hp < b[low].Hp) low = j; b[low].Hp = std::min(b[low].Hp + e.Pct, 100.f); }
                            else if (!e.Spore) { b[i].Hp = std::min(b[i].Hp + e.Pct, 100.f); }
                        }
                        if (b[i].Immune > 0) b[i].Immune -= 50;
                        if (b[i].Stacks)
                        {
                            b[i].Left -= 50; b[i].Next -= 50;
                            if (b[i].Next <= 0) { b[i].Hp -= Tick[i] * b[i].Stacks; b[i].Took += Tick[i] * b[i].Stacks; b[i].Next += 2000; }
                            if (b[i].Left <= 0) cureAll(i, now);
                        }
                        if (i && b[i].Hp <= 0) down[i] = true;
                        if (gcd[i] > 0) gcd[i] -= 50;
                    }
                    auto const alive = [&](int i) { return !v.M[i].Dead && !down[i]; };
#ifdef OLD_RULE
                    for (int a : v.Ams) if (a <= t && a + 50 > t) b[0].Immune = 7000;
                    for (auto const& [a, m] : v.Sac) if (a <= t && a + 50 > t) { b[m].Immune = 12000; cureAll(m, now); }
#endif
                    if (!pulses.empty() && pulses.front() <= t)
                    {
                        pulses.erase(pulses.begin()); int best = -1;
                        for (int i = 0; i < 5; ++i) if (b[i].Stacks && (best < 0 || u(rng) < .5f)) best = i;
                        if (best >= 0) cureAll(best, now);
                    }
                    // the planners
                    if ((t + 18300) % 100 == 0)
                    {
                        int const burst = t > -18200 && t < v.BurstEnd ? v.BurstEnd - t : 0;
                        auto const hitsOf = [&](int i) { std::vector<SP::PartyHit> h; if (burst) h.push_back({ uint32(burst), 0, 30.f * float(burst) / 5000.f }); h.push_back({ uint32(-t), 8000, v.M[i].Loss }); return h; };
                        auto const readyIn = [&](int i, uint32 s) { auto const f = ready.find({ i, s }); return f == ready.end() ? 0u : uint32(std::max<int64>(0, f->second - at)); };
                        // dispels
                        DP::Snapshot ds; ds.NowMs = now; ds.Parties = { G(50) };
                        for (int i = 0; i < 5; ++i)
                        {
                            DP::Member m; m.Guid = G(i + 1); m.Name = "m"; m.Party = G(50); m.Alive = alive(i); ds.Members.push_back(m);
                            DP::Agent a; a.Bot = G(i + 1); a.Name = "m"; a.Party = G(50); a.Alive = alive(i); a.Healer = i == 1;
                            DP::Dispeller own; own.Spell = Stoneform; own.TypeMask = 1u << 4; own.OwnOnly = true; own.RecoveryMs = 120000; own.ReadyInMs = readyIn(i, Stoneform); a.Spells.push_back(own);
                            if (i == 1) { DP::Dispeller c; c.Spell = Cleanse; c.TypeMask = 1u << 4; c.RecoveryMs = 8000; c.ReadyInMs = readyIn(1, Cleanse); a.Spells.push_back(c); }
                            if (i == 2) { DP::Dispeller c; c.Spell = Totem; c.TypeMask = 1u << 4; c.RecoveryMs = 120000; c.GroupRadiusYd = 30.f; c.ReadyInMs = readyIn(2, Totem); a.Spells.push_back(c); }
                            for (int j = 0; j < 5; ++j) if (j != i && b[j].Stacks && alive(j)) a.InReach.push_back({ G(j + 1), std::hypot(b[i].X - b[j].X, b[i].Y - b[j].Y) });
                            ds.Agents.push_back(a);
                            if (!b[i].Stacks || !alive(i)) continue;
                            DP::Application x; x.Bearer = G(i + 1); x.Aura = Spores; x.Caster = G(99); x.Type = 4; x.RemainingMs = b[i].Left; x.Stacks = uint8(b[i].Stacks);
                            float const per = Tick[i] * b[i].Stacks; x.LossPct = per * (1 + std::max(0, b[i].Left - b[i].Next) / 2000); x.LeftPct = b[i].Hp - x.LossPct;
                            x.BurstMs = uint32(burst); if (burst > b[i].Next) x.BurstLossPct = per * (1 + (burst - b[i].Next) / 2000);
                            SP::Member r; r.HealthPct = b[i].Hp; r.HealPctPerSec = v.M[i].Heal; r.Hits = hitsOf(i); r.Touches = { { Spores, 1, uint32(b[i].Left), x.LossPct * 1000.f / float(b[i].Left), 1000, 0 } };
                            x.HitRisk = SP::CarryRisk(r, Spores, soakConfig);
                            if (b[i].Hp >= 45.f && -t > 2500)
                            {
                                x.Gathers = soak.Gathers(G(i + 1), Spores, now);
#ifndef OLD_RULE
                                x.OpenMs = std::min<uint32>(soak.OpenMs(G(50), Spores, now), uint32(-t - 2500));
#endif
                            }
                            ds.Applications.push_back(x);
                        }
                        dispel.Sweep(ds, dispelConfig); auto needs = DP::FindNeeds(ds, dispel, dispelConfig); auto orders = DP::PlanDispels(ds, dispel, dispelConfig, needs);
                        DP::ProjectRemovals(ds, dispel, dispelConfig, orders, needs); dispel.Commit(ds, std::move(orders), std::move(needs));
                        for (BO::Order& o : board.Of(BO::OrderKind::Dispel)) if (o.State == BO::OrderState::Issued)
                        { board.SetState(o, BO::OrderState::Accepted, BO::Reason::None, now); fireAt[o.Id] = t + (o.Spell == Stoneform ? 150 : 100 + int(u(rng) * 1000)); }
                        // soaks
                        SP::Snapshot ss; ss.NowMs = now; ss.Parties = { G(50) };
                        for (int i = 0; i < 5; ++i)
                        {
                            SP::Member m; m.Guid = G(i + 1); m.Name = "m"; m.Party = G(50); m.Alive = alive(i); m.Tank = i == 0; m.Healer = i == 1; m.X = b[i].X; m.Y = b[i].Y;
                            m.RunSpeed = 7.f; m.WorkX = bx; m.WorkY = by; m.WorkStands = i == 1 || i == 2; m.WorkYd = m.WorkStands ? 30.f : 5.f; m.HealthPct = std::max(1.f, b[i].Hp);
                            m.AuraStacks = { { Spores, b[i].Stacks } }; m.Hits = hitsOf(i); m.HealPctPerSec = v.M[i].Heal;
                            m.Touches = { { Spores, b[i].Stacks, uint32(std::max(0, b[i].Left)), Tick[i], 2000, 12000, true } };
#ifndef OLD_RULE
                            m.ImmuneMs = uint32(std::max(0, b[i].Immune)); m.ShellReady = i == 0 && !m.ImmuneMs && !readyIn(0, 48707);
#endif
                            ss.Members.push_back(m);
                        }
                        for (std::size_t n = 0; n < cs.size(); ++n) if (!cs[n].Gone && cs[n].At <= t)
                        {
                            SP::Cast c; c.Party = G(50); c.Caster = c.CastId = G(200 + n); c.CasterEntry = 1; c.Spell = 1234740; c.X = cs[n].X; c.Y = cs[n].Y; c.Radius = 2.f; c.RuleSoakers = 1; c.AtCaster = c.Standing = true;
                            c.PreferLowAura = Spores; c.RemainingMs = cs[n].At + 12000 - t; c.AgeMs = uint32(t - cs[n].At); c.BurstMs = uint32(burst); ss.Casts.push_back(c);
                        }
#ifndef OLD_RULE
                        {
                            bool const group = (alive(2) && !readyIn(2, Totem)) || pulses.size() > 1;
                            uint32 open = 0;
                            for (SP::Cast const& c : ss.Casts)
                                if (c.BurstMs || !std::ranges::any_of(soak.Orders(), [&](SP::Order const& o) { return o.Soak.CastId == c.CastId && SP::IsOpen(o.State); })) open = std::max(open, c.BurstMs + 1500);
                            SP::TouchField f{ G(50), Spores }; if (open) f.OpenUntilMs = now + open; f.NextMs = now + uint32(t + 40100);
                            soak.SetFields({ f });
                            // Blessing of Sacrifice for the coming bellow: as early as it still stands over it while circles wait
                            if (!sacDone && !v.Sac.empty())
                            {
                                auto const [a, m] = v.Sac.front();
                                if ((open && !group && m && -t + 1000 <= 12000) || t >= a) { sacDone = true; b[m].Immune = 12000; cureAll(m, now); }
                            }
                        }
#endif
                        soak.Sweep(ss, soakConfig); std::vector<SP::Gathering> g; auto so = SP::PlanSoaks(ss, soak, soakConfig, &g); soak.SetGathering(std::move(g)); soak.Commit(ss, std::move(so));
                        for (BO::Order& o : board.Of(BO::OrderKind::Soak)) if (o.State == BO::OrderState::Issued) { board.SetState(o, BO::OrderState::Accepted, BO::Reason::None, now); b[o.Bot.GetCounter() - 1].Delay = 200; }
#ifndef OLD_RULE
                        if (alive(0) && !readyIn(0, 48707) && b[0].Immune <= 0) if (int32 const ms = soak.NextTouchMs(G(1), G(50), now); ms >= 0 && ms <= 400) { b[0].Immune = 7000; ready[{ 0, 48707 }] = at + 40000; }
#endif
                    }
                    for (auto it = fireAt.begin(); it != fireAt.end();)
                    {
                        if (it->second > t) { ++it; continue; }
                        BO::Order* const o = board.Find(it->first); it = fireAt.erase(it);
                        if (!o || o->State != BO::OrderState::Accepted) continue;
                        int const who = int(o->Bot.GetCounter()) - 1, on = int(o->Target.GetCounter()) - 1; uint32 const spell = o->Spell; if (!alive(who)) continue;
                        ready[{ who, spell }] = at + (spell == Cleanse ? 8000 : 120000);
                        dispel.Fire(G(who + 1), "m", G(50), G(on + 1), "m", spell, now);
                        if (spell == Totem) { for (int n = 0; n < 4; ++n) pulses.push_back(t + 200 + n * 1500); continue; }
                        dispel.Outcome(G(who + 1), "m", G(50), spell, G(on + 1), "m", { { Spores, G(99), true } }, now); cureAll(on, now);
                    }
                    // the walk and the touches
                    for (int i = 0; i < 5; ++i)
                    {
                        if (!alive(i)) continue;
                        if (b[i].Delay > 0) { b[i].Delay -= 50; } else
                        {
                            SP::Order const* const o = soak.OpenOrderOf(G(i + 1)); float gx = b[i].X, gy = b[i].Y;
                            if (o) { gx = o->Soak.X; gy = o->Soak.Y; } else if (i != 1 && i != 2) { gx = b[i].HX; gy = b[i].HY; }
                            float const d = std::hypot(gx - b[i].X, gy - b[i].Y), step = std::min(d, .35f); if (d > .01f) { b[i].X += (gx - b[i].X) / d * step; b[i].Y += (gy - b[i].Y) / d * step; }
                        }
                        for (std::size_t n = 0; n < cs.size(); ++n) if (!cs[n].Gone && cs[n].At <= t && std::hypot(cs[n].X - b[i].X, cs[n].Y - b[i].Y) <= 2.f)
                        {
                            cs[n].Gone = true; soak.Land(G(200 + n), G(200 + n), { G(i + 1) }, now);
                            if (b[i].Immune > 0) { ++b[i].Refused; continue; }
                            ++b[i].Gains; if (!b[i].Stacks) { b[i].Next = 0; } ++b[i].Stacks; b[i].Left = 12000;
                        }
                    }
                }
                printf("R %s %d %d %d", p.Id.c_str(), v.N, v.Circles, seed);
                int missed = 0; for (Circle const& c : cs) missed += !c.Gone;
                for (int i = 0; i < 5; ++i) printf(" %d:%.0f:%.0f:%.0f:%.0f:%u:%u:%u", v.M[i].Dead ? 1 : down[i] ? 2 : 0, v.M[i].Rec, recHp[i], b[i].Hp, b[i].Took, b[i].Gains, b[i].Refused, b[i].Stacks);
                printf(" %d\n", missed);
            }
        }
}
