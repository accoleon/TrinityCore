// BotGatherProjection.h (the base's, or with -DKIT the tree's) over the creatures and members of one recorded gather: `Step`'s chances of the tank and of the others.
#include "BotGatherProjection.h"
using namespace BotGatherProjection;
#ifdef KIT
extern "C" void constants(double tank, double other) { TANK_DEATHS = tank; OTHER_DEATHS = other; }
extern "C" void cut_at(double sec) { CUT_SEC = sec; }
#endif
// t: 6 a creature (health, entry, tank, other, arrive, beside); b: 9 a member (tank, pool, reach, own, heal taken, dealt, health, spread, -); f: draw, d1, exp, lust, gain, ready, heal, group ready, health scale
extern "C" double project(int n, double const* t, int m, double const* b, double const* f, double* out)
{
    std::vector<Target> targets; std::vector<Body> bodies; Fight fight;
    for (int i = 0; i < n; ++i, t += 6)
    {
        Target x; x.Health = x.MaxHealth = t[0]; x.Entry = uint32(t[1]); x.Tank = t[2]; x.Other = t[3]; x.Spike = 10 * t[3]; x.ArriveSec = t[4]; x.Drawn = t[5] == 0;
        double const k = f[8];
        if (x.Entry == 241814) x.Casts = { { 1.5, 3.6, 2.5, 110e3 * k, 110e3 * k, 0 }, { 9.5, 31, 3.5, 0, 0, .2 } };
        if (x.Entry == 245855) x.Summons = { { 245567, 5.5, 25.5, 3.53e6 * k } };
        if (x.Entry == 241809) x.Enrages.push_back({ 1, 0.5, 40, { 241808 } });
#ifdef SHIELD
        if (x.Entry == 241911) x.Shields = { { 7.25, 18.4, 60, x.MaxHealth * .2 } };
#endif
        targets.push_back(x);
    }
    for (int i = 0; i < m; ++i, b += 9)
    {
        Body x; x.Tank = b[0] > 0; x.Pool = x.MaxPool = b[1]; x.Reach = b[2]; x.Own = b[3];
#ifdef KIT
        x.Kit = { 1.0, b[2], b[4], b[5], b[6], b[7] };
#endif
        bodies.push_back(x);
    }
    fight.DrawSec = f[0]; fight.D1 = f[1]; fight.AoeExp = f[2]; fight.Lust = f[3] != 0; fight.Burst = { f[4], f[5] }; fight.Heal = fight.AfterOom = f[6]; 
    fight.Answer.Interrupts = { { 15, 0, false }, { 15, 0, false }, { 15, 0, false }, { 12, 0, false } };
    fight.Answer.Stops = { { 60, 0, 3, true, true, true }, { 45, 0, 4, false, false, true } };
    fight.Removers = { { 0, 30, 0, {} } };
    fight.MaxChance = 0.25;
    SimResult kill; Step(fight, targets, bodies, &kill);
    double tank = 0, others = 0, survival = -1;
    for (Body const& x : bodies) { (x.Tank ? tank : others) += x.Deaths; survival = std::max(survival, x.Survival); }
    out[0] = tank; out[1] = others; out[2] = kill.Killed ? kill.KillSec : -1; out[3] = survival; out[4] = kill.DamageStart;
    return DeathChance(tank + others);
}
