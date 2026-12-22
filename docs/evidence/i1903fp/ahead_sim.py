"""ahead_sim.py: the replay of hold_sim.py with each dealer's own cooldown factor by creatures alive (../i1903eu/gain.txt: Feral 2.1 at 1, 1.9 at 10; Arms 1.6, 3.1; Outlaw 1.7, 2.3)
and the majors held while a fight with at least R times the creatures left now stands within N s. Fight seconds against no hold, and the seconds with 8 or more alive."""
import statistics as st, math
import standlib
from projection import *
M = ((2.1, 1.9), (1.6, 3.1), (1.7, 2.3)); CD3 = ((30, 90), (20, 64), (20, 50))
mult = lambda k, n: M[k][0] + (M[k][1] - M[k][0]) * min(1, math.log(max(1, n)) / math.log(10))


def play(fs, N, R, first=5.0, mincr=5, who=(0, 1, 2)):
    t = tot = big = 0.0; off = [0.0] * 3; until = [-1.0] * 3; at8 = 0; b8 = 0
    for i, (gap, cr) in enumerate(fs):
        t += gap; t0 = t; c = [[at, h] for at, h in cr]; cur = None; since = 0; seen8 = False
        peak = lambda f: len(f[1])
        while any(h > 0 for _, h in c):
            al = [x for x in c if x[1] > 0 and t0 + x[0] <= t]
            if al:
                n = len(al); hs = sorted(x[1] for x in al); left = done = 0
                for k, h in enumerate(hs): left += (h - done) * (n - k) / (D1 * 1.33 * (n - k) ** A); done = h
                hold = False
                if N and i + 1 < len(fs):
                    m = peak(fs[i + 1]); hold = m >= mincr and m >= R * n and left + fs[i + 1][0] + first <= N
                for k, (buff, rec) in enumerate(CD3):
                    if t >= off[k] and t - t0 >= first and not (hold and k in who): off[k] = t + rec; until[k] = t + buff
                d = .55 * n ** A * (.25 + .25 * sum(mult(k, n) if t < until[k] else 1 for k in range(3))) * DT; hi = max(al, key=lambda v: v[1])
                if cur is None or cur[1] <= 0 or (hi[1] > 1.5 * cur[1] and t - since >= 4): cur = hi; since = t
                for v in al: v[1] -= d * (1 - F) / n
                cur[1] -= d * F; big += DT * (n >= 8)
            t += DT
            if t - t0 > 400: break
        tot += t - t0
    return tot, big


if __name__ == "__main__":
    P = []
    for k in L.ARCH:
        for s in L.ours(k):
            fs, last = [], 0
            for g in fights(s):
                cr = [(v[0] - g["a"], v[2] / 1e6) for v in s.life.values() if g["a"] <= v[0] <= g["b"] and v[2] > 5e5]
                if cr: fs.append((g["a"] - last, cr)); last = g["b"]
            if len(fs) >= 4: P.append(fs)
    base = [play(fs, 0, 0) for fs in P]; bg = sum(b[1] for b in base)
    print(f"{len(P)} parties, {st.median(b[0] for b in base):.0f} s of fights, {bg / len(P):.0f} s with 8+ alive")
    for who, nm in (((0, 1, 2), "all three"), ((1, 2), "Arms and Outlaw")):
        for N in (15, 20, 30, 45):
            for R in (1.5, 2, 3):
                r = [play(fs, N, R, who=who) for fs in P]; q = [a[0] / b[0] for a, b in zip(r, base)]
                print(f"{nm:16s} hold for a stand within {N} s of {R} times the creatures: fight seconds x{st.mean(q):.3f} (tenth {sorted(q)[len(q) // 10]:.3f}, nine tenths {sorted(q)[len(q) * 9 // 10]:.3f}), seconds with 8+ alive x{sum(a[1] for a in r) / bg:.3f}")
