"""ref_tombs.py REFS.json: every Glacial Tomb of the seven +24 logs (fetch_tombs.py): how long it held, whether the tomb creature died or the root ended otherwise, seconds from the end to
Pulverize's landing, damage on it with its dealers and the first hit; the hits of Pulverize. Then medians per class and over all."""
import json, sys, collections as C, statistics as st
R = json.load(open(sys.argv[1])); A = []; hits = 0; land = 0
for d in R:
    P = {int(k): v for k, v in d["players"].items()}; own = {int(k): v for k, v in d["own"].items()}; E = d["ev"]; s = lambda e: (e["timestamp"] - d["t0"]) / 1000
    lands = [s(e) for e in E["cast"] if e["type"] == "cast" and e["abilityGameID"] == 1240280]; hits += len(E["hit"]); land += len(lands)
    dead = [(s(e), e.get("targetInstance", 1)) for e in E["dead"]]; print(f"\n{d['code']} {'/'.join(P.values())}: Pulverize landed {len(lands)}, hits {[(round(s(e), 1), P[e['targetID']]) for e in E['hit']]}")
    dm = C.defaultdict(list)
    for e in E["dmg"]: dm[e.get("targetInstance", 1)].append((s(e), P.get(own.get(e["sourceID"], e["sourceID"]), "?"), e.get("amount", 0) + e.get("absorbed", 0)))
    open_ = {}; rows = []
    for e in E["tomb"]:
        if e["type"] == "applydebuff": open_[e["targetID"]] = s(e)
        elif e["type"] == "removedebuff" and e["targetID"] in open_: rows.append((open_.pop(e["targetID"]), s(e), P[e["targetID"]]))
    used = set()
    for a, b, m in sorted(rows):
        k = next((i for t, i in dead if abs(t - b) < 0.25 and i not in used), None); used.add(k) if k else None
        nxt = next((x for x in lands if x > a and x - a < 12), None)
        x = [y for y in dm.get(k, []) if a - 0.5 <= y[0] <= b + 0.5] if k else []; by = C.Counter()
        for t, w, v in x: by[w] += v
        A.append((m, b - a, bool(k), nxt - b if nxt else None, sum(by.values()), len(by), (x[0][0] - a) if x else None))
        print(f"  {a:7.1f} {m:11} held {b - a:4.1f} {'broken' if k else 'ended '} Pulverize {nxt - b if nxt else -9:5.1f} s after  damage {sum(by.values()) / 1e6:5.2f}M by {dict((w, round(v / 1e6, 2)) for w, v in by.most_common())} first hit {x[0][0] - a if x else -1:.1f}")
md = lambda v: round(st.median(v), 2) if v else None; q = lambda v, p: round(sorted(v)[int(p * (len(v) - 1))], 1)
print("\nall", len(A), "held median", md([a[1] for a in A]), "p90", q([a[1] for a in A], .9), "broken", sum(a[2] for a in A), md([a[1] for a in A if a[2]]), "| ended otherwise", md([a[1] for a in A if not a[2]]), "| Pulverize landed", land, "hits", hits)
print("still held at the landing", sum(a[3] is not None and a[3] < 0 for a in A), "free less than 1.5 s", sum(a[3] is not None and 0 <= a[3] < 1.5 for a in A), "| damage on a broken tomb median", md([a[4] for a in A if a[2]]), "dealers", md([a[5] for a in A if a[2]]), "first hit", md([a[6] for a in A if a[6] is not None]))
for m in sorted({a[0] for a in A}): print(m, len([1 for a in A if a[0] == m]), "held", md([a[1] for a in A if a[0] == m]), "broken share", round(sum(a[2] for a in A if a[0] == m) / len([1 for a in A if a[0] == m]), 2))
