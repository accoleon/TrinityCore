#!/usr/bin/env python3
"""table.py DB RUN LABEL: one row a party (finished, bosses, forces, deaths, wipes and where) and, per level and stretch, wipes and deaths by killing blow.
Window of a party: rounds.py's (15 s after its third wipe, the key's completion or 2500 s, the first of them). A stretch is a boss encounter or the trash before the next boss not yet dead."""
import sys, json, sqlite3, collections as C, statistics as st
db, R, label = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot"))
MEM = ("Viad", "Kuko", "Tufl", "Tret", "Saed"); BOSS = ["The Hoardmonger", "Sentinel of Winter", "Nalorakk"]; SHORT = dict(zip(BOSS, ("Hoardmonger", "Sentinel", "Nalorakk")))
K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running" and g in n: K.setdefault(n[g][-2:], (t, d["level"], d["instance_id"]))
P = []; agg = C.defaultdict(C.Counter); wagg = C.Counter()
for s, (t0, lv, ins) in sorted(K.items()):
    mem = [g for g, x in n.items() if x[-2:] == s and x[:4] in MEM]; q = ",".join(map(str, mem))
    E = [((t - t0) / 1000, g, f, ty, json.loads(p)) for t, g, f, ty, p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t>=? and (feature in ('death','wipe') or (feature='run' and type in ('keystone_complete','keystone_forces')) or (feature='damage' and type='taken' and payload like '%\"killed\":true%')) order by t,id", (R, t0))]
    last = (c.execute(f"select max(t) from event where run_id=? and guid in ({q})", (R,)).fetchone()[0] - t0) / 1000
    wipes = []
    for t, g, f, ty, d in E:
        if f == "wipe" and d.get("result") == "detected" and (not wipes or t - wipes[-1] > 5): wipes.append(t)
    comp = next(((t, d) for t, g, f, ty, d in E if ty == "keystone_complete"), None)
    end = min(v for v in (comp[0] if comp else None, wipes[2] + 15 if len(wipes) > 2 else None, 2500, last) if v is not None)
    enc = []
    for i, nm, a, b, res in c.execute("select id,name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, ins, t0)):
        a = (a - t0) / 1000
        if a > end or nm not in BOSS: continue
        h = c.execute("select max_health,health_end from encounter_target where encounter=? and name=? order by max_health desc", (i, nm)).fetchone()
        enc.append((nm, a, (b - t0) / 1000 if b else end, res, 100 * h[1] / h[0] if h and h[0] else None))
    def stretch(t):
        for nm, a, b, res, h in enc:
            if a <= t <= b + 5: return SHORT[nm]
        for nm in BOSS:
            if not any(e[0] == nm and e[3] == "kill" and e[2] <= t for e in enc): return "trash before " + SHORT[nm]
        return "after Nalorakk"
    deaths = [(t, g, d) for t, g, f, ty, d in E if f == "death" and ty == "died" and t <= end]
    for t, g, d in deaths:
        hit = next((x for tt, gg, f, ty, x in reversed(E) if f == "damage" and gg == g and t - 3 <= tt <= t + 1), None)
        key = (hit.get("source") or "?", hit.get("spell")) if hit else (d.get("killer_name") or d.get("cause") or "?", -1)
        agg[lv, stretch(t)][key] += 1
    where = []
    for w in [w for w in wipes if w <= end]:
        place = stretch(w); wagg[lv, place] += 1
        k = C.Counter((d.get("killer_name") or "?") for t, g, d in deaths if w - 20 <= t <= w + 10)
        where.append("%.0f %s%s" % (w, place, " (%s)" % k.most_common(1)[0][0] if k and "trash" in place else ""))
    by = lambda nm: [e for e in enc if e[0] == nm]
    H, S, N = by(BOSS[0]), by(BOSS[1]), by(BOSS[2])
    killed = lambda L: next((i + 1 for i, e in enumerate(L) if e[3] == "kill"), 0)
    F = [d["forces"] for t, g, f, ty, d in E if ty == "keystone_forces" and t <= end and "forces" in d]
    P.append(dict(s=s, lv=lv, end=end, timed=bool(comp and comp[1].get("in_time", comp[1].get("timed", True))), comp=comp and comp[0], H=H, S=S, N=N, forces=max(F) if F else 0, deaths=len(deaths), wipes=len(where), where=where,
                  hp=H[0][1] if H else None, hk=killed(H), sk=killed(S), nl=min((e[4] for e in N if e[4] is not None), default=None), nk=killed(N)))
def between(p, a, b):
    x = next((e[2] for e in p[a] if e[3] == "kill"), None)
    return p[b][0][1] - x if x is not None and p[b] else None
def killtime(p, a):
    return next((e[2] - e[1] for e in p[a] if e[3] == "kill"), None)
print(f"== {label}: seconds per party")
print("party | Hoardmonger kill time | its death to first Sentinel pull | Sentinel kill time | its death to first Nalorakk pull")
for p in P:
    print(p["s"], "|", " | ".join("%.0f" % v if v is not None else "-" for v in (killtime(p, "H"), between(p, "H", "S"), killtime(p, "S"), between(p, "S", "N"))))
for lv in (20, 24):
    Q = [p for p in P if p["lv"] == lv]
    for nm, f in (("Hoardmonger kill time", lambda p: killtime(p, "H")), ("Hoardmonger death to Sentinel pull", lambda p: between(p, "H", "S")), ("Sentinel kill time", lambda p: killtime(p, "S")), ("Sentinel death to Nalorakk pull", lambda p: between(p, "S", "N"))):
        v = [f(p) for p in Q if f(p) is not None]
        print(f"== {label} +{lv} {nm}: " + ("%g (%g-%g) n=%d" % (round(st.median(v)), round(min(v)), round(max(v)), len(v)) if v else "-"))
print(f"== {label}: per party")
print("party | level | end s | finished in time | Hoardmonger pulled s / killed on pull | Sentinel pulls / killed on pull (s) | Nalorakk pulls / least health left % | forces | deaths | wipes | wipes at, where (killer of most)")
for p in P:
    print(p["s"], "|", "+%d" % p["lv"], "| %.0f |" % p["end"], "yes" if p["timed"] else "no", "|", "%.0f / %s" % (p["hp"], p["hk"] or "-") if p["H"] else "- / -", "|",
          "%d / %s" % (len(p["S"]), "%d (%.0f)" % (p["sk"], p["S"][p["sk"] - 1][2]) if p["sk"] else "-"), "|",
          "%d / %s" % (len(p["N"]), "killed" if p["nk"] else "%.0f" % p["nl"] if p["nl"] is not None else "-"), "|", p["forces"], "|", p["deaths"], "|", p["wipes"], "|", "; ".join(p["where"]))
med = lambda v: "%g (%g-%g) n=%d" % (round(st.median(v)), round(min(v)), round(max(v)), len(v)) if v else "-"
for lv in (20, 24):
    Q = [p for p in P if p["lv"] == lv]
    print(f"== {label} +{lv} ({len(Q)} parties): finished in time {sum(p['timed'] for p in Q)}")
    print(" Hoardmonger pulled: parties", sum(bool(p["H"]) for p in Q), "killed", sum(bool(p["hk"]) for p in Q), "pulls", sum(len(p["H"]) for p in Q), "; pulled s", med([p["hp"] for p in Q if p["H"]]))
    print(" Sentinel pulled", sum(bool(p["S"]) for p in Q), "killed", sum(bool(p["sk"]) for p in Q), "on pull", [p["sk"] for p in Q if p["sk"]], "pulls", sum(len(p["S"]) for p in Q))
    print(" Nalorakk pulled", sum(bool(p["N"]) for p in Q), "killed", sum(bool(p["nk"]) for p in Q), "pulls", sum(len(p["N"]) for p in Q), "health left %", ["%s %.0f" % (p["s"], p["nl"]) for p in Q if p["nl"] is not None and not p["nk"]])
    for k in ("forces", "deaths", "wipes"): print(" %s" % k, med([p[k] for p in Q]), "total", sum(p[k] for p in Q))
for lv in (20, 24):
    print(f"== {label} +{lv}: per stretch, wipes and deaths by killing blow")
    for (l, place), k in sorted(agg.items()):
        if l != lv: continue
        print(" %s: wipes %d, deaths %d" % (place, wagg[l, place], sum(k.values())))
        for (src, sp), v in k.most_common(): print("   %3d  %s %s" % (v, src, sp))
