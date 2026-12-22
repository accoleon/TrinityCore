// The server's projection (src/server/game/Bots/BotGatherProjection.h) as a shared object for replay.py and reference.py.
#include "BotGatherProjection.h"
using namespace BotGatherProjection;
extern "C" int project(int n, double const* t /* health, entry, tank, other, spike, arrive, first spike, already fighting */, int m, double const* b /* tank, pool, max, reach, own */,
    double draw, double d1, double exp, int lust, double gain, double ready, double heal, double* kill, double* surv, double* low)
{
    std::vector<Target> targets; std::vector<Body> bodies;
    for (int i = 0; i < n; ++i, t += 8)
    {
        targets.push_back({ t[0], uint32(t[1]), t[2], t[3], t[4], t[5] });
#ifndef MERGED_RULES_H
        targets.back().SpikeFromSec = t[6];
        targets.back().Drawn = t[7] == 0.0;
#endif
    }
    for (int i = 0; i < m; ++i, b += 5) bodies.push_back({ b[0] > 0, b[1], b[2], b[3], b[4] });
    Fight f; f.DrawSec = draw; f.D1 = d1; f.AoeExp = exp; f.Lust = lust; f.Burst = { gain, ready }; f.Heal = heal; f.AfterOom = heal;
#ifdef MERGED_RULES_H
    SimResult const r = Simulate(targets, d1, exp, lust, f.Burst);
#else
    SimResult const r = Simulate(f, targets, LethalSpike(bodies));
#endif
#ifdef MERGED_RULES_H
    *kill = r.Killed ? draw + r.KillSec : -1.0;
#else
    *kill = r.Killed ? r.KillSec : -1.0;    // the draw is part of it
#endif
    if (!r.Killed) { *surv = 0; return 0; }
    int const first = Step(f, targets, bodies);
    *surv = first < 0 ? -1.0 : bodies[first].Survival;
    double l = 1.0; for (Body const& x : bodies) l = std::min(l, x.Pool / x.MaxPool); *low = l;
    return first;
}
