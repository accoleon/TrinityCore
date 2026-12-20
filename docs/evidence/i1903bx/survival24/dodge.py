#!/usr/bin/env python3
"""Our tank's dodge: the dodge chance the player data shows before each creature melee swing (the previous swing row's
dodge_pct) against the swing's outcome, in the first gather's stand window, plus the miss and parry shares.
Reference: dodge/parry/miss share of creature melee swings on the tank in 28-60 s.
Usage: dodge.py DB RUN:SUFFIXES ..."""
import json, sqlite3, sys
from collections import Counter
import wcl
dt, _ = wcl.events("DamageTaken", "Friendlies", (wcl.FIGHT_START + 28000, wcl.FIGHT_START + 60000))
c = Counter(e.get("hitType") for e in dt if e["targetID"] == 1 and e["abilityGameID"] == 1 and e["sourceID"] != 1)
n = sum(c.values())
print(f"reference: {n} swings, dodge {c[7] / n:.2f}, parry {c[8] / n:.2f}, miss {c[0] / n:.2f}, landed {(c[1] + c[2]) / n:.2f}")
eb = [e for e in dt if e["targetID"] == 1 and e["abilityGameID"] == 1 and e["sourceID"] != 1]
print("  reference swings with Elusive Brawler 195630 in the tank's buffs:", sum("195630" in (e.get("buffs") or "").split(".") for e in eb), "of", len(eb),
      "; dodge share with it", round(sum(1 for e in eb if "195630" in (e.get("buffs") or "").split(".") and e.get("hitType") == 7) / max(1, sum("195630" in (e.get("buffs") or "").split(".") for e in eb)), 2),
      "without", round(sum(1 for e in eb if "195630" not in (e.get("buffs") or "").split(".") and e.get("hitType") == 7) / max(1, sum("195630" not in (e.get("buffs") or "").split(".") for e in eb)), 2))
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
tot = Counter(); exp = []; bins = Counter(); binn = Counter(); front = Counter()
for spec in sys.argv[2:]:
    run, sufs = spec.split(":")
    for suf in (sufs.split(",") if "," in sufs else sufs):
        tank = con.execute("select guid from bot where name=?", ("Viadok" + suf,)).fetchone()[0]
        st = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank)):
            d = json.loads(p)
            if d.get("chain") == 12 and d.get("result") == "stand":
                st = t; break
        if not st: continue
        prev = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? order by t", (run, tank, st - 3000, st + 29000)):
            d = json.loads(p)
            if d["spell"] != 0 or not d.get("source_entry"):
                continue
            o = d["outcome"]
            tot[o] += 1
            front[(d.get("front"), o == "dodge")] += 1
            if prev is not None:
                exp.append(min(prev, 100) / 100)
                b = min(int(prev // 20) * 20, 100)
                binn[b] += 1
                bins[b] += o == "dodge"
            prev = d.get("dodge_pct")
n = sum(tot.values())
print(f"ours: {n} swings, " + ", ".join(f"{k} {v / n:.2f}" for k, v in tot.most_common()))
print(f"  mean dodge chance shown before the swing (capped 100) {sum(exp) / len(exp):.2f}; dodge share by shown chance band:",
      {f"{b}-{b + 20}%": f"{bins[b] / binn[b]:.2f} of {binn[b]}" for b in sorted(binn)})
print("  front/behind x dodged:", dict(front))
