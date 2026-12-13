#!/usr/bin/env python3
"""Detail of the gap rows (gap_analysis.py's gaps.json is not enough): per side, the gap rows split by the add's slow,
the verbs tried, and per agent verdict out_of_reach / cooldown the verb and bot class name suffix-stripped.

Usage: gap_detail.py <bots-events.sqlite> --since-ms MS --until-ms MS
"""
import argparse
import json
import sqlite3
from collections import Counter

ap = argparse.ArgumentParser()
ap.add_argument("db")
ap.add_argument("--since-ms", type=int, required=True)
ap.add_argument("--until-ms", type=int, required=True)
a = ap.parse_args()
con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
rows = [json.loads(p) for (p,) in con.execute(
    "SELECT payload FROM event WHERE subsystem='Group' AND feature='controller' AND type='tactic_gap' AND t > ? AND t < ?",
    (a.since_ms, a.until_ms))]
rows = [r for r in rows if r.get("in_snapshot")]
print("rows", len(rows))
print("slowed rows", sum(1 for r in rows if r["slow_ms"] > 0), "dr_stun>=2 rows", sum(1 for r in rows if r["dr_stun"] >= 2))
print("verbs", dict(Counter(r["verbs"] for r in rows).most_common()))
reach, cd = Counter(), Counter()
cd_ms = []
for r in rows:
    for ag in r["agents"]:
        name = ag["bot"][:-2]
        if ag["why"] == "out_of_reach":
            reach[(name, ag["verb"])] += 1
        elif ag["why"] == "cooldown":
            cd[(name, ag["verb"])] += 1
            cd_ms.append(ag["cooldown_ms"])
print("out_of_reach by bot/verb", dict(reach.most_common(12)))
print("cooldown by bot/verb", dict(cd.most_common(8)))
cd_ms.sort()
if cd_ms:
    print("cooldown_ms median", cd_ms[len(cd_ms) // 2], "p10", cd_ms[len(cd_ms) // 10], "p90", cd_ms[len(cd_ms) * 9 // 10])
print("agents per row with a ready ability out of reach: mean",
      round(sum(sum(1 for ag in r["agents"] if ag["why"] == "out_of_reach") for r in rows) / max(1, len(rows)), 1))
print("rows where every agent with an ability of a tried verb is out of reach or on cooldown",
      sum(1 for r in rows if all(ag["why"] in ("out_of_reach", "cooldown", "role", "no_ability") for ag in r["agents"])))
