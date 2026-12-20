#!/usr/bin/env python3
"""Stagger pool accounting, reference vs ours, in the first gather's stand window.
Reference: pool = Stagger tick (124255) x 20 (a tick is 1/20 of the pool every 0.5 s); cleared = staggered in - ticks -
pool change; staggered share of each landed melee hit with and without Shuffle (215479) in the event's buffs.
Ours: the same from damage.taken (staggered, taken_auras) and Combat.damage.stagger_cleared by spell.
Usage: stagger.py DB RUN:SUFFIXES ..."""
import json, sqlite3, sys
from collections import Counter, defaultdict
import wcl
T0, T1 = 28, 60
W = (wcl.FIGHT_START + T0 * 1000, wcl.FIGHT_START + T1 * 1000)
dt, _ = wcl.events("DamageTaken", "Friendlies", W)
heal, _ = wcl.events("Healing", "Friendlies", W)
ticks = [e for e in dt if e["targetID"] == 1 and e["abilityGameID"] == 124255]
stag_in = sum(e["amount"] for e in heal if e["type"] == "absorbed" and e["targetID"] == 1 and e["abilityGameID"] == 115069)
tick_sum = sum(e.get("amount", 0) + e.get("absorbed", 0) for e in ticks)
p0 = ticks[0]["amount"] * 20 if ticks else 0
p1 = ticks[-1]["amount"] * 20 if ticks else 0
dur = T1 - T0
print(f"reference {T0}-{T1} s: staggered in {stag_in / dur / 1e3:.0f}k/s, ticks {tick_sum / dur / 1e3:.0f}k/s ({len(ticks)} ticks), "
      f"pool from tick x20: start {p0 / 1e3:.0f}k end {p1 / 1e3:.0f}k, max {max(e['amount'] for e in ticks) * 20 / 1e3:.0f}k; "
      f"cleared (in - ticks - pool change) {(stag_in - tick_sum - (p1 - p0)) / dur / 1e3:.0f}k/s")
print("  tick amounts per 4 s:", [round(max([e['amount'] for e in ticks if T0 + 4 * i <= wcl.fight_s(e['timestamp']) < T0 + 4 * i + 4] or [0]) / 1e3) for i in range(8)])
absorbed_by_ts = defaultdict(int)
for e in heal:
    if e["type"] == "absorbed" and e["targetID"] == 1 and e["abilityGameID"] == 115069:
        absorbed_by_ts[(e["timestamp"], e.get("attackerID"))] += e["amount"]
share = defaultdict(list)
for e in dt:
    if e["targetID"] != 1 or e["abilityGameID"] != 1 or e.get("hitType") in (0, 7, 8):
        continue
    after = e.get("amount", 0) + e.get("absorbed", 0)
    st = absorbed_by_ts.get((e["timestamp"], e["sourceID"]), 0)
    sh = "215479" in (e.get("buffs") or "").split(".")
    if after:
        share[sh].append(st / after)
for k, v in share.items():
    print(f"  reference landed melee with Shuffle={k}: {len(v)} hits, staggered share {sum(v) / len(v):.2f}")
casts, _ = wcl.events("Casts", "Friendlies", W)
print("  reference Brewmaster stagger-clearing casts:", Counter(wcl.master()[1].get(e["abilityGameID"]) for e in casts if e["sourceID"] == 1 and e["type"] == "cast" and e["abilityGameID"] in (119582, 115399, 322507, 1241059, 115203, 322101, 205523, 100784, 124507, 115176, 122278)))

con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
tot = Counter(); clr = Counter(); shs = defaultdict(list); secs = 0; pools = []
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
        w0 = st - 3000
        death = con.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?", (run, tank, w0)).fetchone()[0]
        end = min(st + 29000, death - 1) if death else st + 29000   # the death clears the pool: stop before it
        secs += (end - w0) / 1000
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type in ('taken','stagger_cleared') and t between ? and ? order by t", (run, tank, w0, end)):
            d = json.loads(p)
            if "pool_before" in d:
                clr[d["spell"]] += d["amount"]; pools.append(d["pool_before"])
                continue
            if d["spell"] == 124255 and not d.get("source_entry"):
                tot["tick"] += d["original"]
                continue
            tot["in"] += d.get("staggered", 0)
            if d["spell"] == 0 and d["outcome"] not in ("dodge", "parry", "miss") and d["original"]:
                sh = "215479" in [x.split(":")[0] for x in (d.get("taken_auras") or "").split(",")]
                shs[sh].append(d.get("staggered", 0) / d["original"])
print(f"\nours ({secs:.0f} alive s): staggered in {tot['in'] / secs / 1e3:.0f}k/s, ticks {tot['tick'] / secs / 1e3:.0f}k/s, cleared {sum(clr.values()) / secs / 1e3:.0f}k/s by spell "
      + ", ".join(f"{wcl.master()[1].get(s, s)} {v / secs / 1e3:.0f}k" for s, v in clr.most_common()))
pools.sort()
if pools:
    print(f"  pool before a clear: median {pools[len(pools) // 2] / 1e3:.0f}k, max {pools[-1] / 1e3:.0f}k")
for k, v in shs.items():
    print(f"  ours landed melee with Shuffle={k}: {len(v)} hits, staggered share {sum(v) / len(v):.2f}")
