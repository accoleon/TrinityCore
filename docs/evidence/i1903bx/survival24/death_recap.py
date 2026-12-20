#!/usr/bin/env python3
"""The tank's last N seconds before its first death after the first gather's stand, per party: damage taken by source and
ability (health removed, staggered), Stagger ticks, heals received, and the health trace per second.
Usage: death_recap.py DB RUN:SUFFIXES ... [--secs N]"""
import json, sqlite3, sys
from collections import Counter
args = sys.argv[1:]
N = 8
if "--secs" in args:
    i = args.index("--secs"); N = float(args[i + 1]); del args[i:i + 2]
con = sqlite3.connect(f"file:{args[0]}?mode=ro", uri=True)
tot = Counter(); tot_h = Counter(); n = 0
for spec in args[1:]:
    run, sufs = spec.split(":")
    for suf in (sufs.split(",") if "," in sufs else sufs):
        tank = con.execute("select guid from bot where name=?", ("Viadok" + suf,)).fetchone()[0]
        names = {g: nm for g, nm in con.execute("select guid,name from bot")}
        st = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank)):
            d = json.loads(p)
            if d.get("chain") == 12 and d.get("result") == "stand":
                st = t; break
        if not st: continue
        death = con.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?", (run, tank, st - 3000)).fetchone()[0]
        if not death or death > st + 29000: continue
        n += 1
        a = death - N * 1000
        c = Counter(); trace = {}
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? order by t", (run, tank, a, death)):
            d = json.loads(p)
            k = "Stagger tick" if d["spell"] == 124255 else f"{d['source']} {'Melee' if d['spell'] == 0 else d['spell']}"
            c[k + " removed"] += d["health_removed"]
            if d["outcome"] in ("dodge", "parry", "miss"): c[k + " avoided_n"] += 1
            else: c[k + " landed_n"] += 1
            trace[int((t - a) // 1000)] = round(100 * d["hp"] / max(1, d["max_hp"]))
        h = Counter()
        for g, p in con.execute("select guid,payload from event where run_id=? and feature='heal' and type='done' and t between ? and ? and json_extract(payload,'$.target')=?", (run, a, death, "Viadok" + suf)):
            d = json.loads(p); h[f"{names[g][:-len(suf)]} {d['spell']}"] += d.get("effective", 0)
        pur = con.execute("select count(*), sum(json_extract(payload,'$.amount')) from event where run_id=? and guid=? and feature='damage' and type='stagger_cleared' and t between ? and ?", (run, tank, a, death)).fetchone()
        casts = [json.loads(p)["spell"] for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?", (run, tank, a, death))]
        rem = sum(v for k, v in c.items() if k.endswith("removed"))
        print(f"{run}:{suf} dies {(death - st) / 1000:.1f} s after stand; last {N:.0f} s: removed {rem / 1e3:.0f}k, healed {sum(h.values()) / 1e3:.0f}k, purified {pur[0]} ({(pur[1] or 0) / 1e3:.0f}k); hp/s {[trace.get(i) for i in range(int(N))]}")
        print("   ", ", ".join(f"{k} {v / 1e3:.0f}k" if k.endswith('removed') else f"{k} {v}" for k, v in sorted(c.items(), key=lambda x: -x[1] if x[0].endswith('removed') else 0)[:8]))
        print("    heals:", ", ".join(f"{k} {v / 1e3:.0f}k" for k, v in h.most_common(6)), "| tank casts:", casts)
        tot.update({k: v for k, v in c.items()}); tot_h.update(h)
print(f"\nall {n} deaths, last {N:.0f} s, per death: removed by source:")
for k, v in sorted(((k, v) for k, v in tot.items() if k.endswith("removed")), key=lambda x: -x[1])[:12]:
    print(f"  {k} {v / n / 1e3:.0f}k")
print("  heals:", ", ".join(f"{k} {v / n / 1e3:.0f}k" for k, v in tot_h.most_common(10)))
