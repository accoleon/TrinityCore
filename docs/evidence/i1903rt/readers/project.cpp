// BotGatherProjection.h (the base's or the tree's) over the creatures and members of one recorded gather: `Step`'s sums for the tank and the others.
#include "BotGatherProjection.h"
using namespace BotGatherProjection;
// what runs already at second 0: of \a known dealers' majors the seconds left, and the haste's
static double RUN_KNOWN = 0, RUN_LEFT[8] = {}, RUN_LUST = 0; static int RUN_N = 0;
extern "C" void running(int known, int n, double const* left, double lust) { RUN_KNOWN = known; RUN_N = n; for (int i = 0; i < n; ++i) RUN_LEFT[i] = left[i]; RUN_LUST = lust; }
static int NREM = 1; static double REMCD = 30; extern "C" void removers(int n, double cd) { NREM = n; REMCD = cd; }
static int ENR = 1; extern "C" void enrages(int on) { ENR = on; }
static double UNTIL = 0; extern "C" void until(double sec) { UNTIL = sec; }
static double SCATTER[300000]; extern "C" void scatter(int e, double v) { SCATTER[e] = v; }
static double REND[8] = {}, RHEALTH[8] = {}; extern "C" void raise(int i, double end, double health) { REND[i] = end; RHEALTH[i] = health; }
extern "C" int KILLFIRST; int KILLFIRST = 0;
extern "C" int traj(double* o, int max);
static std::vector<double> TR; static int TRON=0; extern "C" void trace(int on) { TRON = on; }
extern "C" int traj(double* o, int max) { int n = std::min<int>(max, TR.size()); std::copy(TR.begin(), TR.begin()+n, o); return n; }
extern "C" void order(int o) { ORDER = o; }
static int MYSTIC=0; extern "C" void mystic(int on) { MYSTIC = on; }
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
        if (x.Entry == 245139 && MYSTIC) x.Casts = { { 6.0, 8.5, 2.5, 110e3 * k, 110e3 * k, 0 }, { 23.5, 26.5, 3.5, 242e3 * k, 242e3 * k, 0 } };
        if (x.Entry == 245855) x.Summons = { { 245567, 5.5, 25.5, 3.53e6 * k } };
        if (x.Entry == 241809 && ENR) x.Enrages.push_back({ 1, 0.5, 40, { 241808 } });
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
        if (RHEALTH[i] > 0) x.Raises.push_back({ REND[i], RHEALTH[i], false });
        bodies.push_back(x);
    }
    fight.DrawSec = f[0]; fight.D1 = f[1]; fight.AoeExp = f[2]; fight.Lust = f[3] != 0; fight.Burst.Gain = f[4]; fight.Burst.Ready = f[5];
    fight.Burst.Known = std::size_t(RUN_KNOWN); for (int i = 0; i < RUN_N; ++i) fight.Burst.RunsSec.push_back(RUN_LEFT[i]);
    fight.LustLeftSec = RUN_LUST; fight.UntilSec = UNTIL;
    fight.Heal = fight.AfterOom = f[6];
    for (int i = 0; i < int(f[8]); ++i) fight.Answer.Interrupts.push_back({ i == 3 ? 12.0 : 15.0, 0, i == 4 });
    fight.Answer.Stops = { { 60, 0, 3, true, true, true }, { 45, 0, 4, false, false, true } };
    fight.Removers.clear(); for (int i = 0; i < NREM; ++i) fight.Removers.push_back({ 0, REMCD, uint32(i), {} });
    fight.MaxChance = 0.25;
    if (TRON) { TR.clear(); Walk(fight, targets, LethalSpike(bodies), [&](double t, std::vector<Target> const& cr, std::size_t alive, std::size_t reach, double pace, CastClock const&) {
        double tk=0, ot=0, st=0, en=0; for (Target const& x : cr) if (x.Health > 0 && x.ArriveSec <= t) { tk += x.Tank*x.Enraged()*(t<fight.DrawSec&&x.Drawn?DRAW_TANK_SHARE:1); ot += x.Other*x.Enraged(); st += x.Stacks; en += x.Tank*(x.Enraged()-1); }
        for (double v : { t, double(alive), double(reach), fight.D1*pace, tk, ot, st, en }) TR.push_back(v); }); }
    SimResult kill; Step(fight, targets, bodies, &kill);
    bool meets = PartySpikesMeet(targets, LethalSpike(bodies), fight.D1); out[7] = meets;
    double tank = 0, others = 0, survival = -1;
    for (Body const& x : bodies) { (x.Tank ? tank : others) += x.Deaths; survival = std::max(survival, x.Survival); }
    out[0] = tank; out[1] = others; out[2] = kill.Killed ? kill.KillSec : -1; out[3] = survival; out[4] = kill.DamageStart; out[5] = kill.Stacks;
    return DeathChance(tank + others);
}
