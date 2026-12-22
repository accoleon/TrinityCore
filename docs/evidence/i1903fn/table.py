"""table.py: begun / interrupted / other control / caster died / unexplained / finished, what a finished cast took, by creatures alive and by
Earthwhisper Tenders alive, a caster and minute; ours (+24) against the stored runs (casts.py's pickles)."""
import collections, pickle, statistics as st
BOLT, BREEZE, TENDER = 1241214, 1297696, 241814
O, OS = pickle.load(open("/tmp/fn/ours.pkl", "rb")); R, RS = pickle.load(open("/tmp/fn/ref.pkl", "rb"))
for o in O: o["name"] = {BOLT: "Earth Bolt", BREEZE: "Healing Breeze"}.get(o["spell"], str(o["spell"]))
NAMES = {(r["entry"], r["spell"]): (r["npc"], r["name"]) for r in R}
bk = lambda n: "15+" if n >= 15 else "11-14" if n >= 11 else "7-10" if n >= 7 else "4-6" if n >= 4 else "1-3"
HOW = ("interrupted", "cc", "died", "stopped", "completed")
def row(label, rows, mins=None):
    c = collections.Counter(o["how"] for o in rows); n = len(rows)
    if not n: return
    d = [o["dmg"] for o in rows if o["how"] == "completed"]; f = c["completed"]
    known = n - c["died"]
    print(f"{label:46s} {n:5d} | " + " ".join(f"{c[h]:5d}" for h in HOW) + f" | finished of those whose caster lived {100 * f / max(1, known):4.0f}% | {sum(d) / max(1, len(d)) / 1e3:5.0f}k"
          + (f" | a caster-minute: begun {n / mins:4.1f} interrupted {c['interrupted'] / mins:4.2f} control {c['cc'] / mins:4.2f} finished {f / mins:4.2f}" if mins else ""))
H = f"{'':46s} begun | inter  cntrl  died  ?    fin. | | mean damage of a finished one"
SIDES = (("ours +24", O, OS), ("+24 reference", [r for r in R if r["party"] == "26582959"], {k[1:]: v for k, v in RS.items() if k[0] == "26582959"}),
         ("five of +21..+25", R, None))
OSUM = collections.Counter()
for k, v in RS.items(): OSUM[k[1:]] += v
print("== every cast bar of ours and, for the references, every cast ever stopped or never stopped\n" + H)
for lab, rows, _ in SIDES:
    print("--", lab); g = collections.defaultdict(list)
    for o in rows: g[o["entry"], o["spell"]].append(o)
    for k, v in sorted(g.items(), key=lambda x: -len(x[1])):
        if len(v) >= 5: row(f"{k[0]} {k[1]} " + " / ".join(NAMES.get(k, ("", "")))[:30], v)
for spells, nm in (((BOLT,), "Earth Bolt"), ((BREEZE,), "Healing Breeze")):
    for dim, key in (("creatures alive", lambda o: bk(o["alive"])), ("Tenders alive", lambda o: min(o["casters"], 4))):
        print(f"== {nm} by {dim}\n" + H)
        for lab, rows, secs in SIDES:
            secs = OSUM if secs is None else secs; m = collections.Counter()
            for (n, t), s in secs.items(): m[bk(n) if dim[0] == "c" else min(t, 4)] += s * t / 60
            g = collections.defaultdict(list)
            for o in rows:
                if o["entry"] == TENDER and o["spell"] in spells: g[key(o)].append(o)
            for k in sorted(g, key=str): row(f"{lab} {k}", g[k], max(m[k], .01))
print("== seconds of combat by Tenders alive"); 
for lab, _, secs in SIDES:
    m = collections.Counter()
    for (n, t), s in (OSUM if secs is None else secs).items(): m[min(t, 4)] += s
    print(lab, dict(sorted(m.items())), " with 7+ creatures", dict(sorted(sum((collections.Counter({min(t, 4): s}) for (n, t), s in (OSUM if secs is None else secs).items() if n >= 7), collections.Counter()).items())))
print("== seconds from a Tender's stopped cast to its next one, by how it was stopped: n, quartiles")
for lab, rows in (("ours", O), ("five references", R)):
    g = collections.defaultdict(list); u = collections.defaultdict(list); f = 1e3 if lab == "ours" else 1
    for o in rows:
        if o["entry"] == TENDER: g[o["party"], o.get("cguid") or tuple(o.get("unit", ()))].append(o)
    for v in g.values():
        v.sort(key=lambda o: o["t"])
        for a, b in zip(v, v[1:]):
            if a.get("end"): x = (b["t"] - a["end"]) / f; u[a["how"], a.get("with_") if a["how"] == "cc" else ""].append(x)
    for k, x in sorted(u.items(), key=lambda z: -len(z[1])):
        if len(x) >= 4: q = st.quantiles(x, n=4); print(f"  {lab:16s} {str(k):28s} {len(x):5d}  {q[0]:.1f} {q[1]:.1f} {q[2]:.1f}")
