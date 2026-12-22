"""hold_sim.py: ../i1903eu/projection.py's replay (recorded fights in their order and gaps) with the majors held only while the fight standing now ends within H s and the next fight's
stand is at most N s away; ratio of the fight seconds to the replay without the hold. `large`: every two following fights joined into one, as larger gathers would."""
import statistics as st
import standlib
from projection import *


def play(fs, H, N, first=5.0):
    t = tot = 0.0; off = [0.0] * 3; until = [-1.0] * 3
    for i, (gap, cr) in enumerate(fs):
        t += gap; t0 = t; c = [[at, h] for at, h in cr]; cur = None; since = 0
        nxt = fs[i + 1][0] + first if i + 1 < len(fs) else 999
        while any(h > 0 for _, h in c):
            al = [x for x in c if x[1] > 0 and t0 + x[0] <= t]
            if al:
                n = len(al); hp = [x[1] for x in al]; left = 0; hs = sorted(hp); done = 0
                if H:
                    for k, h in enumerate(hs): left += (h - done) * (n - k) / (D1 * 1.33 * (n - k) ** A); done = h
                    if any(t0 + x[0] > t for x in c): left = 99
                hold = H and left < H and left + nxt < N
                for k, (buff, rec) in enumerate(CDS):
                    if t >= off[k] and t - t0 >= first and not hold: off[k] = t + rec; until[k] = t + buff
                x = sum(t < u for u in until) / 3; d = D1 * n ** A * (1 + B * x) * DT; hi = max(al, key=lambda v: v[1])
                if cur is None or cur[1] <= 0 or (hi[1] > 1.5 * cur[1] and t - since >= 4): cur = hi; since = t
                for v in al: v[1] -= d * (1 - F) / n
                cur[1] -= d * F
            t += DT
            if t - t0 > 400: break
        tot += t - t0
    return tot


if __name__ == "__main__":
    P = []
    for k in L.ARCH:
        for s in L.ours(k):
            fs, last = [], 0
            for g in fights(s):
                cr = [(v[0] - g["a"], v[2] / 1e6) for v in s.life.values() if g["a"] <= v[0] <= g["b"] and v[2] > 5e5]
                if cr: fs.append((g["a"] - last, cr)); last = g["b"]
            if len(fs) >= 4: P.append(fs)
    big = [[(a[0], a[1] + [(x + 3, h) for x, h in b[1]]) for a, b in zip(fs[::2], fs[1::2])] for fs in P]
    for name, Q in (("as recorded", P), ("large", big)):
        base = [play(fs, 0, 0) for fs in Q]
        for H, N in ((4, 30), (6, 30), (6, 60), (8, 45), (10, 60), (15, 60)):
            r = [play(fs, H, N) / b for fs, b in zip(Q, base)]; print(f"{name:12s} hold when the fight ends within {H:2d} s and the next stand is within {N} s: ratio median {st.median(r):.3f} mean {st.mean(r):.3f} (tenth {sorted(r)[len(r) // 10]:.3f}, nine tenths {sorted(r)[len(r) * 9 // 10]:.3f}), {len(r)} parties")
        print(f"{name:12s} first major {5} -> 2.5 s after the stand: ratio median {st.median(play(fs, 0, 0, 2.5) / b for fs, b in zip(Q, base)):.3f}")
