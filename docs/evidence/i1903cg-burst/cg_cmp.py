"""Per key and pooled: the second gather's stand (h0 = the Spirit of Hunger's first hit) of several archives, `label=db:run` each.

With two or more, a permutation test (every split of the keys) says how often chance alone gives a difference of the means this large."""
import collections, itertools, json, math, sqlite3, statistics as st, sys

CD = {31884: "AvWr", 49028: "DRW", 121471: "ShBl", 107574: "Avat", 114050: "Asce", 191634: "Stmk", 280719: "SecT", 167105: "CSm", 227847: "Blst", 446035: "Blst", 55233: "VampB"}

def keys(db, run):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    q = lambda s, *x: c.execute(s, x).fetchall()
    nm, un = dict(q("select guid,name from bot")), dict(q("select id,name from unit"))
    for inst, s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party", run):
        D = [((t - s0) / 1000, g, u, a) for t, g, u, a in q("select t,guid,target,amount from damage_done where run_id=? and instance_id=? and t<? order by t", run, inst, s0 + 330000)]
        S = [d for d in D if un.get(d[2]) == "Spirit of Hunger" and d[0] > 90]
        if not S:
            yield {"key": "?", "missing": 1}
            continue
        h, spirits = S[0][0], {S[0][2]}
        end = max(d[0] for d in S if d[2] in spirits)
        life = {}
        for t, g, u, a in D:
            life[u] = (life.get(u, (t, 0))[0], t)
        own = sorted(v[1] for v in life.values() if h - 25 <= v[0] <= h + 12)
        tot = lambda a, b, f=lambda d: True: sum(d[3] for d in D if h + a <= d[0] < h + b and f(d)) / 1e6
        cast = collections.defaultdict(list)
        for t, g, p in q("select t,guid,payload from event where run_id=? and instance_id=? and type in('cast_verified','cast_unverified') and t between ? and ?", run, inst, s0, s0 + 330000):
            d = json.loads(p); s = CD.get(d.get("spell") or d.get("spell_id"))
            if s: cast[s].append((t - s0) / 1000 - h)
        near = {s: min((x for x in v if -40 <= x <= 60), key=abs, default=None) for s, v in cast.items()}
        eff = {d[2] for d in D if un.get(d[2]) == "Starvation Effigy"}
        dealt = tot(0, 60)
        yield {"key": nm[D[0][1]][-2:], "h0": h, "spirit_life": end - h, "pack80": own[int(len(own) * .8)] - h if own else 0, "pack": own[-1] - h if own else 0,
               "peak10": max(tot(a, a + 10) / 10 for a in range(-10, 30)), "d0_30": tot(0, 30) / 30, "d0_60": dealt / 60,
               "on_spirit": tot(0, 60, lambda d: d[2] in spirits) / dealt, "on_effigy": tot(0, 60, lambda d: d[2] in eff) / dealt,
               "row": [tot(a, a + 10) / 10 for a in range(-20, 80, 10)], "cd": near, "end": end, "done": h + own[-1] if own else 0}

sets = {}
for a in sys.argv[1:]:
    label, rest = a.split("=", 1); db, run = rest.rsplit(":", 1)
    sets[label] = list(keys(db, int(run)))
M = ["h0", "spirit_life", "pack80", "pack", "peak10", "d0_30", "d0_60", "on_spirit", "on_effigy"]
for label, ks in sets.items():
    print(f"== {label}")
    for k in ks:
        if "missing" in k: print("  a key without a Spirit"); continue
        print(f"  {k['key']} " + " ".join(f"{m} {k[m]:.2f}" if k[m] < 20 else f"{m} {k[m]:.0f}" for m in M))
        print("     row -20.. " + " ".join(f"{x:.1f}" for x in k["row"]) + " | " + " ".join(f"{s} {v:+.0f}" if v is not None else f"{s} none" for s, v in sorted(k["cd"].items())))
    ok = [k for k in ks if "missing" not in k]
    print("  mean  " + " ".join(f"{m} {st.mean(k[m] for k in ok):.2f}" for m in M))
    print("  mean row " + " ".join(f"{st.mean(k['row'][i] for k in ok):.2f}" for i in range(10)))
    for s in sorted(set(CD.values())):
        v = [k["cd"].get(s) for k in ok]; w = [x for x in v if x is not None]
        if w: print(f"  {s}: within -4..+6 s of h0 in {sum(-4 <= x <= 6 for x in w)} of {len(ok)}, median {st.median(w):+.0f}, not cast {len(ok) - len(w)}")
labels = list(sets)
for a, b in itertools.combinations(labels, 2):
    A, B = ([k for k in sets[x] if "missing" not in k] for x in (a, b))
    print(f"== {b} minus {a}: difference of the means, the share of random splits with one as large")
    for m in M[1:]:
        x, y = [k[m] for k in A], [k[m] for k in B]; z = x + y; d = st.mean(y) - st.mean(x); n = t = 0
        for idx in itertools.combinations(range(len(z)), len(x)):
            s = sum(z[i] for i in idx); t += 1; n += abs((sum(z) - s) / len(y) - s / len(x)) >= abs(d) - 1e-9
        print(f"  {m:12} {d:+.2f}  p {n / t:.3f}")
