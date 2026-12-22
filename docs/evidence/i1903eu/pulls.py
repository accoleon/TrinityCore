"""pulls.py: each fight (creatures alive without a 2 s gap) up to The Hoardmonger: creatures, most alive at once, health, length, time from
the first hit to the most alive, seconds with 1-2 left at the end, damage a second, damage a second while 80% of the most are alive.
Usage: pulls.py [refs|KEY ...]"""
import statistics as st, sys
import pack_lib as L


def fights(s):
    n = L.alive_at(s); ks = sorted(n); out = []
    dmg = {}
    for rows in s.dmg.values():
        for x in rows:
            dmg[int(x[0])] = dmg.get(int(x[0]), 0) + x[2]
    i = 0
    while i < len(ks):
        j = i
        while j + 1 < len(ks) and ks[j + 1] - ks[j] <= 2:
            j += 1
        a, b = ks[i], ks[j]; seg = [n[k] for k in range(a, b + 1) if k in n]
        cr = [v for v in s.life.values() if a <= int(v[0]) <= b and v[2] > 1e6]
        if cr and b - a >= 4:
            peak = max(seg); tp = next(k for k in range(a, b + 1) if n.get(k, 0) >= .8 * peak)
            last_big = max(k for k in range(a, b + 1) if n.get(k, 0) >= 3) if peak >= 3 else a
            big = [k for k in range(a, b + 1) if n.get(k, 0) >= .8 * peak]
            out.append(dict(a=a, b=b, n=len(cr), peak=peak, hp=sum(v[2] for v in cr) / 1e6, sec=b - a + 1, to_peak=tp - a, tail=b - last_big if peak >= 3 else 0,
                            dps=sum(dmg.get(k, 0) for k in range(a, b + 1)) / (b - a + 1) / 1e6, big=sum(dmg.get(k, 0) for k in big) / len(big) / 1e6,
                            deaths=sum(a <= t <= b for _, t in s.deaths)))
        i = j + 1
    return out


def show(f):
    return f"{f['a']:5d}-{f['b']:4d}  {f['n']:3d} {f['peak']:3d}  {f['hp']:6.0f}M {f['sec']:4d}s  to most {f['to_peak']:3d}  tail {f['tail']:3d}  {f['dps']:5.2f}M/s  at most {f['big']:5.2f}M/s  deaths {f['deaths']}"


if __name__ == "__main__":
    for sel in L.REFS:
        s = L.ref(sel); print(s.label, f"boss at {s.hi:.0f}")
        for f in fights(s):
            print("  ", show(f))
    al = []
    for k in L.ARCH:
        fs = [f for s in L.ours(k) for f in fights(s)]; al += fs
    print("ours, all runs, median by most alive at once")
    for lo, hi in ((1, 1), (2, 2), (3, 4), (5, 6), (7, 9), (10, 13), (14, 30)):
        x = [f for f in al if lo <= f["peak"] <= hi]
        if x:
            m = lambda c: st.median(f[c] for f in x)
            print(f"  {lo:2d}-{hi:2d}: {len(x):4d} fights  n {m('n'):4.0f}  {m('hp'):5.0f}M {m('sec'):4.0f}s to most {m('to_peak'):3.0f} tail {m('tail'):3.0f}  {m('dps'):4.2f}M/s at most {m('big'):4.2f}M/s  deaths {sum(f['deaths'] for f in x) / len(x):.2f}")
