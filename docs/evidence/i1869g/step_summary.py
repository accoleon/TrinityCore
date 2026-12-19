#!/usr/bin/env python3
"""Summarize one load step of the item 1869 capacity run.

usage: step_summary.py <bots-events.sqlite> <timeline.tsv> <label> <from local "YYYY-MM-DD HH:MM:SS"> <to ...>

Reads the Debug.perf.window rows whose window ends inside [from, to) and the 10 s timeline samples
(sampler.sh: server info diff, worldserver CPU/RSS from docker stats, host load, the other containers' CPU).
Prints:
  - world_tick, world_before_maps, world_maps, world_after_maps: per-window p50/p95/p99 (log2 bucket bounds;
    median window and worst window), max, mean; the map tick period = 60 s / map_update_0 calls (the world loop
    runs every MinWorldUpdateTime = 1 ms, the maps only every MapUpdateInterval = 10 ms, so world_tick holds
    idle ticks; map_update_0 runs once per map tick) and the mean world_maps time per map tick;
  - the top 5 map_update_* by median p95 and by max, with mean us and core_pct;
  - the top 10 other timers by core_pct;
  - activity: bots in the window's perf rows, distinct bots with guide progress (Guide.step.done or a
    Guide.quest.* row), bots seen on instance maps, Pool.park.parked and Guide.step.stuck rows;
  - timeline: server info diff p50/p95/max, worldserver CPU (cores) mean/max, RSS max, host load mean/max, the
    other containers' CPU mean.
"""
import json
import sqlite3
import statistics
import sys
import time
from datetime import datetime

INSTANCE_MAPS = {2520, 2521, 1477, 1458, 2825, 3004}
WORLD = ("world_tick", "world_before_maps", "world_maps", "world_after_maps")


def ms(s: str) -> int:
    return int(time.mktime(datetime.strptime(s, "%Y-%m-%d %H:%M:%S").timetuple()) * 1000)


def pct(vals, p):
    vals = sorted(vals)
    if not vals:
        return float("nan")
    k = min(len(vals) - 1, max(0, round(p / 100 * (len(vals) - 1))))
    return vals[k]


def main() -> None:
    db, tl, label, a, b = sys.argv[1:6]
    t0, t1 = ms(a), ms(b)
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    rows = con.execute(
        "SELECT t, payload FROM event WHERE subsystem='Debug' AND feature='perf' AND type='window' AND t>=? AND t<?",
        (t0, t1)).fetchall()
    by: dict[str, list[dict]] = {}
    for _, p in rows:
        d = json.loads(p)
        by.setdefault(d["timer"], []).append(d)
    nwin = len(by.get("world_tick", []))
    bots = [w["bots"] for w in by.get("world_tick", [])]
    print(f"## {label}  {a} .. {b}  windows={nwin}  bots(perf rows) min/median/max="
          f"{min(bots, default=0)}/{statistics.median(bots) if bots else 0}/{max(bots, default=0)}")
    print("timer\tp50_med\tp95_med\tp95_worst\tp99_med\tp99_worst\tmax_us\tmean_us\tcore_pct")
    for name in WORLD:
        ws = by.get(name, [])
        if not ws:
            continue
        calls = sum(w["calls"] for w in ws)
        tot = sum(w["total_us"] for w in ws)
        print(f"{name}\t{statistics.median(w['p50_us'] for w in ws)}\t{statistics.median(w['p95_us'] for w in ws)}\t"
              f"{max(w['p95_us'] for w in ws)}\t{statistics.median(w['p99_us'] for w in ws)}\t{max(w['p99_us'] for w in ws)}\t"
              f"{max(w['max_us'] for w in ws)}\t{tot / calls:.1f}\t{statistics.mean(w['core_pct'] for w in ws):.1f}")
    m0 = by.get("map_update_0", [])
    wm = by.get("world_maps", [])
    if m0 and wm:
        ticks = sum(w["calls"] for w in m0)
        secs = sum(w["window_s"] for w in m0)
        print(f"map ticks/s {ticks / secs:.1f}  map tick period {secs * 1000 / ticks:.2f} ms  "
              f"world_maps per map tick {sum(w['total_us'] for w in wm) / ticks / 1000:.2f} ms  "
              f"world_tick per map tick {sum(w['total_us'] for w in by['world_tick']) / ticks / 1000:.2f} ms")
    maps = []
    others = []
    for name, ws in by.items():
        calls = sum(w["calls"] for w in ws)
        tot = sum(w["total_us"] for w in ws)
        rec = (name, statistics.median(w["p95_us"] for w in ws), max(w["max_us"] for w in ws),
               tot / calls if calls else 0, sum(w["core_pct"] for w in ws) / max(nwin, 1), calls / max(nwin, 1))
        if name.startswith("map_update_"):
            maps.append(rec)
        elif name not in WORLD:
            others.append(rec)
    print("top map_update by p95 (name, p95_med, max_us, mean_us, core_pct, calls/window)")
    for r in sorted(maps, key=lambda r: (r[1], r[4]), reverse=True)[:5]:
        print(f"  {r[0]}\t{r[1]}\t{r[2]}\t{r[3]:.0f}\t{r[4]:.1f}\t{r[5]:.0f}")
    print("top map_update by max")
    for r in sorted(maps, key=lambda r: r[2], reverse=True)[:5]:
        print(f"  {r[0]}\t{r[1]}\t{r[2]}\t{r[3]:.0f}\t{r[4]:.1f}\t{r[5]:.0f}")
    print("top 10 bot timers by core_pct (name, p95_med, max_us, mean_us, core_pct, calls/window)")
    for r in sorted(others, key=lambda r: r[4], reverse=True)[:10]:
        print(f"  {r[0]}\t{r[1]}\t{r[2]}\t{r[3]:.1f}\t{r[4]:.1f}\t{r[5]:.0f}")

    q = lambda sql: con.execute(sql, (t0, t1)).fetchone()[0]
    G = "t>=? AND t<? AND subsystem='Guide' AND "
    stepdone = q(f"SELECT count(DISTINCT guid) FROM event WHERE {G} feature='step' AND type='done'")
    turnins = q(f"SELECT count(*) FROM event WHERE {G} feature='quest' AND type='turned_in'")
    turnin_bots = q(f"SELECT count(DISTINCT guid) FROM event WHERE {G} feature='quest' AND type='turned_in'")
    def guids(where):
        return {r[0] for r in con.execute(f"SELECT DISTINCT guid FROM event WHERE t>=? AND t<? AND {where}", (t0, t1))}
    done_set = guids("subsystem='Guide' AND feature='step' AND type='done'")
    hold_set = guids("subsystem='Guide' AND feature='step' AND type='hold'") - done_set
    refused_set = guids("subsystem='Guide' AND feature='selection' AND type='refused'") - done_set
    none_set = guids("subsystem='Guide' AND feature='selection' AND type='none'") - done_set
    run_ends = con.execute("SELECT json_extract(payload,'$.lfg_dungeon'), json_extract(payload,'$.ended_by'), count(*) "
                           "FROM event WHERE t>=? AND t<? AND subsystem='Group' AND feature='run' AND type='end' "
                           "GROUP BY 1, 2", (t0, t1)).fetchall()
    kills = con.execute("SELECT name, count(*) FROM encounter WHERE ended_ms>=? AND ended_ms<? AND result='kill' "
                        "GROUP BY name", (t0, t1)).fetchall()
    inst = con.execute("SELECT map, count(DISTINCT guid) FROM event WHERE t>=? AND t<? AND guid IS NOT NULL AND "
                       "subsystem IN ('Combat','Group','Travel','Movement') GROUP BY map", (t0, t1)).fetchall()
    in_inst = sum(n for m, n in inst if m in INSTANCE_MAPS)
    inst_detail = ", ".join(f"{m}:{n}" for m, n in sorted(inst, key=lambda x: -x[1]) if m in INSTANCE_MAPS)
    seen = q("SELECT count(DISTINCT guid) FROM event WHERE t>=? AND t<? AND guid IS NOT NULL")
    parked = q("SELECT count(*) FROM event WHERE t>=? AND t<? AND subsystem='Pool' AND feature='park' AND type='parked'")
    print(f"activity: questers with >=1 Guide.step.done {len(done_set)}; turn-ins {turnins} by {turnin_bots} bots; "
          f"bots acting on instance maps {in_inst} ({inst_detail}); ACTIVE = {len(done_set) + in_inst}")
    print(f"  idle questers (no step.done in the window): step.hold {len(hold_set)}, selection.refused "
          f"{len(refused_set)}, selection.none {len(none_set)}; parked {parked}; bots with any event {seen}")
    print("  run ends: " + ", ".join(f"{d} {e} x{n}" for d, e, n in run_ends) + "; boss kills: "
          + ", ".join(f"{nm} x{n}" for nm, n in kills))

    tl_rows = []
    with open(tl) as f:
        next(f)
        for line in f:
            p = line.rstrip("\n").split("\t")
            try:
                t = ms(p[0].replace("T", " "))
            except ValueError:
                continue
            if t0 <= t < t1 and p[1]:
                tl_rows.append(p)
    if tl_rows:
        diff = [int(p[1]) for p in tl_rows if p[1].isdigit()]
        cpu = [float(p[3]) / 100 for p in tl_rows if p[3]]
        rss = [p[4] for p in tl_rows]
        load = [float(p[5]) for p in tl_rows]
        oth = [float(p[6]) / 100 for p in tl_rows if p[6]]
        print(f"timeline n={len(tl_rows)}: diff p50 {pct(diff, 50)} p95 {pct(diff, 95)} max {max(diff)} ms; "
              f"ws cores mean {statistics.mean(cpu):.2f} max {max(cpu):.2f}; RSS last {rss[-1]}; "
              f"host load1 mean {statistics.mean(load):.1f} max {max(load):.1f}; other containers cores "
              f"{statistics.mean(oth):.2f}; online {tl_rows[0][2]}..{tl_rows[-1][2]}")
    fastdiff(tl.replace('timeline.tsv', 'fastdiff.tsv'), t0, t1)


def fastdiff(path, t0, t1):
    try:
        vals = sorted(int(l.split()[1]) for l in open(path) if t0 <= int(l.split()[0]) < t1)
    except OSError:
        return
    if vals:
        print(f"server info diff samples (fastdiff) n={len(vals)}: p50 {pct(vals, 50)} p95 {pct(vals, 95)} "
              f"p99 {pct(vals, 99)} max {vals[-1]} ms")


if __name__ == "__main__":
    main()
