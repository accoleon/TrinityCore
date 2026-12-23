"""Hold logged kills of the reference's group against each other with the accept reader's rows.
usage: pair.py MPLUS_COMPARE KILLS.json  -> the reference and the stored second kill both ways, then every other kill, then wrong sizes."""
import importlib.machinery, importlib.util, json, sys, itertools, random
from collections import Counter
l = importlib.machinery.SourceFileLoader("mc", sys.argv[1]); mc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); l.exec_module(mc)
wc = mc.WclCache(mc.runtime_root() / "cache" / "warcraftlogs"); ref = mc.resolve_ref("26968381", wc); spells = mc.Spells(ref.master()[1])
kills = [{b["id"]: {**b, "label": k["label"], "casters": {n: set(v) for n, v in b["casters"].items()}} for b in k["bosses"]} for k in json.load(open(sys.argv[2]))["kills"]]
R = next(k for k in kills if ref.label == next(iter(k.values()))["label"]); others = [k for k in kills if k is not R]
S = next(k for k in others if "VqtQ1w4mBkYLD68A" in next(iter(k.values()))["label"])
def rows(a, bs, scale=1.0, size=1.0):
    """{(boss, ability, row): (ratio, verdict)} of the kills `bs` (one set) held against the kill `a`."""
    out = {}
    for enc, b in a.items():
        pulls = [mc.as_pull(x[enc]) for x in bs if enc in x]
        for p in pulls: p["damage"] = {n: {s: [v * size for v in ev] for s, ev in d.items()} for n, d in p["damage"].items()}
        every = [k[enc] for k in kills if enc in k]
        r = mc.ratio(mc.med([p["length"] * 1.1 ** (b["level"] - p["level"]) for p in pulls]), b["duration"])
        out[b["name"], "kill time", ""] = (r, mc.band(r))
        for n in {n for k in [b] + [x[enc] for x in bs if enc in x] for n in k["casts"]}:
            for m, v in mc.row_values([b], n, pulls, b["specs"], spells, "casts").items(): out[b["name"], n, m] = v
        for n in {n for k in [b] + [x[enc] for x in bs if enc in x] for n in k["damage"]}:
            for m, v in mc.row_values([b], n, pulls, b["specs"], spells, "damage", mc.hits_named_members(every, n, len(b["specs"]))).items(): out[b["name"], n, m] = v
    return out
lab = lambda k: next(iter(k.values()))["label"]
x, y = rows(R, [S]), rows(S, [R])
print(f"A = {lab(R)}, B = {lab(S)}; ratio of B held against A, of A held against B; one kill each\n")
print(f"{'boss':22} {'ability':26} {'row':22} {'B/A':>6} {'':5} {'A/B':>6}")
n = Counter()
for k in sorted(set(x) | set(y)):
    f = lambda c: f"{c[0]:6.2f} {'ok' if c[1] == 'pass' else 'FAIL' if c[1] == 'fail' else 'n/m':5}" if c and c[0] is not None and c[0] != mc.math.inf else f"{'-':>6} {c[1] if c else '':5}"
    both = all(c and c[1] == "pass" for c in (x.get(k), y.get(k))); n[both] += 1
    print(f"{k[0][:22]:22} {k[1][:26]:26} {k[2]:22} {f(x.get(k))} {f(y.get(k))} {'' if both else 'cannot be judged by one kill'}")
print(f"\npass both ways {n[True]}, not {n[False]}\n")
sets = [others[i:i + 4] for i in range(0, 12, 4)] + [others[i::3] for i in range(3)]
for size in (1.0, 1.5, 0.6):
    c = Counter(v for s in sets for (b, a, m), (r, v) in rows(R, s, size=size).items() if "Mage" in m or "-" in m or m == mc.PARTY)
    print(f"damage rows of sets of four kills against A, every hit x{size}: pass {c['pass']}, fail {c['fail']}")
print("\nrow, the share of single kills and of sets of four that pass against A (rows under 0.9 in either)")
one, four = Counter(), Counter(); tot1, tot4 = Counter(), Counter()
quads = mc.kill_sets(others, 4, 120)
for g, c, t in (([[k] for k in others], one, tot1), (quads, four, tot4)):
    for s in g:
        for k, (r, v) in rows(R, s).items():
            if v != "not measured": t[k] += 1; c[k] += v == "pass"
for k in sorted(tot4):
    a, b = one[k] / max(tot1[k], 1), four[k] / tot4[k]
    if min(a, b) < .9: print(f"{k[0][:22]:22} {k[1][:26]:26} {k[2]:22} {a:5.2f} {b:5.2f}")
