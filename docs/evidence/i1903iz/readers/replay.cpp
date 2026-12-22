// replay.cpp IN.txt [quiet]: the recorded pulls of The Hoardmonger (replay_in.py) through the real PlanSequence and PlanFight, with the planners before (-DOLD_PLAN) and of this tree. The plan is made as a bellow
// is scheduled and as it lands, from the recorded bellow times, boss health and own defensives; the raid cooldowns are the replay's own. Out: the raid cooldown of each bellow.
#include "BotCooldownPlanner.h"
#include "BotResourcePlanner.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
using namespace BotCooldownPlan;
struct Own { char const* Name; int Member; uint32 Recovery; float Share; uint32 Duration; };
Own const Owns[] = { { "Astral", 0, 90000, .4f, 12000 }, { "DbtS", 1, 120000, .3f, 8000 }, { "Feint", 2, 15000, .4f, 6000 }, { "SurvInst", 3, 180000, .5f, 6000 }, { "Barkskin", 3, 60000, .2f, 8000 } };
constexpr uint32 T0 = 1000000, Lead = 2000, Same = 5000;
struct Pull { std::string Head, Res; std::vector<uint32> Land, Plans; std::vector<std::pair<uint32, double>> Boss; std::vector<std::pair<std::string, int>> Pressed, Spent; struct Off { std::string Name; uint32 At; bool Fatal; }; std::vector<Off> Offs; std::map<int, std::string> Real; };
ObjectGuid G(uint64 n) { ObjectGuid g; g.SetRawValue(1, n); return g; }
int main(int argc, char** argv)
{
    std::ifstream in(argv[1]); std::string line; std::vector<Pull> pulls;
    while (std::getline(in, line))
    {
        std::istringstream s(line); std::string k; s >> k;
        if (k == "pull") { pulls.push_back({}); std::string t, r, p, q; s >> t >> r >> p >> q; pulls.back().Head = t + " " + r + " " + p; pulls.back().Res = q; continue; }
        Pull& p = pulls.back(); uint32 v; std::string n;
        if (k == "land") while (s >> v) p.Land.push_back(v);
        if (k == "plans") while (s >> v) p.Plans.push_back(v);
        if (k == "boss") { double h; while (s >> v >> h) p.Boss.push_back({ v, h / 1e6 }); }
        if (k == "own") { int t; s >> n >> t; p.Pressed.push_back({ n, t }); }
        if (k == "spent") { int t; s >> n >> t; p.Spent.push_back({ n, t }); }
        if (k == "off") { int f; s >> n >> v >> f; p.Offs.push_back({ n, v, f != 0 }); }
        if (k == "real") { int b; s >> n >> b; p.Real[b] += (p.Real[b].empty() ? "" : "+") + n; }
    }
    bool const quiet = argc > 2; std::map<int, int> covered, reached; int same = 0, rows = 0, spent = 0, twoLater = 0;
    for (Pull const& p : pulls)
    {
        struct Raid { char const* Name; uint32 Spell; uint32 Recovery; uint64 Holder; int64 Ready; };
        std::vector<Raid> raid = { { "HTT", 108280, 120000, 1, 0 }, { "SLT", 98008, 180000, 1, 0 }, { "Rally", 97462, 180000, 2, 0 } };
        for (Raid& r : raid) for (auto const& [n, t] : p.Spent) if (n == r.Name) r.Ready = std::max<int64>(r.Ready, int64(t) + r.Recovery);
        std::map<int, std::string> given; std::string off; std::vector<PlanRow> plan; std::size_t nextPlan = 0, nextOff = 0;
        auto const boss = [&](uint32 now) { double h = 1; for (auto const& [t, v] : p.Boss) if (t <= now) h = v; return h; };
        for (uint32 now = 0; now < p.Land.back() + 4000; now += 100)
        {
            bool replan = false; while (nextPlan < p.Plans.size() && p.Plans[nextPlan] <= now) { replan = true; ++nextPlan; }
            // the plan's own causes, for a pull whose recorded plan went another way: a bellow is scheduled, a bellow landed
            for (uint32 const l : p.Land) replan |= (now >= l - 3000 && now - 100 < l - 3000) || (now >= l && now - 100 < l);
            for (; nextOff < p.Offs.size() && p.Offs[nextOff].At <= now; ++nextOff)
                for (Raid& r : raid) if (p.Offs[nextOff].Name == r.Name && r.Ready <= now)
                {
                    // held for a later bellow of the plan (HoldsOwnCooldowns): the old rule let it go at a member's 25 percent, the new one when it dies
                    bool const held = std::any_of(plan.begin(), plan.end(), [&](PlanRow const& row) { return row.Spell == r.Spell && T0 + now + r.Recovery > row.StartMs - Lead; });
                    r.Ready = now + r.Recovery; replan = true; spent += held; off += std::string(" ") + r.Name + "@" + std::to_string(now / 1000) + "s spent";
                }
            if (replan)
            {
                std::vector<UpcomingWindow> windows; std::size_t next = 0;
                while (next < p.Land.size() && p.Land[next] <= now + 3000) ++next;          // its next turn is scheduled as a cast begins
                if (next >= p.Land.size()) next = p.Land.size() - 1;
                uint32 const base = p.Land[next];
                double const h = boss(now); uint32 left = now >= 15000 && h < 1 ? uint32(h * now / (1 - h)) : 0;
                if (!left) left = (base > now ? base - now : 0) + 10000 + 3 * 40100;
                auto const add = [&](uint64 key, uint32 land, bool expected)
                {
                    UpcomingWindow w; w.Key = key; w.Party = G(900); w.StartMs = T0 + land; w.EndMs = w.StartMs + 10000; w.Weight = 2540000; w.Projected = 1160000; w.Expected = expected; windows.push_back(w);
                };
                for (std::size_t i = 1; i < p.Land.size(); ++i)                                                          // being cast: only a window with a row is still planned
                    if (i < next && p.Land[i] + 3000 > now && !given.count(int(i) + 1) && std::any_of(plan.begin(), plan.end(), [&](PlanRow const& r) { return std::abs(int64(r.StartMs) - T0 - p.Land[i]) < Same; }))
                        add(i + 1, p.Land[i], false);
                if (next >= 1 && base > now) add(next + 1, base, false);
                for (uint32 turn = 1; turn <= 12; ++turn)
                {
                    uint32 const land = base + turn * 40100; bool const past = land + 10000 > now + left;
#ifdef OLD_PLAN
                    if (past) break;
#else
                    if (past && TurnChance(int64(land) + 10000 - now, left) <= 0) break;
#endif
                    if (land <= now) continue;
                    add(next + 1 + turn, land, true);
#ifndef OLD_PLAN
                    windows.back().PastEnd = past;
#endif
                }
                std::vector<BotDefensivePlan::BurstWindow> spans; for (UpcomingWindow const& w : windows)
#ifdef OLD_PLAN
                    spans.push_back({ w.StartMs, w.EndMs });
#else
                    if (!w.PastEnd)
                    {
                        spans.push_back({ w.StartMs, w.EndMs });
                    }
#endif
                std::map<int, std::vector<BotDefensivePlan::Defensive>> mine;
                for (Own const& o : Owns)
                {
                    int64 ready = 0; for (auto const& [n, t] : p.Pressed) if (n == o.Name && t <= int64(now)) ready = std::max<int64>(ready, int64(t) + o.Recovery);
                    mine[o.Member].push_back({ uint32(&o - Owns) + 1, ready > int64(now) ? uint32(ready - now) : 0, o.Duration, o.Recovery, 0, o.Share });
                }
                for (UpcomingWindow& w : windows)
                {
                    float cover = 0; int guarded = 0;
                    for (auto const& [member, defensives] : mine)
                    {
                        float best = 0; for (auto const& use : BotDefensivePlan::PlanFight({}, defensives, T0 + now, 500, spans, member == 3, 0)) if (use.StartMs == w.StartMs) best = std::max(best, Owns[use.Spell - 1].Share);
                        cover += best / 4; guarded += best > 0;
                    }
                    w.Cover = cover;
                }
                std::vector<Agent> agents(2); agents[0].Bot = G(1); agents[0].Name = "Shaman"; agents[0].Healer = true; agents[1].Bot = G(2); agents[1].Name = "Warrior";
                for (Agent& a : agents) a.Party = G(900);
                for (Raid const& r : raid) agents[r.Holder - 1].Cooldowns.push_back({ r.Spell, r.Ready > int64(now) ? uint32(r.Ready - now) : 0, r.Recovery, 10000, true, true });
                plan = PlanSequence(windows, agents, T0 + now, Lead);
            }
            for (PlanRow const& row : plan)
            {
                int const n = int(row.WindowKey); uint32 const land = row.StartMs - T0;
                if (now + Lead < land || now >= land + 3000 || std::size_t(n) > p.Land.size() || std::abs(int64(p.Land[n - 1]) - land) > Same) continue;
                for (Raid& r : raid) if (r.Spell == row.Spell && r.Ready <= now) { r.Ready = now + r.Recovery; given[n] += (given[n].empty() ? "" : "+") + std::string(r.Name); }
            }
        }
        std::string out;
        for (std::size_t n = 2; n <= p.Land.size(); ++n)
        {
            ++reached[int(n)]; covered[int(n)] += given.count(int(n)); out += " " + std::to_string(n) + ":" + (given.count(int(n)) ? given[int(n)] : "-");
            auto const real = p.Real.find(int(n)); ++rows; same += given.count(int(n)) == (real != p.Real.end());
        }
        if (!quiet) std::cout << p.Head << " " << p.Res << " |" << out << " |" << off << "\n";
    }
    std::cout << "bellows with a raid cooldown, of the bellows the pulls reached:"; for (auto const& [n, c] : reached) std::cout << " " << n << ": " << covered[n] << "/" << c << ";";
    std::cout << " | held cooldowns spent outside the plan " << spent << " | bellow covered or not as recorded " << same << " of " << rows << "\n";
}
