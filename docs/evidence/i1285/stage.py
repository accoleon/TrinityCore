#!/usr/bin/env python3
"""Item 1285 staging driver: place a finder party's four non-tank members once its run reaches the case's trigger.

ledge: the tank crossed the snow Ethereal Pyre 616428 (Server.log `<tank> meditates at Ethereal Pyre 616428`); the
       four are placed on the dream wing ledge (4369.3, -4942.1, 109.4) at y+2, y-2, x+2, x-2.
wipe:  the Sentinel of Winter 244100 died (Server.log `boss 1 state 3 (DungeonEncounter 3208)`); the four are placed
       at the Hoardmonger respawn (4251.6, -5283.6, 109.5) at y+2, y-2, x+2, x-2.
usage: stage.py <case> <parties> [--groups G1,G2,...]  (each wait is one `observe wait` call; one placement per party)
"""
import json, sqlite3, subprocess, sys, time

ROOT = "/home/accoleon/wowmidnight"
SLICE = "slice-i1285"
DB = f"{ROOT}/stacks/active/{SLICE}/logs/worldserver/bots-events.sqlite"
SINCE = int(time.time() * 1000) - 180000   # rows of this round only: the file keeps earlier boots' groups
SPOT = {"ledge": (4369.3, -4942.1, 109.4), "wipe": (4251.6, -5283.6, 109.5)}
GREP = {"ledge": r"Cotank. meditates at Ethereal Pyre 616428", "wipe": r"boss 1 state 3 \(DungeonEncounter 3208\)"}
OFFS = {"ledge": [(0, 0.7), (0, -0.7), (0.7, 0), (-0.7, 0)], "wipe": [(0, 2), (0, -2), (2, 0), (-2, 0)]}
FLOOR_Z = {"ledge": 105.0, "wipe": 105.0}   # a placed member below this floor 5 s later fell: a staging defect


def con(cmd):
    out = subprocess.run([f"{ROOT}/tools/observe/observe", SLICE, "console", cmd], capture_output=True, text=True)
    print(f"  > {cmd}: {(out.stdout + out.stderr).strip().splitlines()[-1:] }", flush=True)


def q(sql, *args):
    c = sqlite3.connect(f"file:{DB}?mode=ro", uri=True)
    try:
        return c.execute(sql, args).fetchall()
    finally:
        c.close()


def groups_triggered(case):
    if case == "wipe":
        rows = q("SELECT json_extract(payload,'$.group'), MIN(t) FROM event WHERE subsystem='Group' AND feature='pull' "
                 "AND type='kill' AND json_extract(payload,'$.entry')=244100 AND t>=? GROUP BY 1", SINCE)
    else:
        # Travel.navlink rows carry no group: the tank's group is its latest row that names one.
        tanks = q("SELECT e.guid, MIN(e.t) FROM event e JOIN bot b ON b.guid=e.guid "
                  "WHERE e.subsystem='Travel' AND e.feature='navlink' AND e.type='cross' AND b.name LIKE 'Cotank%' "
                  "AND json_extract(e.payload,'$.link')=14 AND json_extract(e.payload,'$.result')='crossed' AND e.t>=? GROUP BY 1", SINCE)
        rows = []
        for guid, t in tanks:
            g = q("SELECT json_extract(payload,'$.group') FROM event WHERE guid=? AND t<=? AND "
                  "json_extract(payload,'$.group') LIKE 'Party-%' ORDER BY t DESC LIMIT 1", guid, t)
            if g:
                rows.append((g[0][0], t))
    return {g: t for g, t in rows if g}


def members(group):
    rows = q("SELECT DISTINCT b.name FROM event e JOIN bot b ON b.guid=e.guid WHERE json_extract(e.payload,'$.group')=? AND e.t>=?", group, SINCE)
    return sorted(r[0] for r in rows)


def main():
    case, n = sys.argv[1], int(sys.argv[2])
    only = set(sys.argv[4].split(",")) if len(sys.argv) > 4 and sys.argv[3] == "--groups" else None
    done = set()
    k = 0
    while len(done) < n:
        k += 1
        w = subprocess.run([f"{ROOT}/tools/observe/observe", SLICE, "wait", "--log", "Server.log", "--grep", GREP[case],
                            "--count", str(k), "--from", "boot", "--timeout", "540"], capture_output=True, text=True)
        if w.returncode == 3:
            print("worldserver stopped", flush=True)
            return 3
        if w.returncode != 0:
            k -= 1
            continue
        # The sqlite row trails the Server.log line by the event writer's flush.
        for _ in range(20):
            trig = {g: t for g, t in groups_triggered(case).items() if g not in done and (not only or g in only)}
            if trig:
                break
            time.sleep(0.5)
        if case == "ledge":
            time.sleep(6)   # the members' own hop (3 s after the tank's) lands before the placement
        for g, t in sorted(trig.items(), key=lambda x: x[1]):
            mem = [m for m in members(g) if not m.startswith("Cotank")]
            tank = [m for m in members(g) if m.startswith("Cotank")]
            print(f"{time.strftime('%H:%M:%S')} {case}: {g} tank {tank} trigger t={t} placing {mem}", flush=True)
            x, y, z = SPOT[case]
            for (dx, dy), m in zip(OFFS[case], mem):
                con(f"revive {m}")
                con(f"bots place {m} 2825 {x + dx:.1f} {y + dy:.1f} {z}")
                con(f"bots set {m} hp 100")
                con(f"bots set {m} power 0 1000000")
            time.sleep(5)
            for m in mem:
                out = subprocess.run([f"{ROOT}/tools/observe/observe", SLICE, "console", f"bots position {m}"],
                                     capture_output=True, text=True).stdout.splitlines()
                line = next((l for l in out if "is online at" in l), "")
                try:
                    z = float(line.split("(")[1].split(")")[0].split(",")[2])
                except (IndexError, ValueError):
                    z = None
                verdict = "on_floor" if z is not None and z >= FLOOR_Z[case] else "STAGING_DEFECT_fell"
                print(f"  check {m}: {line.strip()} -> {verdict}", flush=True)
            done.add(g)
            if len(done) >= n:
                break
    return 0


if __name__ == "__main__":
    sys.exit(main())
