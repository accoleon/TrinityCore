// The projection with its casts and the drop, with what a creature summons (BEFORE: a build without `Target::Summons`).
#include "BotGatherProjection.h"
#include <map>
using namespace BotGatherProjection;
static std::map<uint32, std::pair<double, std::vector<EnemyCast>>> Casters; static CastAnswer Answer;
#ifndef BEFORE
static std::map<uint32, std::vector<Summon>> Summoners;
extern "C" void summon(int of, int entry, double first, double repeat, double health) { Summoners[of].push_back({ uint32(entry), first, repeat, health }); }
#endif
extern "C" void clear() 
{
    Casters.clear(); Answer = {};
#ifndef BEFORE
    Summoners.clear();
#endif
}
extern "C" void health(int e, double max) { Casters[e].first = max; }
extern "C" void caster(int e, double first, double repeat, double cast, double tank, double other, double heal) { Casters[e].second.push_back({ first, repeat, cast, tank, other, heal, 0.0 }); }
extern "C" void interrupt(double cd, double ready, int healer) { Answer.Interrupts.push_back({ cd, ready, healer != 0 }); }
extern "C" void stop(double cd, double ready, double hold, int area, int stun, int fromStand) { Answer.Stops.push_back({ cd, ready, hold, area != 0, stun != 0, fromStand != 0 }); }
#ifndef OLD
extern "C" double learn(double value, double seen, double fights) { return LearnDrop(value, seen, fights); }
#endif
extern "C" int project(int n, double const* t, int m, double const* b, double draw, double d1, double exp, int lust, double gain, double ready, double heal, double* kill, double* surv, double* low)
{
    std::vector<Target> targets; std::vector<Body> bodies;
    for (int i = 0; i < n; ++i, t += 10)
    {
        Target x; x.Health = t[0]; x.Entry = uint32(t[1]); x.Tank = t[2]; x.Other = t[3]; x.Spike = t[4]; x.ArriveSec = t[5]; x.SpikeFromSec = t[6]; x.Drawn = t[7] == 0.0; x.SpikeStack = t[8]; x.MaxHealth = t[0];
#ifndef OLD
        x.Drop = t[9];
#endif
        if (auto const c = Casters.find(x.Entry); c != Casters.end()) { x.MaxHealth = std::max(t[0], c->second.first); x.Casts = c->second.second; }
#ifndef BEFORE
        if (auto const c = Summoners.find(x.Entry); c != Summoners.end()) x.Summons = c->second;
#endif
        targets.push_back(x);
    }
    for (int i = 0; i < m; ++i, b += 5) bodies.push_back({ b[0] > 0, b[1], b[2], b[3], b[4] });
    Fight f; f.DrawSec = draw; f.D1 = d1; f.AoeExp = exp; f.Lust = lust; f.Burst = { gain, ready }; f.Heal = heal; f.AfterOom = heal; f.Answer = Answer;
    SimResult const last = Simulate(f, targets, LethalSpike(bodies)); *kill = last.Killed ? last.KillSec : -1.0;
    if (!last.Killed) { *surv = 0; return 0; }
    int const first = Step(f, targets, bodies); *surv = first < 0 ? -1.0 : bodies[first].Survival;
    double l = 1.0; for (Body const& x : bodies) l = std::min(l, x.Pool / x.MaxPool); *low = l; return first;
}
// The seconds of the last arguments' fight at the party's own pace by creatures alive: s[2 * min(alive, 39) + (a creature of entry `mark` alive)].
extern "C" double exposure(int n, double const* t, int m, double const* b, double draw, double d1, double exp, int lust, double gain, double ready, int mark, double* s)
{
    std::vector<Target> targets; std::vector<Body> bodies;
    for (int i = 0; i < n; ++i, t += 10)
    {
        Target x; x.Health = t[0]; x.Entry = uint32(t[1]); x.Spike = t[4]; x.ArriveSec = t[5]; x.Drawn = t[7] == 0.0; x.MaxHealth = t[0];
        if (auto const c = Casters.find(x.Entry); c != Casters.end()) { x.MaxHealth = std::max(t[0], c->second.first); x.Casts = c->second.second; }
        targets.push_back(x);
    }
    for (int i = 0; i < m; ++i, b += 5) bodies.push_back({ b[0] > 0, b[1], b[2], b[3], b[4] });
    Fight f; f.DrawSec = draw; f.D1 = d1; f.AoeExp = exp; f.Lust = lust; f.Burst = { gain, ready }; f.Answer = Answer;
    return Walk(f, targets, LethalSpike(bodies), 1.0, [&](double now, std::vector<Target> const& all, std::size_t alive, std::size_t, double, CastClock const&)
    {
        bool marked = false; for (Target const& x : all) marked |= x.Entry == uint32(mark) && x.Health > 0.0 && x.ArriveSec <= now;
        s[2 * std::min<std::size_t>(alive, 39) + marked] += SIM_STEP_SEC;
    }).KillSec;
}
