// replay.cpp IN.txt x PART: the recorded +24 pulls of The Hoardmonger (replay_in.py), planned on from every bellow after the first with what the
// recorded party had left then, through the real PlanFight, PlanGuards, PlanSequence and PlanRaidTurns, wired as the bot code wires them.
// -DOLD_RULE: the base's worth of the party shield; -DFIGHT: the length of the fight the plan expects (ms). PART 0-3: a quarter of the starts.
// Derived from docs/evidence/i1903qp/readers/replay.cpp (slice/i1903qp). Out: what stands on whom at each bellow; SUM next: the members with
// nothing at the bellow planned for, later: at those after it (EH Elemental and Holy, AS Arms and Subtlety).
#include "BotCooldownPlanner.h"
#include "BotExternalPlanner.h"
#include "BotResourcePlanner.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
namespace DP = BotDefensivePlan; namespace EP = BotExternalPlan; namespace CP = BotCooldownPlan;
constexpr uint32 T0 = 1000000, Every = 40100, FightMs = FIGHT, Vessel = 1291894;
ObjectGuid G(uint64 n) { ObjectGuid g; g.SetRawValue(1, n); return g; }
struct Own { uint32 Spell; char const* Name; int Member; uint32 Recovery, Duration; float Share; bool Health, SpellHits; };
// members: 1 Holy, 2 Elem, 3 Arms, 4 Subt
Own const Owns[] = { { 498, "DivProt", 1, 60000, 8000, .2f, false, true }, { 642, "Bubble", 1, 210000, 8000, 1.f, false, true }, { 108271, "Astral", 2, 120000, 12000, .4f, false, true },
    { 198103, "EarthEle", 2, 180000, 30000, .13f, true, true }, { 118038, "DbtS", 3, 120000, 8000, .3f, false, true }, { 1966, "Feint", 4, 15000, 6000, .4f, false, false } };
char const* const Names[] = { "", "Holy", "Elem", "Arms", "Subt" }; float const Hit[] = { 0, .91f, .91f, .82f, 1.05f };
struct At { int Hp = 100; bool Died = false, Counted = false; std::string Stood; };
struct Pull { std::string Id; std::vector<uint32> Land; std::map<uint32, uint32> Ready; std::vector<std::pair<uint32, uint32>> Spent; std::map<uint32, std::vector<int>> Uses; std::map<std::pair<int, int>, At> Seen; };
int main(int argc, char** argv)
{
    std::ifstream in(argv[1]); std::string line; std::vector<Pull> pulls;
    while (std::getline(in, line))
    {
        std::istringstream s(line); std::string k; s >> k;
        if (k == "pull") { pulls.push_back({}); s >> pulls.back().Id; }
        if (k == "land") { uint32 v; while (s >> v) pulls.back().Land.push_back(v); }
        if (k == "ready") { uint32 a, b; s >> a >> b; pulls.back().Ready[a] = b; }
        if (k == "spent") { uint32 a, b; s >> a >> b; pulls.back().Spent.push_back({ a, b }); }
        if (k == "uses") { uint32 a; int b; s >> a; while (s >> b) pulls.back().Uses[a].push_back(b); }
        if (k == "at") { int i, d, c; std::string m; At a; s >> i >> m >> a.Hp >> d >> c >> a.Stood; a.Died = d; a.Counted = c; for (int n = 1; n < 5; ++n) if (m == Names[n]) pulls.back().Seen[{ i, n }] = a; }
    }
    bool const offplan = argc > 2 && std::string(argv[2]) == "offplan";
    std::map<int, std::pair<int, int>> bare, was; int deaths = 0, covered = 0, lives = 0, bareAll = 0, rows = 0, bareEH = 0;
    int const only = argc > 3 ? atoi(argv[3]) : -1; std::map<int, std::array<int,4>> ahead;
    for (Pull const& p : pulls) for (std::size_t from = 1; from < p.Land.size(); ++from)
    {
        if (only >= 0 && int(from) % 4 != only) continue; uint32 const S = T0 + p.Land[from - 1] + 10500;
        std::map<uint32, uint32> ready; for (auto const& [s, v] : p.Ready) ready[s] = T0 + v;
        struct Stand { uint32 Until; float Share; std::string Name; bool Health; }; std::map<int, std::vector<Stand>> stands;
        std::map<std::pair<int, int>, std::vector<Stand>> got; std::set<uint32> cdRows, fired; std::vector<CP::PlanRow> plan; uint32 planAt = 0; std::vector<DP::GuardUse> shields;
        auto const left = [&](uint32 s, uint32 now) { return CP::After(ready[s], now) ? ready[s] - now : 0; };
        std::size_t landed = from;
        for (auto const& [s, v] : p.Uses) { int last = -1000000; for (int u : v) if (T0 + u <= S) last = std::max(last, u); uint32 cd = s == 1022 ? 300000 : s == 31821 || s == 97462 ? 180000 : 120000; uint32 dur = 0; int mem = 0; float sh = 0; char const* nm = ""; bool h = false;
            for (Own const& o : Owns) if (o.Spell == s) { cd = o.Recovery; dur = o.Duration; mem = o.Member; sh = o.Share; nm = o.Name; h = o.Health; }
            ready[s] = last > -1000000 ? uint32(int(T0) + last + int(cd)) : T0; if (mem && last > -1000000 && int(T0) + last + int(dur) > int(S)) stands[mem].push_back({ uint32(int(T0) + last + int(dur)), sh, nm, h }); }
        for (uint32 now = S; now < T0 + p.Land.back() + 200; now += 100)
        {
            if (offplan) for (auto const& [s, t] : p.Spent) if (T0 + t >= now && T0 + t < now + 100 && !left(s, now)) for (Own const& o : Owns) if (o.Spell == s)
            { ready[s] = now + o.Recovery; stands[o.Member].push_back({ now + o.Duration, o.Share, o.Name, o.Health }); }
            while (landed < p.Land.size() && T0 + p.Land[landed] <= now)
            { for (auto& [m, v] : stands) for (Stand const& s : v) if (s.Until >= T0 + p.Land[landed]) got[{ int(landed) + 1, m }].push_back(s); ++landed; }
            // the windows as the plan knows them: one period after the last where the boss's timer ran from it, else one period each from the first;
            // one that slides is known at its own time once it is due
            std::vector<uint32> land; uint32 at = T0 + p.Land[0] + landed * Every;
            if (landed && landed < p.Land.size()) if (uint32 const from = p.Land[landed - 1] + Every; from > p.Land[0] + landed * Every && from <= p.Land[landed] + 300) at = T0 + from;
            if (landed < p.Land.size() && now + 500 >= at) at = T0 + p.Land[landed];
            if (landed < p.Land.size() && T0 + p.Land[landed] < at) at = T0 + p.Land[landed];
            uint32 const turns = now < T0 + 15000 ? 4 : 12; for (uint32 i = 0; i < turns && at < T0 + FightMs; ++i, at += Every) land.push_back(at);
            bool const first = landed == 0;
            std::vector<DP::BurstWindow> throws; for (uint32 l : land) if (l > T0 + 20000 && CP::After(l - 16000, now)) throws.push_back({ l - 16000, l - 12000 });
            auto const owned = [&](int m) { std::vector<DP::Defensive> d; for (Own const& o : Owns) if (o.Member == m) {
                DP::Defensive x; x.Spell = o.Spell; x.ReadyInMs = left(o.Spell, now); x.DurationMs = o.Duration; x.RecoveryMs = o.Recovery; x.SpellHits = o.SpellHits;
                for (Stand const& s : stands[m]) if (s.Name == o.Name && s.Until > now) x.StandsUntilMs = s.Until;
#ifdef OLD_PLAN
                x.Share = o.Health ? 0.f : o.Share;
#else
                x.Share = o.Share; x.MoreHealth = o.Health;
#endif
                d.push_back(x); } return d; };
            auto const shieldedAt = [&](uint32 l) { for (auto const& s : shields) if (std::abs(CP::Diff(s.Use.StartMs, l)) <= 5000) return true; return false; };
            auto const fight = [&](int m, std::function<bool(uint32)> const& served) { std::vector<DP::BurstWindow> raid; for (std::size_t i = 0; i < land.size(); ++i) { raid.push_back({ land[i], land[i] + 10000, 1.f, served(land[i]), first && !i });
#ifndef OLD_PLAN
                raid.back().Shielded = served(0) && shieldedAt(land[i]);
#endif
                } return DP::PlanFight(throws, owned(m), now, 500, raid); };
            auto const health = [&](uint32 spell) { for (Own const& o : Owns) if (o.Spell == spell) return o.Health; return false; };
            auto const near = [](uint32 a, uint32 b) { return std::abs(CP::Diff(a, b)) <= 5000; };
            auto const shielded = [&](uint32 l) { for (auto const& s : shields) if (near(s.Use.StartMs, l)) return true; return false; };
            std::map<int, std::vector<DP::FightUse>> bareFight; for (int m = 1; m < 5; ++m) bareFight[m] = fight(m, [](uint32) { return false; });
            // the trinket
#ifdef OLD_PLAN
            if (!land.empty() && !left(Vessel, now) && land[0] - now <= 8000 && land[0] - now >= 2500)
#else
            std::erase_if(shields, [&](auto const& s) { int64 const inMs = CP::Diff(s.Use.StartMs, now); return inMs <= 0 || inMs > 8000 || left(Vessel, now) <= inMs; });
            std::vector<DP::BurstWindow> open; for (std::size_t i = 0; i < land.size(); ++i) { int n = 0; for (int m = 1; m < 5; ++m) { bool own = false; for (auto const& u : bareFight[m]) own |= u.StartMs == land[i] && !health(u.Spell); for (Stand const& s : stands[m]) own |= !s.Health && s.Until >= land[i]; n += !own; }
                if (n && !shielded(land[i])) open.push_back({ land[i], land[i] + 10000, 
#ifdef OLD_RULE
                    n / 4.f * (first && !i ? .25f : 1.f) });
#else
                    DP::ShieldWorth(n, 4, first && !i ? .25f : 1.f, uint32(i)) });
#endif
                 }
            for (auto const& u : DP::PlanGuards(open, { { G(1), { .Spell = Vessel, .ReadyInMs = left(Vessel, now), .RecoveryMs = 114500 } } }, now, 2500)) shields.push_back(u);
            if (!land.empty() && !left(Vessel, now) && land[0] - now <= 8000 && land[0] - now >= 2500 && !DP::GuardKept(shields, G(1), Vessel, now, 8000))
#endif
            { ready[Vessel] = now + 120000; for (int m = 1; m < 5; ++m) stands[m].push_back({ now + 21600, .5f, "Vessel", false }); }
            // the raid cooldowns, planned again as a window lands or comes near
            if (!planAt || (landed && now - T0 - p.Land[landed - 1] < 100) || (!land.empty() && land[0] - now >= 2900 && land[0] - now < 3000) || now - planAt > 15000)
            {
                planAt = now; std::vector<CP::UpcomingWindow> windows; for (std::size_t i = 0; i < land.size(); ++i)
                {
                    if (fired.count(land[i] / 10000)) continue;
                    CP::UpcomingWindow w; w.Key = land[i]; w.Party = G(900); w.StartMs = land[i]; w.EndMs = land[i] + 10000; w.Weight = 2290000; w.Projected = 1140000; w.Expected = i > 0; w.Fresh = first && !i; float cover = 0;
                    for (int m = 1; m < 5; ++m) { float best = 0; for (auto const& u : bareFight[m]) if (u.StartMs == land[i]) for (Own const& o : Owns) if (o.Spell == u.Spell)
#ifdef OLD_PLAN
                        best = std::max(best, o.Health ? 0.f : o.Share);
#else
                        best = std::max(best, o.Health ? o.Share : .5f);
#endif
                        cover += best / 4; }
#ifndef OLD_PLAN
                    if (shielded(land[i])) cover = std::max(cover, .5f);
#endif
                    w.Cover = cover; windows.push_back(w);
                }
                std::vector<CP::Agent> agents(2); agents[0].Bot = G(1); agents[0].Name = "Holy"; agents[0].Healer = true; agents[1].Bot = G(3); agents[1].Name = "Arms"; for (auto& a : agents) a.Party = G(900);
                agents[0].Cooldowns.push_back({ 31821, left(31821, now), 180000, 8000, true, true }); agents[1].Cooldowns.push_back({ 97462, left(97462, now), 180000, 10000, true, true });
                plan = CP::PlanSequence(windows, agents, now, 2000, {});
            }
            for (CP::PlanRow const& r : plan) if (!left(r.Spell, now) && r.StartMs > now && r.StartMs - now <= 1300)
            { ready[r.Spell] = now + 180000; fired.insert(r.StartMs / 10000); for (int m = 1; m < 5; ++m) stands[m].push_back({ now + (r.Spell == 31821 ? 8000u : 10000u), r.Spell == 31821 ? .05f : .15f, r.Spell == 31821 ? "AM" : "Rally", r.Spell == 31821 }); }
            auto const served = [&](uint32 l) { if (!l) return true; for (auto const& r : plan) if (near(r.StartMs, l)) return true; return
#ifdef OLD_PLAN
                false;
#else
                shielded(l);
#endif
                };
            // the own defensives, then the externals
            std::map<int, std::vector<DP::FightUse>> uses; for (int m = 1; m < 5; ++m) uses[m] = fight(m, served);
            for (auto& [m, v] : uses) for (auto const& u : v) for (Own const& o : Owns) if (o.Spell == u.Spell && !left(o.Spell, now) && u.StartMs > now && u.StartMs - now <= std::max<uint32>(1500, u.LeadMs))
            { ready[o.Spell] = now + o.Recovery; stands[m].push_back({ now + o.Duration, o.Share, o.Name, o.Health }); }
            std::vector<EP::RaidTurn> turnsOpen; for (std::size_t i = first; i < land.size(); ++i)
            {
                EP::RaidTurn t; t.LandMs = land[i]; t.SchoolMask = 1;
                for (int m = 1; m < 5; ++m)
                {
                    bool own = false, more = false; for (auto const& u : uses[m]) if (u.StartMs == land[i]) (health(u.Spell) ? more : own) = true;
                    for (Stand const& s : stands[m]) if (s.Until >= land[i] && s.Name != "AM" && s.Name != "Rally" && s.Name != "Vessel") (s.Health ? more : own) = true;
#ifdef OLD_PLAN
                    if (!own) t.Members.push_back({ G(m), m > 2 });
#else
                    if (!own) t.Members.push_back({ G(m), m > 2, more || shielded(land[i]) });
#endif
                }
                turnsOpen.push_back(t);
            }
            EP::Agent healer; healer.Bot = G(1); for (uint32 s : { 6940u, 1022u }) { EP::External e; e.Spell = s; e.RecoveryMs = s == 1022 ? 300000 : 120000; e.ReadyInMs = left(s, now); e.SchoolMask = s == 1022 ? 1 : 127; e.Redirects = s == 6940; e.SelfOk = s == 1022; e.Pacifies = s == 1022; healer.Externals.push_back(e); }
            for (auto const& u : EP::PlanRaidTurns({ healer }, turnsOpen, now, 500)) if (!EP::After(u.FireMs, now) && !left(u.Spell, now)) for (int m = 1; m < 5; ++m) if (G(m) == u.Target)
            { ready[u.Spell] = now + u.RecoveryMs; stands[m].push_back({ now + 11000, u.Spell == 1022 ? 1.f : .3f, u.Spell == 1022 ? "BoP" : "Sac", false }); }
        }
        std::cout << p.Id << " from " << from + 1 << "\n";
        for (int m = 1; m < 5; ++m)
        {
            std::printf("  %-5s", Names[m]);
            for (std::size_t i = 1; i <= p.Land.size(); ++i)
            {
                auto const seen = p.Seen.find({ int(i), m }); std::string names; float taken = Hit[m]; bool cover = false; std::set<std::string> once;
                for (Stand const& s : got[{ int(i), m }]) if (once.insert(s.Name).second) { names += (names.empty() ? "" : "+") + s.Name; taken *= 1 - s.Share; cover |= s.Name != "AM"; }
                bool const alive = seen != p.Seen.end() && i > from; if (alive) { auto& a = ahead[i == from + 1]; bool const eh = m < 3; a[eh ? 0 : 2] += !cover; a[eh ? 1 : 3]++; }
                if (alive) { ++rows; bareAll += !cover; bareEH += !cover && m < 3 && i > 1; ++was[int(i)].second; was[int(i)].first += seen->second.Stood == "-" || seen->second.Stood == "AM"; ++bare[int(i)].second; bare[int(i)].first += !cover; }
                bool const counted = alive && seen->second.Counted; std::string mark;
                if (counted) { ++deaths; covered += cover; float const leaves = seen->second.Hp / 100.f - taken; lives += leaves > .15f; char b[64]; std::snprintf(b, 64, "[DIED hp%d leaves%+.0f%%]", seen->second.Hp, leaves * 100); mark = b; }
                std::printf(" %zu:%s%s", i, !alive ? "(dead)" : names.empty() ? "-" : names.c_str(), mark.c_str());
            }
            std::printf("\n");
        }
    }
    for (auto const& [n, a] : ahead) std::printf("SUM %s EH %d/%d AS %d/%d\n", n ? "next" : "later", a[0], a[1], a[2], a[3]);
    std::printf("members alive at a bellow with nothing but Aura Mastery, of all, per bellow: recorded"); for (auto const& [b, v] : was) std::printf(" %d:%d/%d", b, v.first, v.second);
    std::printf("\n  replay"); for (auto const& [b, v] : bare) std::printf(" %d:%d/%d", b, v.first, v.second);
    std::printf("\nthe counted deaths %d: with cover %d, left with more than one tick (15%%) at the recorded health %d; bare %d of %d; Holy and Elem after the first %d\n", deaths, covered, lives, bareAll, rows, bareEH);
}
