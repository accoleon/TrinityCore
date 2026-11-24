#!/usr/bin/env python3
"""Item 1181: one window's door-search measures.

usage: summarize.py <bots-events window sqlite> <sample jsonl> <from_ms> <to_ms>

Prints, for the path_door_* BotPerf windows (Debug/perf/window rows) whose t is in [from_ms, to_ms):
calls, acted, the call-weighted mean_us, the worst window's p99_us and max_us, and the mean core_pct;
then update_diff_ms median / p95 / max and the worldserver CPU (cores) median / max from the sample rows
in the same span; then the map 33 bot legs (Travel/steer/leg) by path_type, and the door rows (Travel/door).
"""
import json, sqlite3, statistics, sys
from datetime import datetime, timezone

db, sample, lo, hi = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = con.execute("SELECT t, payload FROM event WHERE subsystem='Debug' AND feature='perf' AND type='window' AND t>=? AND t<?", (lo, hi)).fetchall()
timers = {}
for t, p in rows:
    d = json.loads(p)
    if not d["timer"].startswith("path_door"):
        continue
    timers.setdefault(d["timer"], []).append(d)
print("timer windows calls acted mean_us worst_p99_us max_us core_pct_mean core_pct_max")
for name in ("path_door_search", "path_door_ray", "path_door_plain", "path_door_out_of_nodes"):
    w = timers.get(name, [])
    calls = sum(d["calls"] for d in w)
    acted = sum(d["acted"] for d in w)
    total = sum(d["total_us"] for d in w)
    mean = total / calls if calls else 0.0
    print(f"{name} {len(w)} {calls} {acted} {mean:.3f} {max((d['p99_us'] for d in w), default=0)} "
          f"{max((d['max_us'] for d in w), default=0)} {statistics.mean(d['core_pct'] for d in w) if w else 0:.4f} "
          f"{max((d['core_pct'] for d in w), default=0):.4f}")

diffs, cpu = [], []
for line in open(sample):
    r = json.loads(line)
    ts = int(datetime.strptime(r["ts"], "%Y-%m-%dT%H:%M:%SZ").replace(tzinfo=timezone.utc).timestamp() * 1000)
    if not lo <= ts < hi:
        continue
    if r.get("update_diff_ms") is not None:
        diffs.append(r["update_diff_ms"])
    if r.get("ws_cpu_cores") is not None:
        cpu.append(r["ws_cpu_cores"])
def pct(v, p):
    v = sorted(v)
    return v[min(len(v) - 1, max(0, int(-(-p * len(v) // 1)) - 1))] if v else None
print(f"sample rows {len(diffs)}: update_diff_ms median {statistics.median(diffs) if diffs else None} p95 {pct(diffs, 0.95)} max {max(diffs) if diffs else None}")
print(f"ws_cpu_cores rows {len(cpu)}: median {statistics.median(cpu) if cpu else None} max {max(cpu) if cpu else None}")

print("map 33 bot legs by path_type: path_type legs end_to_dst>2")
for r in con.execute("""SELECT json_extract(payload,'$.path_type'), COUNT(*), SUM(json_extract(payload,'$.end_to_dst')>2)
                        FROM event WHERE subsystem='Travel' AND feature='steer' AND type='leg' AND map=33 AND t>=? AND t<? GROUP BY 1""", (lo, hi)):
    print(*r)
print("door rows: type via path_type rows")
for r in con.execute("""SELECT type, json_extract(payload,'$.via'), json_extract(payload,'$.path_type'), COUNT(*)
                        FROM event WHERE subsystem='Travel' AND feature='door' AND t>=? AND t<? GROUP BY 1,2,3 ORDER BY 4 DESC""", (lo, hi)):
    print(*r)
