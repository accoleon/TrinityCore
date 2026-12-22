"""latency.py: the seconds between the tank's stand and the dealers' work on the stack, ours, and the dealers' distance to the tank round the stand on both sides.
pack = first `stand_pack` row with 70% of the fighting creatures within 8 yd of the tank; first = first second a dealer strikes 3+ creatures; major = its first major cast at or after -3 s.
Then: threat holds, the damage a second from `pack` on, and the majors spent in the 60 s before the stand (creatures alive at that cast, seconds to the stand)."""
import math, sqlite3
from opening import *
med = lambda v: st.median(v) if v else float("nan")
qu = lambda v: "%5.1f (%.1f, %.1f)" % (st.quantiles(v, n=4)[1], st.quantiles(v, n=4)[0], st.quantiles(v, n=4)[2]) if len(v) > 1 else "-"
M1 = {"Warrior-Arms": {107574}, "Druid-Feral": {102543}, "Rogue-Outlaw": {13750}}


def at(p, t, tol=2.0):
    b = min(p, key=lambda x: abs(x[0] - t), default=None)
    return b if b and abs(b[0] - t) <= tol else None


def first3(q, sp, lo=-12):
    r = [(x[0], x[3]) for x in q.dmg.get(sp, ()) if x[0] >= lo]
    return next((t for i, (t, _) in enumerate(r) if len({c for u, c in r[i:i + 80] if u < t + 1}) >= 3), None)


def pack70(q):
    path, run, start, group = q.db; con = sqlite3.connect(f"file:{path}?mode=ro&immutable=1", uri=True); t0 = start + int(q.S * 1000)
    for t, n, f in con.execute("select t,json_extract(payload,'$.near'),json_extract(payload,'$.fighting') from event where run_id=? and feature='pull' and type='stand_pack' and t between ? and ? "
                               "and json_extract(payload,'$.group')=? and json_extract(payload,'$.stand')=1 order by t", (run, t0 - 200, t0 + 30000, group)):
        if f and n >= .7 * f: return (t - t0) / 1000


if __name__ == "__main__":
    ours = G["ours"]
    for q in ours: q.p70 = pack70(q)
    for lo, hi in ((5, 7), (8, 99)):
        qs = [q for q in ours if lo <= max(q.n[k] for k in range(15)) <= hi]
        print(f"ours, most alive 0-15 s {lo}-{hi}: {len(qs)} stands; pack on the tank {qu([q.p70 for q in qs if q.p70 is not None])} s; the chain's own collapse row {qu([q.collapsed for q in qs if q.collapsed is not None])} s")
        for sp in DPS:
            a = [(q.p70, first3(q, sp), next((t for t, x in q.casts[sp] if t >= -3 and x in M1[sp]), None)) for q in qs if q.p70 is not None and dead(q, sp) > 15]
            print(f"  {sp:14s} stand to first 3+ {qu([f for p, f, m in a if f is not None])} | pack to first 3+ {qu([f - p for p, f, m in a if f is not None])} | stand to major {qu([m for p, f, m in a if m is not None and m < 20])} | pack to major {qu([m - p for p, f, m in a if m is not None and m < 20])} | no major in 20 s {sum(m is None or m >= 20 for p, f, m in a)}/{len(a)}")
    print("\ndealer's distance to the tank, yd, median at s from the stand")
    for g in ("+24", "refs", "ours"):
        for sp in DPS + ("Shaman-Restoration",):
            o = []
            for t in (-10, -6, -3, -1, 0, 1, 2, 3, 5, 8):
                d = [math.dist(a[1:], b[1:]) for q in G[g] if (a := at(q.pos.get(sp, []), t)) and (b := at(q.pos.get("Monk-Brewmaster") or q.pos.get(next((k for k in q.pos if k not in DPS + ("Shaman-Restoration",)), ""), []), t))]
                o.append(f"{t}:{med(d):.0f}")
            if "nan" not in o[0]: print(f"  {g:5s}{sp:20s}" + " ".join(o))
    print("\nthreat holds in 0-10 s, ours: stands with one, by kind (dealer-stands)")
    for sp in DPS:
        c = Counter(w for q in ours for w in {w for t, w in q.holds.get(sp, ()) if 0 <= t <= 10}); held = []
        for q in ours:
            h, on = 0, None
            for t, w in q.holds.get(sp, ()):
                if w.startswith("hold"): on = max(0, t) if on is None else on
                elif on is not None: h += max(0, min(t, 10) - on) if on < 10 else 0; on = None
            held.append(h + (10 - on if on is not None and on < 10 else 0))
        print(f"  {sp:14s}{dict(c)}; seconds held of the first 10: mean {st.mean(held):.2f}, stands above 2 s {sum(h > 2 for h in held)}/{len(held)}")
    print("\nmajors spent before the stand and not back at it: seconds before the stand, creatures alive in that second")
    for sp in DPS:
        cd = {"Warrior-Arms": 60, "Druid-Feral": 90, "Rogue-Outlaw": 50}[sp]
        for g in ("refs", "ours"):
            v = [(t, q) for q in G[g] for t in [max([t for t, x in q.allcasts.get(sp, ()) if x in M1[sp] and t < -3] or [-999])] if t > -cd]
            n = sum(bool(q.casts.get(sp)) for q in G[g])
            near = [(-t) for t, q in v]; print(f"  {g:5s}{sp:14s}{len(v)}/{n}: at {qu(near)} s before; in the last 10/20/30 s: " + "/".join(str(sum(x <= k for x in near)) for k in (10, 20, 30)))
