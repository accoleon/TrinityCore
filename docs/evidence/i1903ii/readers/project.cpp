// BotGatherProjection.h of a build behind a C interface: ask() is `ProjectFight`'s arithmetic (Simulate, then Step). BEFORE: the base build's header.
#include "BotGatherProjection.h"
#include <map>
using namespace BotGatherProjection;
static std::map<uint32, std::pair<double, std::vector<EnemyCast>>> Casters; static CastAnswer Answer; static std::map<uint32, std::vector<Summon>> Summoners;
extern "C" void clear() { Casters.clear(); Answer = {}; Summoners.clear(); }
extern "C" void summon(int of, int entry, double first, double repeat, double health) { Summoners[of].push_back({ uint32(entry), first, repeat, health }); }
extern "C" void caster(int e, double max, double first, double repeat, double cast, double tank, double other, double heal) { Casters[e].first = max; Casters[e].second.push_back({ first, repeat, cast, tank, other, heal, 0.0 }); }
extern "C" void interrupt(double cd, double ready, int healer) { Answer.Interrupts.push_back({ cd, ready, healer != 0 }); }
extern "C" void stop(double cd, double ready, double hold, int area, int stun, int fromStand) { Answer.Stops.push_back({ cd, ready, hold, area != 0, stun != 0, fromStand != 0 }); }
// t: 9 a creature (health, entry, tank, other, spike, arrive, spike_from, drop, beside); b: 5 a member (tank, pool, max, reach, own); f: draw, d1, exp, lust, gain, ready, heal
static void Read(int n, double const* t, int m, double const* b, double const* f, std::vector<Target>& targets, std::vector<Body>& bodies, Fight& fight)
{
    for (int i = 0; i < n; ++i, t += 9)
    {
        Target x; x.Health = x.MaxHealth = t[0]; x.Entry = uint32(t[1]); x.Tank = t[2]; x.Other = t[3]; x.Spike = t[4]; x.ArriveSec = t[5]; x.Drawn = t[8] == 0.0;
#ifdef BEFORE
        x.SpikeFromSec = t[6]; x.Drop = t[7];
#endif
        if (auto const c = Casters.find(x.Entry); c != Casters.end()) { x.MaxHealth = std::max(t[0], c->second.first); x.Casts = c->second.second; }
        if (auto const c = Summoners.find(x.Entry); c != Summoners.end()) x.Summons = c->second;
        targets.push_back(x);
    }
    for (int i = 0; i < m; ++i, b += 5) bodies.push_back({ b[0] > 0, b[1], b[2], b[3], b[4] });
    fight.DrawSec = f[0]; fight.D1 = f[1]; fight.AoeExp = f[2]; fight.Lust = f[3] != 0.0; fight.Burst = { f[4], f[5] }; fight.Heal = fight.AfterOom = f[6]; fight.Answer = Answer;
}
extern "C" int ask(int n, double const* t, int m, double const* b, double const* f, double* kill, double* start, double* survival)
{
    std::vector<Target> targets; std::vector<Body> bodies; Fight fight; Read(n, t, m, b, f, targets, bodies, fight);
    SimResult const r = Simulate(fight, targets, LethalSpike(bodies)); *kill = r.Killed ? r.KillSec : -1.0; *start = r.DamageStart;
    if (!r.Killed) return -2;
    int const first = Step(fight, targets, bodies);
    for (int i = 0; i < m; ++i) survival[i] = bodies[i].Survival;
    return first;
}
// The party's damage a second of the fight.
extern "C" void curve(int n, double const* t, int m, double const* b, double const* f, int seconds, double* out)
{
    std::vector<Target> targets; std::vector<Body> bodies; Fight fight; Read(n, t, m, b, f, targets, bodies, fight);
    auto const add = [&](double at, std::vector<Target> const&, std::size_t, std::size_t reach, double pace, CastClock const&) { if (reach && int(at) < seconds) out[int(at)] += fight.D1 * pace * SIM_STEP_SEC; };
#ifdef BEFORE
    Walk(fight, targets, LethalSpike(bodies), 1.0, add);
#else
    Walk(fight, targets, LethalSpike(bodies), add);
}
// The chance of a death over the fight; with TRACE (lib.py puts the hook into the header) pool and loss of every member at every whole second: out[2 * (second * m + member)].
extern "C" double chance(int n, double const* t, int m, double const* b, double const* f, double limit)
{
    std::vector<Target> targets; std::vector<Body> bodies; Fight fight; Read(n, t, m, b, f, targets, bodies, fight); fight.MaxChance = limit; Step(fight, targets, bodies);
    double sum = 0.0; for (Body const& body : bodies) sum += body.Deaths; return DeathChance(sum);
}
#ifdef TRACE
extern "C" int trace(int n, double const* t, int m, double const* b, double const* f, int seconds, double* out)
{
    std::vector<Target> targets; std::vector<Body> bodies; Fight fight; Read(n, t, m, b, f, targets, bodies, fight); int last = 0;
    Hook = [&](double at, std::size_t i, double pool, double loss) { if (int(at) < seconds && at == int(at)) { double* o = out + 2 * (int(at) * m + int(i)); o[0] = pool; o[1] = loss; last = int(at) + 1; } };
    Step(fight, targets, bodies); Hook = nullptr; return last;
}
#ifdef MOMENTS
// Pool, loss a second, and the second and third moments of the creatures' bursts: out[4 * (second * m + member)].
extern "C" int moments(int n, double const* t, int m, double const* b, double const* f, int seconds, double* out)
{
    std::vector<Target> targets; std::vector<Body> bodies; Fight fight; Read(n, t, m, b, f, targets, bodies, fight); int last = 0;
    auto const put = [&](int at) { return [&, at](double sec, std::size_t i, double x, double y) { if (int(sec) < seconds && sec == int(sec)) { double* o = out + 4 * (int(sec) * m + int(i)) + at; o[0] = x; o[1] = y; last = int(sec) + 1; } }; };
    Hook = put(0); Hook2 = put(2);
    Step(fight, targets, bodies); Hook = nullptr; Hook2 = nullptr; return last;
}
#endif
#endif
#endif
#ifdef BEFORE
}
#endif
