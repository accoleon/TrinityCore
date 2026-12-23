// lust_replay.cpp < feed: which second of a recorded run the raid haste is ordered on, by BotLustSchedule.cpp itself, and the share of the party's
// damage in the 40 s after each order. Fights stay as recorded: the damage a creature still takes is its health, the later waves are the pulls ahead.
// g++ -std=c++20 -O2 -I<directory with a Define.h of the integer types and an empty TC_GAME_API> -I<tree>/src/server/game/Bots lust_replay.cpp <tree>/src/server/game/Bots/BotLustSchedule.cpp
#include "BotLustSchedule.h"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <map>
#include <string>
using namespace BotLustSchedule;
struct C { double a, b, h; unsigned w; bool boss; };
struct Run { std::string name; int level; double dmg; int end; std::vector<C> c; std::vector<double> per; };
struct View { std::vector<double> health; std::vector<Pull> ahead; bool boss = false, settled = true; };
View At(Run const& r, int t)
{
    View v; std::map<unsigned, Pull> later; int newest = -100, n = 0, old = 0, joins = 0;
    for (C const& c : r.c)
    {
        if (c.a <= t && c.b >= t) { v.health.push_back(std::max(1.0, c.h * (c.b - t) / std::max(1.0, c.b - c.a))); v.boss |= c.boss; newest = std::max(newest, int(c.a)); ++n; old += t - c.a >= 10; }
        else if (c.a > t) { Pull& p = later[c.w]; p.Number = c.w; p.Boss |= c.boss; p.WalkYd = 40; if (c.boss) p.Health.insert(p.Health.begin(), c.h); else p.Health.push_back(c.h); joins += c.a <= t + 12 && !c.boss; }
    }
    for (auto& [w, p] : later) v.ahead.push_back(p);
    v.settled = v.boss || (joins < 3 && (t - newest >= 3 || old >= 0.7 * n));
    return v;
}
int main()
{
    std::vector<Run> runs; std::string w;
    while (std::cin >> w) { Run r; size_t n; std::cin >> r.name >> r.level >> r.dmg >> r.end >> n; r.c.resize(n); for (C& c : r.c) std::cin >> c.a >> c.b >> c.h >> c.w >> c.boss; r.per.resize(r.end + 1); for (double& p : r.per) std::cin >> p; runs.push_back(r); }
    for (Run const& r : runs)
    {
        double total = 0; for (double p : r.per) total += p;
        std::vector<View> views; for (int t = 0; t <= r.end; ++t) views.push_back(At(r, t));
        for (int rule = 0; rule < 2; ++rule)
        {
            Party party; party.Damage = r.dmg; party.AoeExp = 0.5;
            Config const config = rule ? HasteConfig({}) : Config();
            double const start = RouteSec(views[0].ahead, party, config); double ready = 0, held = 0, sum = 0; std::string at;
            for (int t = 0; t <= r.end; ++t)
            {
                View const& v = views[t]; if (v.health.empty()) { if (t && !views[t - 1].health.empty()) held = 0; continue; }
                if (t < ready || !v.settled) continue;
                Party p = party; p.Pace = PaceOf(t, start, RouteSec(v.ahead, party, config), config);
                Fight now; now.Boss = v.boss; now.Sec = KillSec(v.health, p, config); now.Worth = Worth(v.health, p, v.boss, false, false, config);
                if (Decide(now, Fights(v.ahead, p, now.Sec, config), 0.0, config).Cast && (held <= 0 || now.Worth >= held * config.GrowFactor))
                {
                    double in = 0; for (int k = t; k < std::min(t + 40, r.end + 1); ++k) in += r.per[k];
                    sum += in; at += " " + std::to_string(t) + "s(" + std::to_string(v.health.size()) + (v.boss ? "B " : " ") + std::to_string(int(100 * in / total + 0.5)) + "%)"; ready = t + 600; held = 0;
                }
                else held = std::max(held, now.Worth);
            }
            std::printf("%-9s +%d %-6s %4.1f%% of the damage |%s\n", r.name.c_str(), r.level, rule ? "after" : "before", 100 * sum / total, at.c_str());
        }
    }
}
