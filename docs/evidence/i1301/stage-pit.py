#!/usr/bin/env python3
"""Item 1301 staging driver: for each finder party, once its tank writes an out-of-combat `Group.lead.regroup` row, place
the tank in the Den of Nalorakk pit (4237.6, -5546.6, 46.6) and its four members on the floor above it, the anchor-path
end of item 1285 round 5 (4240.5, -5546.7, 58.5), each revived and at full health.
usage: stage-pit.py <tank>[,<tank>...]   (one placement per party; polls the event sqlite every 2 s, 300 s timeout)"""
import sqlite3, subprocess, sys, time

ROOT = "/home/accoleon/wowmidnight"
SLICE = "slice-i1301"
DB = f"{ROOT}/stacks/active/{SLICE}/logs/worldserver/bots-events.sqlite"
PIT = (4237.6, -5546.6, 46.6)
EDGE = (4240.5, -5546.7, 58.5)
OFFS = [(0, 0.7), (0, -0.7), (0.7, 0), (0.0, 0.0)]


def con(cmd):
    out = subprocess.run([f"{ROOT}/tools/observe/observe", SLICE, "console", cmd], capture_output=True, text=True)
    print(f"  > {cmd}: {(out.stdout + out.stderr).strip().splitlines()[-1:]}", flush=True)


def q(sql, *args):
    c = sqlite3.connect(f"file:{DB}?mode=ro", uri=True)
    try:
        return c.execute(sql, args).fetchall()
    finally:
        c.close()


def main():
    tanks = sys.argv[1].split(",")
    since = int(time.time() * 1000)
    done = set()
    deadline = time.time() + 300
    while len(done) < len(tanks) and time.time() < deadline:
        for tank in tanks:
            if tank in done:
                continue
            r = q("SELECT e.t, json_extract(e.payload,'$.group') FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND "
                  "e.subsystem='Group' AND e.feature='lead' AND e.type='regroup' AND json_extract(e.payload,'$.in_combat')=0 "
                  "AND e.t>=? ORDER BY e.t DESC LIMIT 1", tank, since)
            if not r:
                continue
            t, group = r[0]
            mem = sorted({m for (m,) in q("SELECT DISTINCT b.name FROM event e JOIN bot b ON b.guid=e.guid WHERE "
                                          "json_extract(e.payload,'$.group')=? AND e.t>=?", group, since - 600000)} - {tank})
            print(f"{time.strftime('%H:%M:%S')} pit: {group} tank {tank} out of combat t={t} members {mem}", flush=True)
            con(f"revive {tank}")
            con(f"bots place {tank} 2825 {PIT[0]} {PIT[1]} {PIT[2]}")
            con(f"bots set {tank} hp 100")
            for (dx, dy), m in zip(OFFS, mem):
                con(f"revive {m}")
                con(f"bots place {m} 2825 {EDGE[0] + dx:.1f} {EDGE[1] + dy:.1f} {EDGE[2]}")
                con(f"bots set {m} hp 100")
            done.add(tank)
        time.sleep(2)
    return 0 if len(done) == len(tanks) else 1


if __name__ == "__main__":
    sys.exit(main())
