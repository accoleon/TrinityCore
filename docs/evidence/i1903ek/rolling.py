#!/usr/bin/env python3
"""Replay of the Deep Wounds 262115 ticks on the boss from the hits that apply it: Execute, and critical Mortal Strike, Slam and Heroic
Strike (Deep Wounds 1261060, Mortal Wounds 1261062). Duration 7.98 s, a tick a second, a running bleed's remainder spread over the new one.

  rolling.py DB:RUNS ...

whole = the remainder in whole ticks (7 of 7.98 less those dealt), fraction = remaining time / period. "no storm" drops the
applications during Bladestorm (between two Bladestorm hits up to 1.3 s apart). The base tick of one application is fitted to 1 for all, so
a row is the mean tick in units of one application's tick; the measured column is the archive's mean non-critical-equivalent tick in k.
"""
import bisect, statistics as st, sys
import boss
N, CR = 7.98, 2.25


def replay(rows, whole, storm):
    bs = sorted({t for t, s, a, c in rows if s == "Bladestorm"})
    def inside(t):
        k = bisect.bisect(bs, t)
        return 0 < k < len(bs) and bs[k] - bs[k - 1] < 1.3
    app = [t for t, s, a, c in rows if s == "Execute" or (c and s in ("Mortal Strike", "Slam", "Heroic Strike"))]
    if not storm: app = [t for t in app if not inside(t)]
    end = max((r[0] for r in rows), default=0)
    out, amt, start, nxt, done = [], 0.0, None, None, 0
    ev = sorted([(t, 0) for t in app])
    i = 0
    while True:
        ta = ev[i][0] if i < len(ev) else 1e9
        tt = nxt if nxt is not None and nxt <= start + N else 1e9
        if min(ta, tt) > end: break
        if tt <= ta:
            out.append(amt); done += 1; nxt += 1.0
        else:
            i += 1
            if start is None or ta >= start + N: amt, nxt = 1.0, ta + 1.0
            else:
                left = (7 - done) if whole else (start + N - ta)
                amt = 1.0 + amt * max(left, 0) / N
            start, done = ta, 0
    return out


def main():
    boss.SP = boss.mc.Spells(db2=True)
    sets = {"reference": [], "ours": []}
    for b, nm in (("hoard", "The Hoardmonger"), ("sentinel", "Sentinel of Winter"), ("nalorakk", "Nalorakk")):
        ref, T, pl, ab = boss.load_ref("26582959", b); boss.SP.names.update(ab)
        sets["reference"].append([d for d in pl["Warrior-Arms"]["dmg"] if d[5] == nm])
    for x in boss.ours("hoard", 24, sys.argv[1:]):
        if x[0] == "Warrior-Arms": sets["ours"].append([d for d in x[2] if d[5] == "The Hoardmonger"])
    print(f"{'side':10s} {'ticks':>6s} {'measured k':>10s} | {'whole, no storm':>15s} {'whole':>6s} {'fraction':>8s} | k per unit at: whole-no-storm, fraction")
    for side, ds in sets.items():
        R = [[(d[0], boss.SP.name(d[1]), d[2] / 1e3, bool(d[4])) for d in x] for x in ds]
        m = [a / (CR if c else 1) for r in R for t, s, a, c in r if s == "Deep Wounds" and a > 0]
        f = lambda **k: st.mean([v for r in R for v in replay(r, **k)])
        a, b, c = f(whole=True, storm=False), f(whole=True, storm=True), f(whole=False, storm=True)
        n = [sum(len(replay(r, **k)) for r in R) for k in (dict(whole=True, storm=False), dict(whole=False, storm=True))]
        print(f"{side:10s} {len(m):6d} {st.mean(m):10.2f} | {a:15.2f} {b:6.2f} {c:8.2f} | {st.mean(m)/a:.2f} {st.mean(m)/c:.2f}   replayed ticks {n[0]} -> {n[1]}")


if __name__ == "__main__":
    main()
