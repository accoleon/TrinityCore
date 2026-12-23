// BotGatherProjection.h (the base's or the tree's) over the creatures and members of one recorded gather: `Step`'s sums for the tank and the others.
#include "BotGatherProjection.h"
using namespace BotGatherProjection;
// what runs already at second 0: of \a known dealers' majors the seconds left, and the haste's
static double RUN_KNOWN = 0, RUN_LEFT[8] = {}, RUN_LUST = 0; static int RUN_N = 0;
extern "C" void running(int known, int n, double const* left, double lust) { RUN_KNOWN = known; RUN_N = n; for (int i = 0; i < n; ++i) RUN_LEFT[i] = left[i]; RUN_LUST = lust; }
static double UNTIL = 0; extern "C" void until(double sec) { UNTIL = sec; }
static double SCATTER[300000]; extern "C" void scatter(int e, double v) { SCATTER[e] = v; }
extern "C" int KILLFIRST; int KILLFIRST = 0;
// t: 9 a creature (health, entry, tank, other, spike, arrive, beside, stacks, pack); b: 9 a member (tank, pool, max pool, reach, own, heal taken, dealt, health, spread);
// f: draw, d1, exp, lust, gain, ready, heal, health scale, interrupts, 0
// out: the sums of the tank and of the others, kill, survival, damage at the start, most enrage stacks, the least mean pool of the tank and of another member
extern "C" double project(int n, double const* t, int m, double const* b, double const* f, double* out)
{
    std::vector<Target> targets; std::vector<Body> bodies; Fight fight;
    for (int i = 0; i < n; ++i, t += 9)
    {
        Target x; x.Health = x.MaxHealth = t[0]; x.Entry = uint32(t[1]); x.Tank = t[2]; x.Other = t[3]; x.Spike = t[4]; x.ArriveSec = t[5]; x.Drawn = t[6] == 0;
        double const k = f[7];
        if (x.Entry == 241814) x.Casts = { { 1.5, 3.6, 2.5, 110e3 * k, 110e3 * k, 0 }, { 9.5, 31, 3.5, 0, 0, .2 } };
        if (x.Entry == 245855) x.Summons = { { 245567, 5.5, 25.5, 3.53e6 * k } };
        if (x.Entry == 241809) x.Enrages.push_back({ 1, 0.5, 40, { 241808 } });
        if (t[7] > 0) { x.Stacks = t[7]; x.StackBonus = 0.5; }
        if (x.Entry == 241911) x.Shields = { { 7.2, 18.4, 6.0, .2 * x.Health } };
        if (SCATTER[x.Entry] > 0) x.Scatter = SCATTER[x.Entry];
        x.Pack = uint32(t[8]); if (x.Entry == 245855 || x.Entry == 241816) x.PartySpike = x.Spike;
        targets.push_back(x);
    }
    for (int i = 0; i < m; ++i, b += 9)
    {
        Body x; x.Tank = b[0] > 0; x.Pool = b[1]; x.MaxPool = b[2]; x.Reach = b[3]; x.Own = b[4];
        x.Kit = { 1.0, b[3], b[5], b[6], b[7], b[8] };
                if (x.Tank && b[8] > .7) { x.Kit.Raw = .55; x.Kit.ReachSlope = f[9]; }
        bodies.push_back(x);
    }
    fight.DrawSec = f[0]; fight.D1 = f[1]; fight.AoeExp = f[2]; fight.Lust = f[3] != 0; fight.Burst.Gain = f[4]; fight.Burst.Ready = f[5];
    fight.Burst.Known = std::size_t(RUN_KNOWN); for (int i = 0; i < RUN_N; ++i) fight.Burst.RunsSec.push_back(RUN_LEFT[i]);
    fight.LustLeftSec = RUN_LUST; fight.UntilSec = UNTIL;
    fight.Heal = fight.AfterOom = f[6];
    for (int i = 0; i < int(f[8]); ++i) fight.Answer.Interrupts.push_back({ i == 3 ? 12.0 : 15.0, 0, i == 4 });
    fight.Answer.Stops = { { 60, 0, 3, true, true, true }, { 45, 0, 4, false, false, true } };
    fight.Removers = { { 0, 30, 0, {} } };
    fight.MaxChance = 0.25;
    SimResult kill; Step(fight, targets, bodies, &kill);
    bool meets = PartySpikesMeet(targets, LethalSpike(bodies), fight.D1); out[7] = meets;
    double tank = 0, others = 0, survival = -1;
    for (Body const& x : bodies) { (x.Tank ? tank : others) += x.Deaths; survival = std::max(survival, x.Survival); }
    out[0] = tank; out[1] = others; out[2] = kill.Killed ? kill.KillSec : -1; out[3] = survival; out[4] = kill.DamageStart; out[5] = kill.Stacks;
    return DeathChance(tank + others);
}
