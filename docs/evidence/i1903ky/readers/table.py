#!/usr/bin/env python3
"""table.py DB RUN: party run 12's tables for the meta group (docs/evidence/i1903jx/party-run-12/readers/table.py, run12-stretch.py).
A party's window: its key start to the first of the key's completion, 15 s after its third wipe, or 2500 s. A stretch is a boss
encounter or the trash before the next boss not yet dead. In-combat seconds: party damage rows merged where <= 5 s apart."""
import sys, json, sqlite3, collections as C, statistics as st
db, R = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot"))
MEM = {"Viad": "Brewmaster", "Kuko": "Restoration", "Tufl": "Feral", "Tret": "ArmsW", "Saed": "Outlaw", "Kedr": "Blood", "Brae": "Holy", "Gelv": "Arms", "Goug": "Elemental", "Teth": "Subtlety"}
BOSS = ["The Hoardmonger", "Sentinel of Winter", "Nalorakk"]; SHORT = dict(zip(BOSS, ("Hoardmonger", "Sentinel", "Nalorakk")))
STRETCH = ["start to Hoardmonger pull", "The Hoardmonger", "to Sentinel pull", "Sentinel of Winter", "to Nalorakk pull", "Nalorakk"]
REF = [237.3, 253.8, 485.4, 256.1, 346.4, 242.9]
K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running" and g in n and n[g][:4] in MEM: K.setdefault(n[g][-2:], (t, d["level"], d["instance_id"]))
med = lambda v: "%.0f (%.0f-%.0f) n=%d" % (st.median(v), min(v), max(v), len(v)) if v else "-"
P = []
for s, (t0, lv, ins) in sorted(K.items()):
    mem = {g: MEM[x[:4]] for g, x in n.items() if x[-2:] == s and x[:4] in MEM}; q = ",".join(map(str, mem))
    E = [((t - t0) / 1000, g, f, ty, json.loads(p)) for t, g, f, ty, p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t>=? and (feature in ('death','wipe','damage','heal') or (feature='run' and type in ('keystone_complete','keystone_forces')) or (feature='rotation' and type='cast_verified')) order by t,id", (R, t0))]
    wipes = []
    for t, g, f, ty, d in E:
        if f == "wipe" and d.get("result") == "detected" and (not wipes or t - wipes[-1] > 5): wipes.append(t)
    comp = next(((t, d) for t, g, f, ty, d in E if ty == "keystone_complete"), None)
    last = (c.execute(f"select max(t) from event where run_id=? and guid in ({q})", (R,)).fetchone()[0] - t0) / 1000
    end = min(v for v in (comp[0] if comp else None, wipes[2] + 15 if len(wipes) > 2 else None, 2500, last) if v is not None)
    E = [e for e in E if e[0] <= end or e[3] == "keystone_complete"]
    enc = []
    for i, nm, a, b, res in c.execute("select id,name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, ins, t0)):
        a = (a - t0) / 1000
        if a > end or nm not in BOSS: continue
        h = c.execute("select max_health,health_end from encounter_target where encounter=? and name=? order by max_health desc", (i, nm)).fetchone()
        enc.append((nm, a, (b - t0) / 1000 if b else end, res, 100 * h[1] / h[0] if h and h[0] else None, i))
    def stretch(t):
        for nm, a, b, res, h, i in enc:
            if a <= t <= b + 5: return STRETCH[2 * BOSS.index(nm) + 1]
        for k, nm in enumerate(BOSS):
            if not any(e[0] == nm and e[3] == "kill" and e[2] <= t for e in enc): return STRETCH[2 * k]
        return "after Nalorakk"
    deaths = [(t, g, d) for t, g, f, ty, d in E if f == "death" and ty == "died"]
    dk = C.Counter(); dk_list = []
    for t, g, d in deaths:
        hit = next((x for tt, gg, f, ty, x in reversed(E) if f == "damage" and ty == "taken" and gg == g and t - 3 <= tt <= t + 1), None)
        spell = (hit.get("source") or "?", hit.get("spell")) if hit else (d.get("killer_name") or d.get("cause") or "?", -1)
        dk[stretch(t), spell] += 1; dk_list.append((t, mem[g], stretch(t), spell))
    wp = C.Counter(stretch(w) for w in wipes if w <= end)
    first = {nm: [e for e in enc if e[0] == nm] for nm in BOSS}
    kill = {nm: next((e for e in first[nm] if e[3] == "kill"), None) for nm in BOSS}
    marks = [0] + [x for nm in BOSS for x in ((kill[nm][1], kill[nm][2]) if kill[nm] else (None, None))]
    dmg = [(t, g, d["amount"]) for t, g, f, ty, d in E if f == "damage" and ty == "done" and d.get("target_entry")]
    heal = [(t, g, d.get("effective", 0) + 0) for t, g, f, ty, d in E if f == "heal" and ty == "done"]
    spans = []
    for t, g, a in dmg:
        if spans and t - spans[-1][1] <= 5: spans[-1][1] = t
        else: spans.append([t, t])
    incomb = lambda a, b: sum(max(0, min(y + 1, b) - max(x, a)) for x, y in spans)
    sec = {}
    for i in range(6):
        a, b = marks[i], marks[i + 1]
        if a is None or b is None: continue
        sec[i] = (b - a, sum(v for t, g, v in dmg if a <= t < b), incomb(a, b))
    ic = incomb(0, end) or 1
    F = [d["forces"] for t, g, f, ty, d in E if ty == "keystone_forces" and "forces" in d]
    P.append(dict(s=s, lv=lv, end=end, comp=comp, enc=enc, first=first, kill=kill, forces=max(F) if F else 0, deaths=len(deaths), wipes=len([w for w in wipes if w <= end]),
                  where=["%.0f %s" % (w, stretch(w)) for w in wipes if w <= end], dk=dk, dk_list=dk_list, wp=wp, sec=sec, ic=ic,
                  dps={r: sum(v for t, g, v in dmg if mem[g] == r) / ic for r in mem.values()},
                  hps={r: sum(v for t, g, v in heal if mem[g] == r) / ic for r in mem.values()}, mana=[(t, d.get("power_before", 0)) for t, g, f, ty, d in E if ty == "cast_verified" and mem[g] == "Holy"], enc_ms=enc))
print("== per party")
print("party | level | end s | completed (elapsed s) / in time | Hoardmonger pulled s / kill time s / pulls | Sentinel pulled / kill time / pulls | Nalorakk pulled / kill time / pulls / least health % | forces | deaths | wipes | wipes at")
for p in P:
    def boss(nm, hp=False):
        f, k = p["first"][nm], p["kill"][nm]
        if not f: return "-"
        out = "%.0f / %s / %d" % (f[0][1], "%.0f" % (k[2] - k[1]) if k else "-", len(f))
        if hp and not k: out += " / %.0f" % min((e[4] for e in f if e[4] is not None), default=100)
        return out
    comp = p["comp"]
    print(p["s"], "|", "+%d" % p["lv"], "| %.0f |" % p["end"], "%.0f %s" % (comp[1].get("elapsed_ms", 0) / 1000, "in time" if comp[1].get("in_time") else "over") if comp else "no", "|",
          boss(BOSS[0]), "|", boss(BOSS[1]), "|", boss(BOSS[2], True), "|", p["forces"], "|", p["deaths"], "|", p["wipes"], "|", "; ".join(p["where"]))
GROUP = {"p": "Brewmaster group, new route", "q": "Brewmaster group, new route", "o": "old route", "n": "Blood group, new route", "r": "Blood group, new route"}
for lv, lead in sorted({(p["lv"], p["s"][0]) for p in P}):
    Q = [p for p in P if p["lv"] == lv and p["s"][0] == lead]
    if not Q: continue
    print("\n== +%d, %s, %d parties: completed %d, in time %d" % (lv, GROUP[lead], len(Q), sum(bool(p["comp"]) for p in Q), sum(bool(p["comp"] and p["comp"][1].get("in_time")) for p in Q)))
    for nm in BOSS:
        print("%s: pulled %d, killed %d, pulls %d, pulled s %s, kill time s %s" % (nm, sum(bool(p["first"][nm]) for p in Q), sum(bool(p["kill"][nm]) for p in Q), sum(len(p["first"][nm]) for p in Q),
              med([p["first"][nm][0][1] for p in Q if p["first"][nm]]), med([p["kill"][nm][2] - p["kill"][nm][1] for p in Q if p["kill"][nm]])))
    for k in ("forces", "deaths", "wipes"): print("%s %s total %d" % (k, med([p[k] for p in Q]), sum(p[k] for p in Q)))
    print("\nstretch | n finished it | reference s | seconds | in-combat s | out of combat s | party damage per in-combat s M | wipes | deaths")
    for i in range(6):
        v = [p["sec"][i] for p in Q if i in p["sec"]]
        nd = sum(v2 for p in Q for (s_, sp), v2 in p["dk"].items() if s_ == STRETCH[i])
        nw = sum(p["wp"][STRETCH[i]] for p in Q)
        m = lambda f: st.median(map(f, v))
        print("%s | %d | %.0f | %s | %d | %d" % (STRETCH[i], len(v), REF[i], "%.0f | %.0f | %.0f | %.2f" % (m(lambda x: x[0]), m(lambda x: x[2]), m(lambda x: x[0] - x[2]), m(lambda x: x[1] / max(1, x[2]) / 1e6)) if v else "- | - | - | -", nw, nd))
    print("\ndeaths by stretch and killing blow")
    for i in range(6):
        k = C.Counter()
        for p in Q:
            for (s_, sp), v2 in p["dk"].items():
                if s_ == STRETCH[i]: k[sp] += v2
        if k: print(STRETCH[i], sum(k.values()), "|", ", ".join("%s %s %d" % (a, b, v2) for (a, b), v2 in k.most_common(10)))
    print("\ndeaths by role:", C.Counter(r for p in Q for t, r, s_, sp in p["dk_list"]).most_common())
    print("damage per in-combat second k (window), median:", "; ".join("%s %.0f" % (r, st.median(p["dps"].get(r, 0) for p in Q) / 1e3) for r in MEM.values()), "; party %.0f" % (st.median(sum(p["dps"].values()) for p in Q) / 1e3))
    print("effective healing per in-combat second k, median:", "; ".join("%s %.1f" % (r, st.median(p["hps"].get(r, 0) for p in Q) / 1e3) for r in MEM.values()))
print("\n== Holy Paladin mana (k) before a cast, highest per 120 s of the key")
for p in P:
    b = C.defaultdict(list)
    for t, v in p["mana"]:
        if v > 1000: b[int(t // 120)].append(v)
    print(p["s"], [round(max(b[i]) / 1000) if b[i] else "-" for i in range(int(p["end"] // 120) + 1)])
