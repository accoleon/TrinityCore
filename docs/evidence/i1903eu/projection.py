"""projection.py: every recorded fight of our +24 parties up to The Hoardmonger, in its order and with its recorded gaps, replayed before and
after this branch's strike target (column strikes; cooldowns and both add the withdrawn gate burst_waits). Damage = 0.55 M/s n^0.62 (1 + 0.97 x) M/s (curvefit.py, ours; x = share of the three major cooldowns running), 15% of it on
one creature by the new rule: the single-target share of our hits, 27%, times the 55% of the damage dealers' target time that no controller
order holds (target_reasons.txt). Cooldowns: Incarnation 20 s / 90 s, Avatar 20 / 64, Adrenaline Rush 15 / 50.
before: strikes spread evenly over the living (our strikes' health rank is 0.37-0.50), cooldowns on return, from 5 s into a fight.
after:  strikes on the largest creature, changed when another has 1.5 times its health and after 4 s; cooldowns wait by BurstWaits' rule,
whose fights ahead are the party's own next fights. Creatures join at their recorded first hit; no death, no change of the pulls' sizes."""
import math, statistics as st, sys
import pack_lib as L
from pulls import fights
D1, A, B, F, DT = .55, .62, .97, .27 * .55, .5
CDS = ((20, 90), (20, 64), (15, 50))


def worth(hs, buff):
    hs = sorted(h for h in hs if h > 0); done = sec = s = 0.0
    for i, h in enumerate(hs):
        n = len(hs) - i; dt = (h - done) * n / (D1 * 1.33 * n ** A); c = min(dt, buff - sec)
        if c > 0:
            s += n ** A * c; sec += c
        done = h
    return s / buff


def waits(now, later, buff, rec, t):
    """BotLustSchedule::Decide: worth of a cast now and the best fights after its recovery against the best fights without it."""
    w = [(at - t, worth(h, buff) * math.exp(-(at - t) / 1800)) for at, h in later]
    n = len(w); best = [0.0] * (n + 1)
    ready = lambda s: next((i for i in range(n) if w[i][0] >= s), n)
    for i in reversed(range(n)):
        v = w[i][1] if w[i][1] >= .5 else 0
        best[i] = max(best[i + 1], v + best[max(i + 1, ready(w[i][0] + rec))])
    v = worth(now, buff)
    return bool(n) and (v < .5 or best[0] > 1.2 * (v + best[ready(rec)]))


def run(fs, focus, gate):
    t = 0.0; off = [0.0] * 3; until = [-1.0] * 3; out = []; low = cs = 0; casts = []
    for i, (gap, cr) in enumerate(fs):
        t += gap; t0 = t; c = [[at, h] for at, h in cr]; cur = None; since = 0
        while any(h > 0 for _, h in c):
            al = [x for x in c if x[1] > 0 and t0 + x[0] <= t]
            if al:
                n = len(al); low += DT * (n <= 2); cs += DT * n
                for k, (buff, rec) in enumerate(CDS):
                    if t >= off[k] and t - t0 >= 5:
                        at = t + 40; later = []
                        if gate:
                            for g, q in fs[i + 1:i + 12]:
                                later.append((at, [h for _, h in q])); at += g + 40
                        if not gate or not waits([x[1] for x in al], later, buff, rec, t):
                            off[k] = t + rec; until[k] = t + buff; casts.append(n)
                x = sum(t < u for u in until) / 3; d = D1 * n ** A * (1 + B * x) * DT
                if focus:
                    hi = max(al, key=lambda v: v[1])
                    if cur is None or cur[1] <= 0 or (hi[1] > 1.5 * cur[1] and t - since >= 4):
                        cur = hi; since = t
                for v in al:
                    v[1] -= d * ((1 - F) if focus else 1) / n
                if focus:
                    cur[1] -= d * F
            t += DT
            if t - t0 > 400:
                break
        out.append(t - t0)
    return sum(out), low, cs, casts


if __name__ == "__main__":
    print("fight seconds a party up to The Hoardmonger or its first wipe (medians): recorded | before | strikes | cooldowns | both; seconds at 1-2 alive, creature-seconds, mean alive at a cooldown's cast")
    allr = []
    for k in L.ARCH:
        R = []
        for s in L.ours(k):
            fs, last, rec = [], 0, 0
            for g in fights(s):
                cr = [(v[0] - g["a"], v[2] / 1e6) for v in s.life.values() if g["a"] <= v[0] <= g["b"] and v[2] > 5e5]
                if cr:
                    fs.append((g["a"] - last, cr)); last = g["b"]; rec += g["sec"]
            if len(fs) >= 4:
                R.append((rec, *(run(fs, f, b) for f, b in ((0, 0), (1, 0), (0, 1), (1, 1)))))
        if not R:
            continue
        m = lambda i, j=0: st.median(r[i][j] for r in R)
        c = lambda i: st.mean(x for r in R for x in r[i][3])
        print(f"{k:4s} {len(R):2d} parties  {st.median(r[0] for r in R):4.0f} | {m(1):4.0f} | {m(2):4.0f} | {m(3):4.0f} | {m(4):4.0f}   low {m(1, 1):4.0f} -> {m(4, 1):4.0f}   cs {m(1, 2):5.0f} -> {m(4, 2):5.0f}   at cast {c(1):.1f} -> {c(3):.1f} / {c(4):.1f}")
        allr += R
    for i, n in ((2, "strikes"), (3, "cooldowns"), (4, "both")):
        print(n, f"median ratio {st.median(r[i][0] / r[1][0] for r in allr):.3f}  (worst {max(r[i][0] / r[1][0] for r in allr):.3f}, best {min(r[i][0] / r[1][0] for r in allr):.3f}, {len(allr)} parties)")
    q = st.median(r[2][0] / r[1][0] for r in allr); TR = {"0.66": (835 - 439), "0.4": (1113 - 439)}
    print("after The Hoardmonger (i1903eo/projection.txt: trash fights at each exponent, bosses 439 s, out of combat 211-235 s):")
    for e, v in TR.items():
        print(f"  exponent {e}: trash {v} -> {v * q:.0f} s; with bosses and walks {v + 439 + 211}-{v + 439 + 235} -> {v * q + 439 + 211:.0f}-{v * q + 439 + 235:.0f} s; The Hoardmonger must die by {1921 - (v * q + 439 + 235):.0f}-{1921 - (v * q + 439 + 211):.0f} s")
