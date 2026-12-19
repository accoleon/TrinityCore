#!/usr/bin/env python3
"""One regression arm of a bots-events.sqlite: the raid encounters and the BotPerf timers of the dungeon code.

usage: arm_summary.py <label> <sqlite> <run_id> <until epoch ms>
Raid encounters = encounter rows off map 2825 (Den of Nalorakk) of the run. Timers = Debug.perf.window rows of the run
before <until> (the last Den run's end): calls, total_us and the pooled mean (total/calls) per timer, the
dungeon_* and ai_update timers only.
"""
import json, sqlite3, sys

label, path, run, until = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
con = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
print("side\tencounter\tname\tmap\tresult\tseconds")
for eid, name, m, result, ms in con.execute("SELECT encounter_id, name, map, result, ended_ms - opened_ms FROM encounter "
                                             "WHERE run_id=? AND map != 2825 ORDER BY opened_ms", (run,)):
    print(f"{label}\t{eid}\t{name}\t{m}\t{result}\t{ms / 1000:.1f}")
agg = {}
windows = 0
for (p,) in con.execute("SELECT payload FROM event WHERE run_id=? AND subsystem='Debug' AND feature='perf' AND type='window' "
                        "AND t < ?", (run, until)):
    d = json.loads(p)
    if not (d["timer"].startswith("dungeon_") or d["timer"] == "ai_update"):
        continue
    a = agg.setdefault(d["timer"], [0, 0, 0])
    a[0] += d["calls"]; a[1] += d["total_us"]; a[2] += 1
print("side\ttimer\twindows\tcalls\ttotal_us\tmean_us")
for timer, (calls, total, n) in sorted(agg.items()):
    print(f"{label}\t{timer}\t{n}\t{calls}\t{total}\t{total / calls if calls else 0:.3f}")
