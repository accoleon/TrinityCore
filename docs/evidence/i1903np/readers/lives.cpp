// The projection's walk over the creatures of one recorded fight: the second at which each of them is dead. t: 6 a creature (health, entry, tank, other, arrive, beside); f: draw, d1, exponent, lust, gain, ready, -, -, health scale.
#include "BotGatherProjection.h"
using namespace BotGatherProjection;
extern "C" double lives(int n, double const* t, double const* f, double* out)
{
    std::vector<Target> targets; Fight fight; double const k = f[8];
    for (int i = 0; i < n; ++i, t += 6)
    {
        Target x; x.Health = x.MaxHealth = t[0]; x.Entry = uint32(t[1]); x.Tank = t[2]; x.Other = t[3]; x.Spike = 10 * t[3]; x.ArriveSec = t[4]; x.Drawn = t[5] == 0;
        if (x.Entry == 241814) x.Casts = { { 1.5, 3.6, 2.5, 110e3 * k, 110e3 * k, 0 }, { 9.5, 31, 3.5, 0, 0, .2 } };
        if (x.Entry == 245855) x.Summons = { { 245567, 5.5, 25.5, 3.53e6 * k } };
#ifdef SHIELD
        if (x.Entry == 241911) x.Shields = { { 7.25, 18.4, 60, x.MaxHealth * .2 } };
#endif
        targets.push_back(x); out[i] = -1;
    }
    fight.DrawSec = f[0]; fight.D1 = f[1]; fight.AoeExp = f[2]; fight.Lust = f[3] != 0; fight.Burst = { f[4], f[5] };
    fight.Answer.Interrupts = { { 15, 0, false }, { 15, 0, false }, { 15, 0, false }, { 12, 0, false } };
    fight.Answer.Stops = { { 60, 0, 3, true, true, true }, { 45, 0, 4, false, false, true } };
    double last = 0;
    SimResult const r = Walk(fight, targets, 1.05e6, [&](double at, std::vector<Target> const& now, std::size_t, std::size_t, double, CastClock const&)
    { last = at; for (int i = 0; i < n; ++i) if (out[i] < 0 && now[i].Health <= 0) out[i] = at; });
    for (int i = 0; i < n; ++i) if (out[i] < 0) out[i] = r.Killed ? r.KillSec : 1e9;
    return r.KillSec;
}
