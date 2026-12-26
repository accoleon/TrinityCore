"""reach.py ARCHIVE [NAMES] [--spans]: seconds in combat (first pull to the end of the key) a living member spends beyond REACH yards of its living healer or
out of its sight (`Combat.spacing.party_sight`), per key, and each span of 3 s and longer with what moved the member and the healer in it."""
from common import *
import math, collections, bisect
REACH = 40.0
def series(k, g):
    _, run, inst, start, end = KEYS[k]
    return c.execute("select t,x/100.0,y/100.0,z/100.0,hp,max_hp,flags from member_sample where guid=? and run_id=? and t between ? and ? order by t", (g, run, start, end)).fetchall()
def at(s, ts, t):
    i = bisect.bisect_right(ts, t) - 1
    return s[i] if i >= 0 and t - ts[i] <= 2500 else None
def sight(k, g):
    """[t, sees the healer], in the rows' order."""
    out = []
    for t, _, p in rows(k, "spacing", "party_sight", guid=g):
        out.append((t, p["what"] == "end" or p["healer_los"] == 1))
    return out
def spans_of(k):
    """[guid, begin ms, end ms, far s, unseen s, max yd, min health %]"""
    _, run, inst, start, end = KEYS[k]
    healer = guids(k, 65)[0]
    H = series(k, healer); HT = [r[0] for r in H]
    out, secs = [], collections.Counter()
    for g in guids(k):
        if g == healer: continue
        S = series(k, g); T = [r[0] for r in S]; L = sight(k, g); LT = [r[0] for r in L]
        cur = None
        for t in range(start, end, 1000):
            a, h = at(S, T, t), at(H, HT, t)
            i = bisect.bisect_right(LT, t) - 1
            bad = None
            if a and h and a[6] & 1 and h[6] & 1 and a[6] & 4:
                d = math.dist(a[1:4], h[1:4]); los = i < 0 or L[i][1]
                if d > REACH or not los: bad = (d, los, 100.0 * a[4] / max(1, a[5]))
            if bad:
                secs[g, "far" if bad[0] > REACH else "unseen"] += 1
                if cur and t - cur[2] <= 2000: cur[2] = t
                else:
                    cur = [g, t, t, 0, 0, 0.0, 100.0]; out.append(cur)
                cur[3] += bad[0] > REACH; cur[4] += not bad[1]; cur[5] = max(cur[5], bad[0]); cur[6] = min(cur[6], bad[2])
    return healer, out, secs
if __name__ == "__main__":
    total = []
    for k, (label, run, inst, start, end) in KEYS.items():
        healer, sp, secs = spans_of(k); tank = guids(k, 250)[0]
        far = sum(v for (g, w), v in secs.items() if w == "far"); un = sum(v for (g, w), v in secs.items() if w == "unseen")
        total.append((far, un))
        print(f"== {label}: beyond reach {far} s, within reach but unseen {un} s | " + ", ".join(f"{SPEC[MEMBERS[g][2]]} {secs[g,'far']}+{secs[g,'unseen']}" for g in guids(k) if g != healer) + f" | spans of 3 s: {sum(1 for s in sp if s[2]-s[1]>=2000)}")
        if "--spans" not in sys.argv: continue
        for g, b, e, f, u, d, hp in sorted(sp, key=lambda s: s[1]):
            if e - b < 2000: continue
            T = series(k, tank); H = series(k, healer); S = series(k, g)
            tt, ht, st = ([r[0] for r in x] for x in (T, H, S))
            m, h, a = at(T, tt, b), at(H, ht, b), at(S, st, b)
            def who(x):
                cl = collections.Counter()
                for t, _, p in rows(k, "owner", "claim", b - 2000, e, x): cl[f"{p['owner']}/{p['caller']}"] += 1
                w = collections.Counter(p["result"] for _, _, p in rows(k, "way", "round", b - 3000, e, x))
                mv = sum(1 for r in x_s[x] if b <= r[0] <= e and r[6] & 2); n = sum(1 for r in x_s[x] if b <= r[0] <= e) or 1
                return f"walk {100*mv//n}% " + ",".join(f"{o}x{n}" for o, n in cl.most_common(4)) + (" way:" + ",".join(f"{o}x{n}" for o, n in w.most_common(4)) if w else "")
            x_s = {g: S, healer: H}
            print(f"  {sec(k,b):6.0f}-{sec(k,e):4.0f} {SPEC[MEMBERS[g][2]]:9s} far {f:2d} unseen {u:2d} max {d:3.0f} yd hp>={hp:3.0f} | h-tank {math.dist(h[1:4], m[1:4]) if h and m else -1:3.0f} m-tank {math.dist(a[1:4], m[1:4]) if a and m else -1:3.0f} | M {who(g)} | H {who(healer)}")
    import statistics
    print("median per key: beyond reach", statistics.median(x[0] for x in total), "unseen", statistics.median(x[1] for x in total), "both", statistics.median(sum(x) for x in total))
    # The logs' measure on ours: a member that struck or was struck within 5 s, 2-D.
    out = []
    for k, (label, run, inst, start, end) in KEYS.items():
        healer = guids(k, 65)[0]; H = series(k, healer); HT = [r[0] for r in H]; n = 0; by = collections.Counter()
        for g in guids(k):
            if g == healer: continue
            S = series(k, g); T = [r[0] for r in S]
            v = [t for t, in c.execute("select t from damage_done where run_id=? and guid=? and t between ? and ? union all select t from damage_taken where run_id=? and guid=? and t between ? and ? and source is not null order by 1", (run, g, start, end) * 2)]
            for t in range(start, end, 1000):
                i = bisect.bisect_left(v, t - 5000)
                if i < len(v) and v[i] <= t + 5000:
                    a, h = at(S, T, t), at(H, HT, t)
                    if a and h and a[6] & 1 and h[6] & 1 and math.dist(a[1:3], h[1:3]) > REACH: n += 1; by[SPEC[MEMBERS[g][2]]] += 1
        out.append(n); print(f"logs' measure {label}: {n} s", dict(by))
    print("logs' measure, median per key:", statistics.median(out))
