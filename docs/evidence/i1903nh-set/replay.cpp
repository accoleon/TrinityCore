// BotGatherProjection.h and BotGatherSpare.h over the creatures and members of a recorded gather (replay.py). Casts, summons and shields of the
// creatures that have them are the ones of the evidence reader project.cpp.
#include "BotGatherSpare.h"
using namespace BotGatherProjection;
static int WALKS = 0; extern "C" void walks(int on) { WALKS = on; }
struct Input { int n; double const* t; int m; double const* b; double const* f; };
// t, 8 a creature: health, entry, tank, other, spike, pack, scatter, max health; b, 8 a member: tank, max pool, reach, heal taken, dealt, health, spread, raw
// f: d1, exp, draw s (several packs), gain, ready, heal, cast scale, slope
static std::vector<Target> Targets(Input const& in, int from, int to)
{
    std::vector<Target> out; double const k = in.f[6];
    for (int i = 0; i < in.n; ++i)
    {
        double const* t = in.t + 8 * i; if (t[5] < from || t[5] >= to) continue;
        Target x; x.Health = t[0]; x.MaxHealth = t[7]; x.Entry = uint32(t[1]); x.Tank = t[2]; x.Other = t[3]; x.Spike = t[4]; x.Pack = uint32(t[5]) + 1; x.Scatter = t[6];
        if (x.Entry == 241814) x.Casts = { { 1.5, 3.6, 2.5, 110e3 * k, 110e3 * k, 0 }, { 9.5, 31, 3.5, 0, 0, .2 } };
        if (x.Entry == 245855) x.Summons = { { 245567, 5.5, 25.5, 3.53e6 * k } };
        if (x.Entry == 241809) x.Enrages.push_back({ 1, 0.5, 40, { 241808 } });
        if (x.Entry == 241911) x.Shields = { { 7.2, 18.4, 6.0, .2 * x.MaxHealth } };
        out.push_back(x);
    }
    return out;
}
// one fight: draw s, lust, burst held; the deaths added up and the seconds
static BotGatherSpare::Part Fought(Input const& in, std::vector<Target> targets, double draw, bool lust, double held, double walk = 0)
{
    std::vector<Body> bodies;
    for (int i = 0; i < in.m; ++i)
    {
        double const* b = in.b + 8 * i; Body x; x.Tank = b[0] > 0; x.Pool = x.MaxPool = b[1]; x.Reach = b[2]; x.Own = 1.0;
        x.Kit = { b[7], b[2], b[3], b[4], b[5], b[6] }; if (x.Tank) x.Kit.ReachSlope = in.f[7];
        bodies.push_back(x);
    }
    Fight fight; fight.DrawSec = draw; fight.D1 = in.f[0]; fight.AoeExp = in.f[1]; fight.Lust = lust; fight.Burst.Gain = in.f[3]; fight.Burst.Ready = in.f[4]; fight.Burst.HeldSec = held;
    fight.Heal = fight.AfterOom = in.f[5]; fight.WalkSec = walk;
    for (int i = 0; i < 5; ++i) fight.Answer.Interrupts.push_back({ i == 3 ? 12.0 : 15.0, 0, i == 4 });
    fight.Answer.Stops = { { 60, 0, 3, true, true, true }, { 45, 0, 4, false, false, true } };
    fight.Removers.push_back({ 0, 30, 0, {} });
    SimResult kill; Step(fight, std::move(targets), bodies, &kill);
    double deaths = 0; for (Body const& x : bodies) deaths += x.Deaths;
    return { kill.Killed ? std::min(deaths, 4.6) : 4.6, kill.KillSec };
}
// walk[i]: the seconds from pack i-1 to pack i. out: whole deaths, whole s, parts' deaths, extra s, worst part's, the number of parts, their ends
extern "C" void plan(int n, double const* t, int m, double const* b, double const* f, int packs, double const* walk, int const* cut, int lust, double scale, double spare, double left, double* out)
{
    Input const in{ n, t, m, b, f };
    auto const part = [&](std::size_t from, std::size_t to) -> BotGatherSpare::Part
    {
        std::vector<Target> targets; double walked = 0;
        for (std::size_t i = from; i < to; ++i) { walked += i > from ? walk[i] : 0; for (Target x : Targets(in, int(i), int(i + 1))) { x.ArriveSec = walked; targets.push_back(x); } }
        BotGatherSpare::Part const p = Fought(in, std::move(targets), DrawSecOf(to - from, walked, 4.0, f[2]), lust && !from, from ? SIM_HORIZON_SEC : 0.0);
        return { BotGatherSpare::Expected(p.Deaths * scale, false), p.Sec + (from ? walk[from] : 0) };
    };
    BotGatherSpare::Plan const p = BotGatherSpare::Best(std::size_t(packs), spare, left, part, [&](std::size_t before) { return cut[before] != 0; });
    out[0] = p.WholeDeaths; out[1] = p.WholeSec; out[2] = p.Deaths; out[3] = p.ExtraSec(); out[4] = p.WorstDeaths; out[5] = double(p.Ends.size());
    for (std::size_t i = 0; i < p.Ends.size() && i < 20; ++i) out[6 + i] = double(p.Ends[i]);
}
// the packs [0, first) fight already; walk s to the next. out: one fight's deaths and s, the running fight's, the next's
extern "C" void joined(int n, double const* t, int m, double const* b, double const* f, int packs, int first, double walk, double* out)
{
    Input const in{ n, t, m, b, f }; auto run = Targets(in, 0, first), next = Targets(in, first, packs), both = run;
    for (Target& x : both) x.Drawn = false;
    for (Target x : next) { x.ArriveSec = walk; both.push_back(x); }
    for (Target& x : run) x.Drawn = false;
    BotGatherSpare::Part const a = Fought(in, both, DrawSecOf(std::size_t(packs - first), walk, 4.0, f[2]), false, 0, WALKS ? walk : 0), r = Fought(in, run, 0, false, 0), l = Fought(in, next, 4.0, false, 0);
    double const v[] = { a.Deaths, a.Sec, r.Deaths, r.Sec, l.Deaths, l.Sec }; std::copy(v, v + 6, out);
}
extern "C" double seen(double deaths, int beside) { return BotGatherSpare::Expected(deaths, beside); }
extern "C" double share(double spare, double e, double left) { return BotGatherSpare::ShareSec(spare, e, left); }
extern "C" int waits(double w, double a, double s, double q, double l) { return BotGatherSpare::Waits(w, a, s, q, l); }
static BotGatherSpare::Way WAY;
extern "C" void way(int n, double const* p, double pace) { WAY = {}; WAY.Pace = pace; for (int i = 0; i < n; ++i) WAY.Places.push_back({ p[3 * i], uint32(p[3 * i + 1]), uint32(p[3 * i + 2]) }); }
extern "C" void spare(double elapsed, double played, int forces, int bosses, double* out)
{
    double const left = BotGatherSpare::LeftSec(WAY, forces, bosses); out[1] = BotGatherSpare::PaceOf(WAY, played, BotGatherSpare::LogSec(WAY, forces, bosses));
    out[0] = BotGatherSpare::SpareSec(1920, elapsed, left, out[1]); out[2] = left / WAY.Places.back().Sec; out[3] = left;
}
extern "C" double worth(double spare, double e, double left) { return BotGatherSpare::WorthSec(spare, e, left); }
