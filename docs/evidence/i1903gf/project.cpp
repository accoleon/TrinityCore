// The server's projection with its casts (src/server/game/Bots/BotGatherProjection.h, BotGatherCasts.h) as a shared object for castlib.py: ../i1903fi/project.cpp's
// `project` and what the casts need: `clear`, `caster` (an entry's maximum health and one of its casts), `interrupt`, `stop`, and `counts` of the last projection.
#include "BotGatherProjection.h"
#include <map>
using namespace BotGatherProjection;
static std::map<uint32, std::pair<double, std::vector<EnemyCast>>> Casters; static CastAnswer Answer; static SimResult Last;
extern "C" void clear() { Casters.clear(); Answer = {}; }
extern "C" void health(int e, double max) { Casters[e].first = max; }
extern "C" void caster(int e, double first, double repeat, double cast, double tank, double other, double heal) { Casters[e].second.push_back({ first, repeat, cast, tank, other, heal, 0.0 }); }
extern "C" void interrupt(double cd, double ready, int healer) { Answer.Interrupts.push_back({ cd, ready, healer != 0 }); }
extern "C" void stop(double cd, double ready, double hold, int area, int stun, int fromStand) { Answer.Stops.push_back({ cd, ready, hold, area != 0, stun != 0, fromStand != 0 }); }
extern "C" void counts(double* c) { c[0] = Last.Casts.Begun; c[1] = Last.Casts.Interrupted; c[2] = Last.Casts.Stopped; c[3] = Last.Casts.Finished; c[4] = Last.Casts.Healed; c[5] = Last.KillSec; }
extern "C" int project(int n, double const* t, int m, double const* b, double draw, double d1, double exp, int lust, double gain, double ready, double heal, double* kill, double* surv, double* low)
{
    std::vector<Target> targets; std::vector<Body> bodies;
    for (int i = 0; i < n; ++i, t += 9)
    {
        Target x; x.Health = t[0]; x.Entry = uint32(t[1]); x.Tank = t[2]; x.Other = t[3]; x.Spike = t[4]; x.ArriveSec = t[5]; x.SpikeFromSec = t[6]; x.Drawn = t[7] == 0.0; 
#ifndef BEFORE
        x.SpikeStack = t[8];
#endif
        x.MaxHealth = t[0];
        if (auto const c = Casters.find(x.Entry); c != Casters.end()) { x.MaxHealth = std::max(t[0], c->second.first); x.Casts = c->second.second; }
        targets.push_back(x);
    }
    for (int i = 0; i < m; ++i, b += 5) bodies.push_back({ b[0] > 0, b[1], b[2], b[3], b[4] });
    Fight f; f.DrawSec = draw; f.D1 = d1; f.AoeExp = exp; f.Lust = lust; f.Burst = { gain, ready }; f.Heal = heal; f.AfterOom = heal; f.Answer = Answer;
    Last = Simulate(f, targets, LethalSpike(bodies)); *kill = Last.Killed ? Last.KillSec : -1.0;
    if (!Last.Killed) { *surv = 0; return 0; }
    int const first = Step(f, targets, bodies); *surv = first < 0 ? -1.0 : bodies[first].Survival;
    double l = 1.0; for (Body const& x : bodies) l = std::min(l, x.Pool / x.MaxPool); *low = l; return first;
}

// One casters' clock over creatures the caller moves (cast_clock.py): slots keep their creature; healing goes to `health`.
static CastClock* Run = nullptr; static std::vector<Target> Slots;
extern "C" void clock_new() { delete Run; Run = new CastClock(Answer, 0.0); Slots.clear(); }
extern "C" int clock_step(double t, int n, double* health, int const* entry, double const* arrive)
{
    for (int i = 0; i < n; ++i)
    {
        if (i >= int(Slots.size())) { Target x; auto const& c = Casters[entry[i]]; x.MaxHealth = c.first; x.Casts = c.second; x.ArriveSec = arrive[i]; Slots.push_back(x); }
        Slots[i].Health = health[i];
    }
    Run->Step(t, 0.5, Slots);
    for (int i = 0; i < n; ++i) health[i] = Slots[i].Health;
    return Run->Overrun();
}
