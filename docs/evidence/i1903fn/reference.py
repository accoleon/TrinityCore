"""reference.py: how the five stored runs of +21..+25 stop casts: seconds into the cast by Tenders alive, who, interrupts and controls a minute by member, casts
let through while interrupts were ready, overlapping casts, how many Tenders are ever alive together, the distance from the Tender to the interrupter."""
import collections, pickle, statistics as st, sys
sys.path[:0] = ["../i1903eu", "../i1903eh/readers"]
import ref_casts as RC
R, RS = pickle.load(open("/tmp/fn/ref.pkl", "rb")); INT = {r["spell"] for r in R if r["how"] == "interrupted"}
q = lambda x: [round(v, 2) for v in st.quantiles(x, n=4)] if len(x) > 3 else x
print("casts that were ever interrupted:", {r["name"]: r["spell"] for r in R if r["spell"] in INT})
for lab, f in (("one Tender", lambda r: r["entry"] == 241814 and r["casters"] == 1), ("two Tenders", lambda r: r["entry"] == 241814 and r["casters"] >= 2), ("every interruptible cast", lambda r: r["spell"] in INT)):
    x = [r["end"] - r["t"] for r in R if f(r) and r["how"] == "interrupted"]; print("seconds into the cast at the interrupt,", lab, len(x), "quartiles", q(x), "tenth, nintieth", round(st.quantiles(x, n=10)[0], 2), round(st.quantiles(x, n=10)[8], 2))
m = collections.Counter()
for (s, n, t), v in RS.items(): m[t] += v
print("seconds with that many Tenders alive, five runs", dict(sorted(m.items())))
c = RC.mc.WclCache(RC.mc.runtime_root() / "cache" / "warcraftlogs"); KICK = {116705: 15, 6552: 15, 1766: 15, 93985: 15, 106839: 15, 57994: 12, 47528: 15, 183752: 15, 96231: 15, 31935: 15}
let = []
for sel in ("26582959", "27596246", "27681167", "27700909", "22980036"):
    r = RC.mc.resolve_ref(sel, c); pl = r.players(); mine = [x for x in R if x["party"] == sel and x["spell"] in INT]; dur = (r.end_ms - r.start_ms) / 6e4
    fight = sum(v for (s, n, t), v in RS.items() if s == sel) / 60; I = collections.Counter((x["by"], x["how"]) for x in mine if x["how"] in ("interrupted", "cc"))
    print(sel, f"{fight:.0f} min of combat; a minute of combat: " + ", ".join(f"{pl[p]['spec']} {I[pl[p]['spec'], 'interrupted'] / fight:.2f} interrupts {I[pl[p]['spec'], 'cc'] / fight:.2f} controls" for p in pl))
    used = collections.defaultdict(list)
    for e in r.events("Casts", "Friendlies", check=False):
        if e["type"] == "cast" and e["abilityGameID"] in KICK and e.get("sourceID") in pl: used[e["sourceID"]].append((r.fs(e["timestamp"]), e["abilityGameID"]))
    for x in mine:
        if x["how"] == "completed":
            rd = [pl[p]["spec"] for p in used if not any(x["t"] - KICK[s] + 2 < t < x["end"] for t, s in used[p])]; ov = sum(y is not x and y["t"] < x["end"] and (y.get("end") or y["t"]) > x["t"] for y in mine); let.append((sel, round(x["t"]), x["name"], x["alive"], x["casters"], len(rd), ov, round(x["dmg"] / 1e3)))
    two = sum(sum(y is not x and x["t"] <= y["t"] < x["t"] + 2.5 for y in mine) > 0 for x in mine); print(f"   interruptible casts {len(mine)}, with another begun within its 2.5 s {two}; interrupts pressed {sum(map(len, used.values()))}, landed {sum(x['how'] == 'interrupted' for x in mine)}")
print("casts let through (run, s, cast, creatures, Tenders, interrupts ready, other casts open, k damage)"); [print("  ", *x) for x in let]
print("by interrupts ready", sorted(collections.Counter(x[5] for x in let).items()), "by cast", collections.Counter(x[2] for x in let))
g = collections.defaultdict(collections.Counter)
for x in R:
    if x["spell"] in INT: g[x["name"]][x["how"]] += 1
for k, v in g.items(): print(f"   {k:20s} begun {sum(v.values())} finished {v['completed']} = {100 * v['completed'] / sum(v.values()):.0f}%")
