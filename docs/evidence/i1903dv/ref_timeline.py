#!/usr/bin/env python3
"""Sentinel of Winter (DungeonEncounter 3208) per stored reference run: ability timing, hits and per-hit size.
usage: ref_timeline.py EVENTS_DIR   (the `wcl-ref events 12825 --ref CODE#FIGHT --ability ... --json` files)
Run from the repo root. Times are seconds from the boss pull (docs/reference/mplus/den-of-nalorakk/*.json)."""
import glob, json, statistics as st, sys, collections
def mult(l): return 1.07 ** max(min(l, 10) - 1, 0) * 1.10 ** max(l - 10, 0)
N = {1235548: "Torment", 1235623: "Squall", 1235783: "Frostspike", 1235656: "Tempest", 1235829: "Shroud", 1234314: "Snowdrift", 1263590: "Rimeshatter", 1236289: "Wrath", 1297749: "Outside"}
rows = []
for f in glob.glob("docs/reference/mplus/den-of-nalorakk/*.json"):
    d = json.load(open(f)); w = d["wcl"]
    try: k = json.load(open("%s/%s_%s.json" % (sys.argv[1], w["report"], w["fight"])))["kills"][0]
    except FileNotFoundError: continue
    p = [p for p in d["pulls"] if p.get("wow_encounter_id") == 3208]
    ev = k["events"]
    if p: t0, t1 = p[0]["fight_start_s"], p[0]["fight_end_s"]; how = "pull"
    else: t0 = next(e["t_s"] for e in ev if e["ability"] == 1235548) - 7; t1 = max(e["t_s"] for e in ev if e["ability"] != 1309786); how = "torment-7"
    rows.append((d["mythic_level"], t0, t1, ev, how, w["report"]))
rows.sort(key=lambda r: r[0])
hits = collections.defaultdict(list)
for lvl, t0, t1, ev, how, rep in rows:
    print("\n+%d %s length %.1f s (t0 = %s)" % (lvl, rep, t1 - t0, how))
    for a in (1235548, 1235623, 1235783, 1235656):
        print("  %-10s begin %s" % (N[a], [round(e["t_s"] - t0, 1) for e in ev if e["ability"] == a and e["type"] == "begincast"]), "done", [round(e["t_s"] - t0, 1) for e in ev if e["ability"] == a and e["type"] == "cast"])
    print("  Shroud     ", " ".join("%.1f%s:%s" % (e["t_s"] - t0, {"begincast": "b", "cast": "c", "interrupt": "i"}[e["type"]], e["source"].split("#")[-1][-2:]) for e in ev if e["ability"] == 1235829 and e["type"] in ("begincast", "cast", "interrupt")))
    for a in (1234314, 1263590, 1263597):
        print("  %d " % a, collections.Counter(e["type"] for e in ev if e["ability"] == a), " ".join("%.1f:%s>%s" % (e["t_s"] - t0, e["type"][:5], e["target"][:12]) for e in ev if e["ability"] == a and e["type"] in ("cast", "damage"))[:520])
    for a in (1236289, 1297749, 1235841):
        open_, out = {}, []
        for e in ev:
            if e["ability"] != a: continue
            if e["type"] == "applydebuff": open_[e["target"]] = e["t_s"]
            if e["type"] == "removedebuff" and e["target"] in open_: s = open_.pop(e["target"]); out.append("%.1f+%.1f:%s" % (s - t0, e["t_s"] - s, e["target"][:14]))
        print("  %d auras %d:" % (a, len(out)), " ".join(out)[:700])
    for a in (1235549, 1235635, 1235641, 1235795, 1235829, 1235658, 1297749, 1236289, 1263590, 1263597):
        v = [e["unmitigatedAmount"] for e in ev if e["ability"] == a and e["type"] == "damage" and e.get("unmitigatedAmount")]
        n = sum(1 for e in ev if e["ability"] == a and e["type"] == "damage")
        if v: hits[a].append((lvl, n, st.median(v), st.median(v) / mult(lvl)))
print("\nunmitigated per hit: level hits median median/level multiplier")
for a, r in hits.items(): print(a, " ".join("+%d n%d %dk %.1fk |" % (l, n, m / 1e3, b / 1e3) for l, n, m, b in r))
