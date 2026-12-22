// replay.cpp: which second of a stored run a cooldown and the raid haste are ordered on, by BotLustSchedule.cpp itself. The fights stay as they were recorded; the
// rule sees the damage the creatures standing now will still take as their health, and the later waves as the pulls ahead. It shows the order, not a damage gained.
// g++ -std=c++20 -O2 -I<a directory with a Define.h of the integer types and an empty TC_GAME_API> -I<tree>/src/server/game/Bots replay.cpp <tree>/src/server/game/Bots/BotLustSchedule.cpp
#include "BotLustSchedule.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
using namespace BotLustSchedule;
struct C { double a, b, h; unsigned w; bool boss; };
struct Run { std::string name; int level; double dmg; int end; std::vector<C> c; };
enum Rule { Ready, Before, After };
struct View { std::vector<double> health; std::vector<Pull> ahead; bool boss = false; bool settled = true; };
View At(Run const& r, int t)
{
    View v; std::map<unsigned, Pull> later; int newest = -100, n = 0, old = 0;
    for (C const& c : r.c)
    {
        if (c.a <= t && c.b >= t) { v.health.push_back(std::max(1.0, c.h * (c.b - t) / std::max(1.0, c.b - c.a))); v.boss |= c.boss; newest = std::max(newest, int(c.a)); ++n; old += t - c.a >= 10; }
        else if (c.a > t) { Pull& p = later[c.w]; p.Number = c.w; p.Boss |= c.boss; p.WalkYd = 40; if (c.boss) p.Health.insert(p.Health.begin(), c.h); else p.Health.push_back(c.h); }
    }
    for (auto& [w, p] : later) v.ahead.push_back(p);
    // The pack stands: the creatures of a wave have all joined and no three more join within 12 s (the puller still draws them), or a boss is fought.
    int joins = 0; for (C const& c : r.c) joins += c.a > t && c.a <= t + 12 && !c.boss;
    v.settled = v.boss || (joins < 3 && (t - newest >= 3 || old >= 0.7 * n));
    return v;
}
bool OldWaits(double nowN, double nowSec, Fight const& f)
{
    auto worth = [](double sec, double n) { return std::min(sec, 20.0) * std::pow(n, 0.6); };
    return (nowSec <= 10 && f.InSec < 60 && worth(nowSec, nowN) < worth(f.Sec, f.Creatures) * (1 - f.InSec / 60)) || (f.Creatures >= 5 && f.InSec <= 30 && f.Creatures >= 2 * nowN);
}
int main(int argc, char** argv)
{
    Config config; if (getenv("MARGIN")) config.BurstMargin = atof(getenv("MARGIN")); if (getenv("LOOK")) config.BurstLookSec = atof(getenv("LOOK")); if (getenv("POTION")) config.PotionLookSec = atof(getenv("POTION")); Config burst = BurstConfig(config); if (getenv("GAP")) burst.PullGapSec = atof(getenv("GAP")); std::vector<Run> runs; std::string w;
    while (std::cin >> w) { Run r; size_t n; std::cin >> r.name >> r.level >> r.dmg >> r.end >> n; r.c.resize(n); for (C& c : r.c) std::cin >> c.a >> c.b >> c.h >> c.w >> c.boss; runs.push_back(r); }
    auto real = [](Run const& r, int t) { double s = 0; for (int k = 0; k < 20; ++k) { int n = 0; for (C const& c : r.c) n += c.a <= t + k && c.b >= t + k; s += std::pow(n, 0.6); } return s; };
    std::map<std::string, std::map<int, std::array<double, 9>>> sum;
    for (Run const& r : runs)
    {
        std::string const group = r.name == "26968381" ? "log 26968381" : r.name.find(':') == std::string::npos ? "other logs" : r.level == 24 ? "ours +24" : "ours +20";
        Party party; party.Damage = r.dmg;
        std::vector<View> views; for (int t = 0; t <= r.end; ++t) views.push_back(At(r, t));
        // The lust schedule's own answers, and the pace it would read.
        double const start = RouteSec(views[0].ahead, party, config); double ready = 0; double held = 0; std::string lusts;
        std::vector<double> pace(views.size(), 1.0);
        for (int t = 0; t <= r.end; ++t)
        {
            View const& v = views[t]; if (v.health.empty()) { continue; }
            pace[t] = PaceOf(t, start, RouteSec(v.ahead, party, config), config);
            if (t < ready || !v.settled) continue;
            Party p = party; p.Pace = pace[t]; Fight now; now.Sec = KillSec(v.health, p, config); now.Worth = Worth(v.health, p, v.boss, false, false, config);
            if (Decide(now, Fights(v.ahead, p, now.Sec, config), 0.0, config).Cast && (held <= 0 || now.Worth >= held * config.GrowFactor)) { lusts += " " + std::to_string(t) + "s(" + std::to_string(v.health.size()) + (v.boss ? "B)" : ")"); ready = t + 600; held = 0; }
            else held = std::max(held, now.Worth);
        }
        if (argc > 1) std::cout << "haste " << r.name << " +" << r.level << lusts << "\n";
        for (int cd : { 30, 60, 90, 120 })
            for (Rule rule : { Ready, Before, After })
            {
                std::string at; int next = 0;
                for (int t = 0; t <= r.end; ++t)
                {
                    View const& v = views[t]; if (t < next || v.health.empty() || (rule == Before && !v.settled)) continue;
                    bool waits = false;
                    if (rule != Ready && !v.boss)
                    {
                        Party p = party; double const sec = KillSec(v.health, p, config);
                        if (rule == Before) { p.Pace = pace[t]; auto const f = Fights(v.ahead, p, sec, config); waits = !f.empty() && OldWaits(v.health.size(), sec, f.front()); }
                        else waits = BurstWaits(!v.settled, Worth(v.health, p, false, false, false, burst), Fights(v.ahead, p, sec, burst), cd, config);
                    }
                    if (waits) continue;
                    auto& s = sum[group][cd]; s[rule * 3] += 1; s[rule * 3 + 1] += real(r, t); s[rule * 3 + 2] += v.health.size(); next = t + cd;
                    at += " " + std::to_string(t) + "(" + std::to_string(v.health.size()) + (v.boss ? "B)" : ")");
                }
                if (argc > 1 && r.name == "26968381" && cd == 90) std::cout << (rule == Ready ? "when ready" : rule == Before ? "before" : "after") << " 90 s:" << at << "\n";
            }
    }
    // The potion: drunk when it is back on a pack that stands, before (every creature at +24 has ten times a player's health) and with PotionKept.
    std::map<std::string, std::array<double, 8>> potion;
    for (Run const& r : runs)
        for (bool kept : { false, true })
        {
            std::string const group = r.name == "26968381" ? "log 26968381" : r.name.find(':') == std::string::npos ? "other logs" : r.level == 24 ? "ours +24" : "ours +20";
            Party party; party.Damage = r.dmg; std::string at;
            for (int t = 0, next = 0; t <= r.end; ++t)
            {
                View const v = At(r, t); if (t < next || v.health.empty() || !v.settled) continue;
                double const sec = KillSec(v.health, party, config);
                if (kept && !v.boss && PotionKept(Worth(v.health, party, false, false, false, config), Fights(v.ahead, party, sec, config), config)) continue;
                auto& s = potion[group]; s[kept * 4] += 1; s[kept * 4 + 1] += real(r, t) + real(r, t + 10); s[kept * 4 + 2] += v.health.size() < 3 && !v.boss; s[kept * 4 + 3] += v.health.size(); next = t + 300; at += " " + std::to_string(t) + "(" + std::to_string(v.health.size()) + (v.boss ? "B)" : ")");
            }
            if (argc > 1 && r.name == "26968381") std::cout << "potion " << (kept ? "after" : "before") << at << "\n";
        }
    for (auto& [g, s] : potion)
        printf("%-13s potion | before %3.0f uses, %.1f creatures, %.2f on 1-2 trash creatures, worth %.0f | after %3.0f uses, %.1f, %.2f, %+.1f%%\n", g.c_str(), s[0], s[3] / s[0], s[2] / s[0], s[1], s[4], s[7] / s[4], s[6] / s[4], 100 * (s[5] / s[1] - 1));
    for (auto& [g, m] : sum) for (auto& [cd, s] : m)
        printf("%-13s cooldown %3d s | when ready %4.0f uses, %.1f creatures, worth %.0f | before %+.0f uses, %.1f, %+.1f%% | after %+.0f uses, %.1f, %+.1f%%\n", g.c_str(), cd, s[0], s[2] / s[0], s[1], s[3] - s[0], s[5] / s[3], 100 * (s[4] / s[1] - 1), s[6] - s[0], s[8] / s[6], 100 * (s[7] / s[1] - 1));
}
