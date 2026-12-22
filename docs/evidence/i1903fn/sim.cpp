// The kick planner of the server (BotKickPlanner.cpp, compiled as it is) over recorded or generated casts of Earthwhisper Tenders. The stop lane's
// choice (PlanStopOrders reads the world) is mirrored here: the merge's rule with OLD_PLAN, this branch's through StopWorth without.
// sim_x replay FILE      casts as recorded (replay.py writes FILE), interrupts and stops as the planner spends them
// sim_x gather FILE SEED TENDERS SECONDS RUNS    casts from the Tender's SmartAI timers; members' distances drawn from FILE's casts
#include "BotKickPlanner.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <set>
using namespace BotKickPlan;
namespace
{
constexpr int M = 5, S = 6;
double const REACH[M] = { 8, 8, 8, 15, 32 };            // Brewmaster, Arms, Outlaw, Feral, Restoration Shaman (yd between centres)
uint32 const KICK_CD[M] = { 15000, 15000, 15000, 15000, 12000 };
struct Stop { int Who; bool Area; double Reach; uint32 Cd, Delay, Hold; bool Rotation; };
Stop const STOPS[S] = { { 0, true, 8, 60000, 0, 3000, true }, { 0, false, 22, 45000, 0, 1600, false }, { 1, false, 22, 30000, 300, 4200, false },
    { 1, true, 12, 40000, 0, 2000, false }, { 2, false, 8, 30000, 0, 4600, false }, { 2, false, 17, 120000, 0, 200, false } };
double const COST[2] = { 0.5, 1.8 };                    // Earth Bolt, Healing Breeze in members' healths
uint32 const STEP = 50, PLAN = 100, HORIZON = 6000;        // HORIZON: how far ahead the timeline names a SmartAI cast
struct Member { bool Up = true; double D0 = 0, D1 = 0; double Cd[2] = { -1, -1 }; };
struct Cast { uint32 T = 0, Dur = 0; int Spell = 0; uint32 Caster = 0; int64 Dies = -1; Member At[M]; double Stops[S]; uint32 Id = 0; double Walk[M] = {}; bool Open = false, Done = false; };
ObjectGuid G(uint64 kind, uint64 v) { ObjectGuid g; g.SetRawValue(kind, v); return g; }
struct Result { double Begun[2] = {}, Kicked[2] = {}, Stopped[2] = {}, Died[2] = {}, Finished[2] = {}; double StopCasts = 0; };
std::mt19937 Rng;
double U(double a, double b) { return std::uniform_real_distribution<double>(a, b)(Rng); }

struct Party
{
    BotOrder::Board Orders; State Plan; Lane Kicks{ Orders, Plan }; Config Cfg;
    uint32 KickBack[M] = {}, StopBack[S] = {}; std::map<uint32, uint32> Seen; bool Short = false; Result R; uint32 LastPlan = 0;
    std::map<uint32, std::set<int>> Dull;               // the members that do not react to this cast
    double Miss = 0.03;
    double Dist(Cast const& c, int m, uint32 now) const { double f = now <= c.T ? 0.0 : std::min(1.0, double(now - c.T) / c.Dur); return std::max(0.0, c.At[m].D0 + (c.At[m].D1 - c.At[m].D0) * f - c.Walk[m]); }
    /// One step at \a now over the open casts and the ones about to begin; \a over(cast, how, stop or -1) when one ends.
    template<class F> void Tick(uint32 now, std::vector<Cast*>& casts, F over)
    {
        auto end = [&](Cast& c, char how, int stop) { c.Open = false; c.Done = true; (how == 'k' ? R.Kicked : how == 's' ? R.Stopped : how == 'd' ? R.Died : R.Finished)[c.Spell] += 1; over(c, how, stop); };
        for (Cast* c : casts)
        {
            if (!c->Done && !c->Open && now >= c->T) { c->Open = true; R.Begun[c->Spell] += 1; Seen[c->Caster] = now; for (int m = 0; m < M; ++m) if (U(0, 1) < Miss) Dull[c->Id].insert(m); }
            if (c->Open && c->Dies >= 0 && int64(now) >= c->Dies) { end(*c, 'd', -1); Seen.erase(c->Caster); }
            else if (c->Open && now >= c->T + c->Dur) end(*c, 'f', -1);
        }
        Snapshot s; s.NowMs = now;
        ObjectGuid const party = G(9, 1);
        bool up[M] = {}; Cast const* ref = nullptr;
        for (Cast* c : casts) if (!c->Done && (!ref || c->Open)) ref = c;
        if (!ref) return;
        for (int m = 0; m < M; ++m) up[m] = ref->At[m].Up;
        for (int m = 0; m < M; ++m)
        {
            Kicker k; k.Group = party; k.Bot = G(1, m + 1); k.Name = std::to_string(m); k.Rank = m; k.KickSpell = 1; k.CooldownMs = KICK_CD[m]; k.CooldownLeftMs = KickBack[m] > now ? KickBack[m] - now : 0;
            k.Alive = up[m]; k.Healer = m == 4; k.RangeYd = m == 4 ? 30 : m == 3 ? 13 : 5; s.Kickers.push_back(k);
        }
        for (Cast* c : casts)
        {
            if (c->Done) continue;
            if (!c->Open && c->T > now + HORIZON) continue;
            Need n; n.Group = party; n.Caster = G(2, c->Caster); n.CasterEntry = 241814; n.Spell = c->Spell + 1; n.Danger = c->Spell ? 2 : 4; n.Cost = COST[c->Spell]; n.EndMs = c->T + c->Dur;
            if (c->Open) { n.CastId = G(3, c->Id); n.StartMs = now; s.OpenCasts.push_back(n.CastId); } else { n.StartMs = c->T; n.Timer = true; }
            s.Needs.push_back(n); s.AliveCasters.push_back(n.Caster);
            for (int m = 0; m < M; ++m)
            {
                Reach r; r.Bot = G(1, m + 1); r.Caster = n.Caster; double const d = Dist(*c, m, now); r.DistanceYd = d; r.InRange = d <= REACH[m];
                double const limit = m == 0 ? 8 : m == 4 ? 0 : c->Spell ? 28 : 13;      // KickStepInYardsFor plus the reach's centres
                if (!r.InRange && d <= limit) { r.StepIn = true; r.TravelMs = uint32((d - REACH[m]) / 7.0 * 1000); }
                s.Reaches.push_back(r);
            }
        }
        std::erase_if(Seen, [&](auto const& e) { return now - e.second > 20000; });
        // The bots: they answer, walk and kick.
        for (int m = 0; m < M; ++m)
        {
            Order* mine = nullptr;
            for (Order& o : Orders.Of(BotOrder::OrderKind::Kick))
                if (o.Bot == G(1, m + 1) && IsUnfired(o.State)) { if (o.State == OrderState::Issued) Orders.Ack(o.Id, OrderReason::None, now); if (!o.Kick.CastId.IsEmpty() && (!mine || Diff(o.Kick.EndMs, mine->Kick.EndMs) < 0)) mine = &o; }
            if (!mine) continue;
            for (Cast* c : casts)
            {
                if (!c->Open || G(3, c->Id) != mine->Kick.CastId) continue;
                double const d = Dist(*c, m, now); uint32 const in = now - c->T, left = c->T + c->Dur - now;
                if (Dull[c->Id].count(m) || left < 350) break;
                if (d > REACH[m]) { if (m != 4) c->Walk[m] += 7.0 * STEP / 1000; break; }
#ifdef OLD_PLAN
                uint32 const hold = KickHoldMs(c->Dur, false, c->Walk[m] > 0); bool const read = true;
#else
                uint32 const hold = KickHoldMs(c->Dur, false, c->Walk[m] > 0); bool const read = now - mine->IssuedMs >= 250;
#endif
                if (KickBack[m] > now || in < hold || in < 100 || !read) break;
                KickBack[m] = now + KICK_CD[m]; Kicks.Fire(mine->Bot, "", mine->Target, 241814, mine->Kick.CastId, mine->Spell, 1, now);
                Kicks.Outcome(G(1, m + 1), "", G(2, c->Caster), 241814, G(3, c->Id), c->Spell + 1, 1, OrderReason::None, now); end(*c, 'k', -1); break;
            }
        }
        if (now - LastPlan >= PLAN)
        {
            LastPlan = now;
            std::vector<uint32> cds; for (int m = 0; m < 4; ++m) if (up[m]) cds.push_back(KICK_CD[m]);
#ifndef OLD_PLAN
            Short = InterruptsShort(Seen.size(), cds);
#endif
            std::erase_if(s.Needs, [&](Need const& n) { return std::any_of(casts.begin(), casts.end(), [&](Cast* c) { return c->Done && G(3, c->Id) == n.CastId; }); });
            Kicks.Sweep(s, Cfg); Kicks.Commit(PlanKicks(s, Kicks, Cfg), now); Stops_(now, s, casts, up, end);
        }
        std::vector<Change> drop = Orders.TakeChanges(); (void)drop;
        // The Brewmaster's rotation casts Leg Sweep on three attackers whenever it is back, unless it is kept for casts.
        if (StopBack[0] <= now && up[0] && !Short && Rotation) { StopBack[0] = now + STOPS[0].Cd; for (Cast* c : casts) if (c->Open && Dist(*c, 0, now) <= STOPS[0].Reach) end(*c, 's', 0); }
    }
    bool Rotation = true;
    template<class E> void Stops_(uint32 now, Snapshot const& s, std::vector<Cast*>& casts, bool const* up, E end)
    {
        for (int pass = 0; pass < 3; ++pass)
        {
            struct Open { Cast* C; bool Held; bool Waits; }; std::vector<Open> open;
            for (Cast* c : casts)
            {
                if (!c->Open || int64(c->T + c->Dur) - now < 600) continue;
                Order const* const o = Kicks.LatestForCast(G(3, c->Id)); if (o && (o->State == OrderState::Fired || o->State == OrderState::Landed)) continue;
                bool later = false; for (int m = 0; m < M; ++m) later = later || (up[m] && KickBack[m] <= c->T + c->Dur - 350);
#ifdef OLD_PLAN
                if (o && IsOpen(o->State)) continue;
                open.push_back({ c, false, later });
#else
                open.push_back({ c, o && IsUnfired(o->State) && KicksInTime(s, *o, Cfg), true });
#endif
            }
            int best = -1; double bestCost = 0; std::vector<Cast*> take;
            for (int i = 0; i < S; ++i)
            {
                Stop const& a = STOPS[i]; if (StopBack[i] > now || !up[a.Who]) continue;
                std::vector<Open> cov; bool due = false;
                for (Open const& o : open)
                {
                    int64 const left = int64(o.C->T + o.C->Dur) - now; if (Dist(*o.C, a.Who, now) > a.Reach || left < a.Delay + 350) continue;
                    bool const last = !o.Waits || left <= a.Delay + 350 + 900;
#ifdef OLD_PLAN
                    if (!last) continue;
#endif
                    if (!a.Area && (o.Held || !last)) continue;
                    due = due || (last && !o.Held); cov.push_back(o); if (!a.Area) break;
                }
                double w = 0;
#ifdef OLD_PLAN
                for (Open const& o : cov) w += COST[o.C->Spell];
                if (a.Area && cov.size() < 2 && w < 1.0) w = 0;
#else
                std::vector<StopCast> x; for (Open const& o : cov) x.push_back({ float(COST[o.C->Spell]), o.Held }); if (due) w = StopWorth(x, a.Area);
#endif
                if (w > bestCost + (best >= 0 && a.Area && !STOPS[best].Area ? 0.05 : 0.0)) { best = i; bestCost = w; take.clear(); for (Open const& o : cov) take.push_back(o.C); }
            }
            if (best < 0) return;
            StopBack[best] = now + STOPS[best].Cd; R.StopCasts += 1;
            for (Cast* c : take) { if (Order* o = Kicks.OpenForCast(G(3, c->Id))) Orders.SetState(*o, OrderState::Cancelled, OrderReason::OtherOrder, now); end(*c, 's', best); }
        }
    }
};

std::map<int, std::vector<Cast>> Read(char const* file)
{
    std::ifstream f(file); std::map<int, std::vector<Cast>> out; int p; uint32 id = 0; Cast c;
    while (f >> p >> c.T >> c.Dur >> c.Spell >> c.Caster >> c.Dies)
    { for (Member& m : c.At) f >> m.Up >> m.D0 >> m.D1; for (double& s : c.Stops) f >> s; c.Id = ++id; out[p].push_back(c); }
    return out;
}
void Print(char const* what, Result const& r, double minutes)
{
    for (int s = 0; s < 2; ++s) printf("%s %s begun %.1f kicked %.1f stopped %.1f died %.1f finished %.1f\n", what, s ? "breeze" : "bolt", r.Begun[s] / minutes, r.Kicked[s] / minutes, r.Stopped[s] / minutes, r.Died[s] / minutes, r.Finished[s] / minutes);
    printf("%s stops %.2f\n", what, r.StopCasts / minutes);
}
}
int main(int argc, char** argv)
{
    auto data = Read(argv[2]);
    if (!strcmp(argv[1], "replay"))
    {
        Rng.seed(7);
        for (auto& [p, list] : data)
        {
            Party q; q.Rotation = false; std::vector<Cast*> live; std::size_t next = 0; uint32 t = list.empty() ? 0 : list[0].T - HORIZON;
            while (next < list.size() || !live.empty())
            {
                if (live.empty() && next < list.size() && list[next].T > t + HORIZON) t = list[next].T - HORIZON;
                while (next < list.size() && list[next].T <= t + HORIZON)
                {   // the archive's own state of the stops: the rotation's Leg Sweep and the like, except where this branch keeps it
                    Cast& c = list[next++]; live.push_back(&c);
                    for (int i = 0; i < S; ++i) { if (c.Stops[i] < 0) { q.StopBack[i] = UINT32_MAX / 4 + t; continue; } if (i == 0 && q.Short) continue; uint32 const b = c.T + uint32(c.Stops[i] * 1000); if (c.Stops[i] > 0 && q.StopBack[i] < b) q.StopBack[i] = b; else if (q.StopBack[i] > t + 200000) q.StopBack[i] = 0; }
                }
                q.Tick(t, live, [&](Cast& c, char how, int stop) { printf("C %u %c %d %u\n", c.Id, how, stop, t - c.T); });
                std::erase_if(live, [](Cast* c) { return c->Done; }); t += STEP;
            }
        }
        return 0;
    }
    Rng.seed(atoi(argv[3])); int const tenders = atoi(argv[4]); double const secs = atof(argv[5]); int const runs = atoi(argv[6]); Result sum;
    std::vector<Cast> pool; for (auto& [p, l] : data) pool.insert(pool.end(), l.begin(), l.end());
    for (int run = 0; run < runs; ++run)
    {
        Party q; struct Tender { double Bolt, Breeze, Free; double From, To; }; std::vector<Tender> T; std::map<uint32, Cast> open; uint32 id = 0;
        for (int i = 0; i < tenders; ++i) { double const from = 5000 + i * 6000.0 / std::max(1, tenders); T.push_back({ from + U(0, 1400), from + U(8100, 18600), from, from, 5000 + secs * 1000 * (tenders > 1 ? 0.55 + 0.45 * (i + 1) / tenders : 1.0) }); }
        for (int i = 0; i < S; ++i) q.StopBack[i] = i == 3 && U(0, 1) < 0.6 ? 4000000000u : 0;       // Shockwave is in about two talent builds of five
        for (uint32 t = 1000; t < 6000 + secs * 1000; t += STEP)
        {
            for (int i = 0; i < tenders; ++i)
            {
                Tender& x = T[i]; if (open.count(i)) continue;
                double const b = std::max(x.Bolt, x.Free), h = std::max(x.Breeze, x.Free), at = std::max(double(t), std::min(b, h)); if (at > t + HORIZON || at >= x.To) continue;
                Cast c = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(Rng)]; c.T = uint32(at); c.Spell = h < b; c.Dur = c.Spell ? 3500 : 2500; c.Caster = i + 1; c.Id = ++id + 1; c.Dies = int64(x.To); c.Open = c.Done = false; for (double& w : c.Walk) w = 0; open[i] = c;
            }
            std::vector<Cast*> live; for (auto& [i, c] : open) live.push_back(&c);
            q.Tick(t, live, [&](Cast& c, char how, int stop)
            {
                Tender& x = T[c.Caster - 1]; (c.Spell ? x.Breeze : x.Bolt) = std::max(double(c.T) + (c.Spell ? U(26700, 32800) : U(2500, 4700)), 0.0); x.Free = how == 'k' ? t + 5000 : how == 's' ? t + STOPS[stop].Hold : t + 50;
            });
            // An area stun also holds the Tenders that are not casting; that is left out for both plans.
            std::erase_if(open, [](auto const& e) { return e.second.Done; });
        }
        for (int s = 0; s < 2; ++s) { sum.Begun[s] += q.R.Begun[s]; sum.Kicked[s] += q.R.Kicked[s]; sum.Stopped[s] += q.R.Stopped[s]; sum.Died[s] += q.R.Died[s]; sum.Finished[s] += q.R.Finished[s]; } sum.StopCasts += q.R.StopCasts;
    }
    Print("gather", sum, runs * secs / 60);
}
