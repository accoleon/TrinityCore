"""moved.py DB..: the tombs that leave the place they appeared at (their member stays there, rooted), the party's casts in the 1.5 s before each move, and
for the tombs with a Pulverize to come how many are broken too late and how many of their members are hit, moved or not."""
import sys, json, math, sqlite3, collections, random
from tombs import tombs
casts, tab, by, D = collections.Counter(), collections.defaultdict(collections.Counter), collections.Counter(), collections.defaultdict(list)
for db in sys.argv[1:]:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    S = collections.defaultdict(list)
    for i, u, t, x, y in q.execute("select instance_id,unit,t,c.x/100.0,c.y/100.0 from creature_sample c join unit on id=unit where run_id=? and entry=246591 order by t", (R,)): S[i, u].append((t, x, y))
    moves = []
    for i, u, b, e, x, y in q.execute("select instance_id,unit,begin_ms,end_ms,begin_x,begin_y from creature_combat join unit on unit.id=unit where run_id=? and entry=246591", (R,)):
        L = [(b, x, y)] + [v for v in S[i, u] if b < v[0] <= (e or b + 20000)]
        m = next(((L[n - 1][0], v[0], math.hypot(v[1] - x, v[2] - y), v[1], v[2]) for n, v in enumerate(L) if n and math.hypot(v[1] - x, v[2] - y) > 2), None)
        moves.append((i, b, x, y, m))
        if m:
            seen = set()
            for g, p in q.execute("select guid,payload from event_row where run_id=? and instance_id=? and t between ? and ? and feature='rotation' and type in('cast_verified','cast_unverified')", (R, i, m[0] - 700, m[1] + 700)):
                d = json.loads(p); seen.add(d.get("spell"))
            for sp in seen: casts[sp] += 1
            by["moves"] += 1
        else: by["still"] += 1
    for r in tombs(db, 100000)[1]:
        if not r["land"] or not r["inside"]: continue
        i, s = q.execute("select instance_id,started_ms from keystone_run where id=?", (r["key"],)).fetchone(); t0 = s + r["t"] * 1000
        g = next(g for g, n in q.execute("select guid,name from keystone_member where keystone_run=?", (r["key"],)) if n == r["name"])
        p = q.execute("select x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1", (R, i, g, t0 - 700, t0 + 700, t0)).fetchone()
        c = [(math.hypot(x - p[0], y - p[1]), m) for i2, b, x, y, m in moves if i2 == i and abs(b - t0) < 1200] if p else []
        if not c: continue
        d, m = min(c, key=lambda v: v[0])
        if d > 1.5: continue
        k = (r["role"], "moved off" if m else "still"); tab[k].update(n=1, late=r["spare"] < 0, hit=r["hit"] > 0, dead=bool(r["killed"])); tab[k]["stand"] += min(r["end"] or 15, 15)
        if r["role"] == "dps": D[db, r["key"]].append((bool(m), r["spare"] < 0, bool(r["killed"]), min(r["end"] or 15, 15)))
print(dict(by)); print("casts beside a move, the most frequent:", casts.most_common(14))
for k, c in sorted(tab.items()): print(f"{k[0]:7s} {k[1]:10s} tombs {c['n']:4d} mean stand {c['stand']/c['n']:.1f} s, late {c['late']} ({100*c['late']/c['n']:.0f} %), hit {c['hit']}, dead {c['dead']}")
rnd = random.Random(1)
def gap(L, f):
    a, b = [v[f] for x in L for v in x if v[0]], [v[f] for x in L for v in x if not v[0]]
    return sum(a) / len(a) - sum(b) / len(b)
L = list(D.values())
if any(v[0] for x in L for v in x):
    for f, n in ((1, "broken too late"), (2, "member dead"), (3, "stand s")):
        d = gap(L, f); h = 0
        for _ in range(5000):
            Z = []
            for x in L: m = [v[0] for v in x]; rnd.shuffle(m); Z.append([(a,) + v[1:] for a, v in zip(m, x)])
            h += abs(gap(Z, f)) >= abs(d) - 1e-9
        print(f"damage dealers, moved less still: {n} {d:+.3f}, chance {h/5000:.4f} (moved or not dealt at random inside each key)")
