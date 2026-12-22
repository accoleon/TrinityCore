"""The tank's plans that replay.py and logs.py compare. A plan knows `heavy`: when the hits a script or the learned casts name land on the tank, and how large each is before
Stagger and absorbs, as a share of its maximum health."""
from tank import PB, CI, BOB, FB, NIU, POT, STONE, K
def staggered(s, armored=True, f=None): rt = 2520 * 1.243 * 3.43 * (1 + .8 * max(0.0, 1 - (s.f() if f is None else f))); return rt / (rt + K) * (1.0 if armored else .58)
class Plan:
    """ci: hold Celestial Infusion for a heavy hit; pb: keep a Purifying Brew charge for after it; fb: 'deadly' ahead of any heavy hit it is ready for (the build before),
    'low' at 40 percent health alone, 'real' ahead of a heavy hit that leaves the tank under `floor` once Stagger and its absorbs are counted, 'last' the heavy hits from the
    last one back, a recovery apart; lead: how long before the hit Celestial Infusion may go up (it stands 16 s)."""
    def __init__(p, heavy, ci=False, pb=False, fb="deadly", floor=.25, lead=8.0, low=.40, recover=197.0, tail=4.0, free=.40, horizon=1e8, near=1e8, seen=None):
        p.heavy = sorted(heavy); p.ci, p.pb, p.fb, p.floor, p.lead, p.low, p.tail, p.free, p.horizon, p.near, p.seen = ci, pb, fb, floor, lead, low, tail, free, horizon, near, seen; p.at = set()
        if fb == "last":
            nxt = 1e9
            for t, size, a in reversed(p.heavy):
                if nxt - t >= recover: p.at.add(t); nxt = t
    def __call__(p, s):
        out = []; f, pool = s.f(), s.pool / s.cap(); nxt = next((h for h in p.heavy if h[0] > s.t), None); inn = nxt[0] - s.t if nxt else 1e9; up = s.ci > 0 and s.t < s.ci_to
        if s.ready[FB] <= 0 and s.t >= s.fb_to:
            go = f <= .35
            if p.fb == "deadly": go |= inn <= 1.5 and nxt[1] >= .9
            elif p.fb == "last": go |= inn <= 1.5 and nxt[0] in p.at
            elif p.fb == "real" and inn <= 1.5:
                size = nxt[1] * s.base / s.cap(); left = f - size * (1 - staggered(s, nxt[2])) * (.7 if up else 1) - (pool + size * staggered(s, nxt[2])) * .15; go |= left <= p.floor
            if go: out.append(FB)
        if f < .25 and s.ready[POT] <= 0: out.append(POT)
        if s.t < s.gcd: return out
        spare_pb = not p.pb or f <= .4 or inn > p.near or s.pb - 1 + max(0.0, inn) * (p.seen or s.rate) / 16 >= 1
        ci_ok = s.cic >= 1 and not up
        if ci_ok and p.ci and inn < p.horizon and f > p.free: ci_ok = inn <= p.lead or s.cic - 1 + max(0.0, inn - p.lead) * (p.seen or s.rate) / 72 >= 1
        if p.ci and s.cic >= 1 and not up and inn <= p.lead: out.append(CI)
        elif s.pb >= 1 and (pool >= .3 or (pool > 0 and s.pb >= 2)) and spare_pb: out.append(PB)
        elif ci_ok: out.append(CI)
        elif s.ready[BOB] <= 0 and s.pb < 1 and s.cic < 1 and not up: out.append(BOB)
        elif s.ready[NIU] <= 0: out.append(NIU)
        if out and out[-1] in (PB, CI, NIU): s.gcd = s.t + 1.0
        return out
CANDS = [("before", {}), ("CI held for the heavy hit", dict(ci=True)), ("CI + a Purifying Brew kept", dict(ci=True, pb=True)), ("CI, FB at low health only", dict(ci=True, fb="low")), ("CI, FB on the real projection 25%", dict(ci=True, fb="real")),
         ("CI, FB real 15%", dict(ci=True, fb="real", floor=.15)), ("CI, FB real 35%", dict(ci=True, fb="real", floor=.35)), ("CI, FB from the last back", dict(ci=True, fb="last")), ("CI + PB kept + FB real 25%", dict(ci=True, pb=True, fb="real")), ("FB real 25% alone", dict(fb="real")), ("FB low alone", dict(fb="low"))]
