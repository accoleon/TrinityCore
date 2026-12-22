"""A Brewmaster's health at one boss, in 0.1 s steps: Stagger, the brews, Celestial Infusion, Fortifying Brew as ../i1903fr corrected it, its own heals.
Mechanics as ../i1903fr/readers/sim.py, which replays whole runs; here a hit is (time, size after armor and Versatility and before everything below, armored?, name) so that
a script's schedule can be replayed as well as a log. Kept in one class: Party (replay.py) steps it with the four others."""
import math
K = 3430 * 1.321                                                # ../i1903fd/sim.py: the rating that staggers half
PB, CI, BOB, FB, NIU, POT, STONE = "Purifying Brew", "Celestial Infusion", "Black Ox Brew", "Fortifying Brew", "Invoke Niuzao", "health potion", "Healthstone"
OTHERS = [55e3, 46e3, 45e3, 51e3, 45e3, 45e3]; OWN = [59e3, 64e3, 66e3, 80e3, 90e3, 110e3]; EDGE = (.05, .15, .30, .45, .60)     # tank-heal.txt, i1903dj, by missing health
CF = 1 + .7 * .421                                              # Celestial Fortune on every heal
class Tank:
    def __init__(s, pool=1465e3, plan=None, heal=1.0, recharge=1.83, own=OWN, others=OTHERS):
        s.base = pool; s.hp = pool; s.t = 0.0; s.pool = 0.0; s.tk = 0.0; s.next = 0.5; s.heal = heal; s.rate = recharge; s.own, s.others = own, others
        s.ci = 0.0; s.ci_to = -1.0; s.fb_to = -1.0; s.fb_gain = 0.0; s.niu_to = -1.0; s.eod = 0.0; s.eod_to = -1.0; s.eod_cd = -1.0
        s.pb = 2.0; s.cic = 2.0; s.ready = {BOB: 0.0, FB: 0.0, NIU: 0.0, POT: 0.0, STONE: 0.0}; s.gcd = -1.0; s.pur = []; s.uses = []; s.recent = []; s.low = 1.0; s.dead = None
        s.plan = plan or {}; s.rally = 1.0; s.shield = 1.0; s.log = None
    def cap(s): return s.base * (1.2 if s.t < s.fb_to else 1.0) * s.rally
    def f(s): return s.hp / s.cap()
    def gain(s, a, cf=True): s.hp = min(s.cap(), s.hp + a * (CF if cf else 1.0))
    def lose(s, a, name):
        if s.eod > 0 and s.t < s.eod_to: u = min(s.eod, a); s.eod -= u; a -= u
        if name == "Stagger": a = min(a, s.hp - 1)              # its spell cannot kill
        s.hp -= a; s.recent.append((s.t, name, a)); s.recent = [x for x in s.recent if x[0] > s.t - 10]
        if s.hp < .4 * s.cap() and s.t > s.eod_cd: s.eod_cd = s.t + 15; s.eod = max(.08 * s.cap(), .3 * sum(c for u, c in s.pur if s.t - u <= 10)); s.eod_to = s.t + 15
        s.low = min(s.low, s.f())
        if s.hp <= 0 and s.dead is None: s.dead = (round(s.t, 1), name)
    def hit(s, size, armored, name, absorbed=0.0):
        if s.t < s.fb_to: size *= .8
        size *= s.shield; rt = 2520 * 1.243 * 3.43 * (1 + .8 * max(0.0, 1 - s.f())); sh = rt / (rt + K) * (1.0 if armored else .58)
        s.pool += size * sh; s.tk = s.pool / 20; d = max(0.0, size * (1 - sh) - absorbed)
        if s.ci > 0 and s.t < s.ci_to: u = min(s.ci, .3 * d); s.ci -= u; d -= u
        s.lose(d, name)
    def use(s, what):
        s.uses.append((round(s.t, 1), what, round(s.f(), 2)))
        if what == PB: s.pb -= 1; c = min(s.pool, max(.6 * s.pool, .08 * s.cap())); s.tk *= (s.pool - c) / s.pool if s.pool else 0; s.pool -= c; s.pur.append((s.t, c)); s.gain(.25 * c)
        elif what == CI: s.cic -= 1; s.ci = 680e3; s.ci_to = s.t + 16
        elif what == BOB: s.ready[BOB] = 120.0; s.pb = 2.0; s.cic = min(2.0, s.cic + 1)
        elif what == FB: s.ready[FB] = 360.0; s.fb_to = s.t + 15; s.fb_gain = .2 * s.base; s.hp += s.fb_gain
        elif what == NIU: s.ready[NIU] = 120.0; s.niu_to = s.t + 25
        elif what in (POT, STONE): s.ready[what] = 9999.0; s.gain(547e3 if what == POT else .25 * s.cap(), False)
    def step(s, t, hits, plan):
        """One 0.1 s step to `t`; `plan(s)` names what to use now."""
        dt = t - s.t; s.t = t
        if s.dead: return
        if s.fb_gain and t >= s.fb_to: s.hp = max(1.0, s.hp - s.fb_gain); s.fb_gain = 0.0
        s.pb = min(2.0, s.pb + dt * s.rate / 16); s.cic = min(2.0, s.cic + dt * s.rate / 72)
        for k in (BOB, FB): s.ready[k] = max(0.0, s.ready[k] - dt * s.rate)
        s.ready[NIU] = max(0.0, s.ready[NIU] - dt)
        while s.next <= t:
            if s.pool > 0: d = min(s.tk, s.pool); s.pool -= d; s.lose(d * (.6 if t < s.niu_to else 1.0), "Stagger")
            s.next += .5
        for h in hits: s.hit(*h)
        if s.dead: return
        k = sum(1 - s.f() >= e for e in EDGE); s.gain((s.own[k] + s.others[k]) * s.heal * dt)
        for what in plan(s):
            if s.dead: break
            s.use(what)
def rules(s, deadly=False, fb_at=.40, boss=True):
    """The rows of 268_brewmaster.dsl at a boss as they stand: Fortifying Brew at 35 percent, or at `fb_at` or on one deadly ability with the projection deadly; a health
    potion under a quarter; Purifying Brew on a Heavy or Moderate Stagger and on any with both charges; Celestial Infusion whenever it is ready and none stands."""
    out = []; f, p = s.f(), s.pool / s.cap()
    if s.ready[FB] <= 0 and s.t >= s.fb_to and (f <= .35 or deadly): out.append(FB)
    if f < .25 and s.ready[POT] <= 0: out.append(POT)
    if s.t < s.gcd: return out
    if s.pb >= 1 and (p >= .3 or (p > 0 and s.pb >= 2)): out.append(PB)
    elif s.cic >= 1 and not (s.ci > 0 and s.t < s.ci_to): out.append(CI)
    elif s.ready[BOB] <= 0 and s.pb < 1 and s.cic < 1 and not (s.ci > 0 and s.t < s.ci_to): out.append(BOB)
    elif s.ready[NIU] <= 0: out.append(NIU)
    if out and out[-1] in (PB, CI, NIU): s.gcd = s.t + 1.0
    return out
