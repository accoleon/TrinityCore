#!/usr/bin/env python3
"""Item 1304 staging driver: once the finder party's tank writes an out-of-combat `Group.lead.regroup` row, place the tank
under the Den of Nalorakk bridge deck at the item 1285 round 5 stop (4237.6, -5546.6, 59.4) - 2.2 yd under the deck's
collision (61.60) - and its four members on the deck's north end (4240.2, -5534.1, 61.6).
usage: stage-deck.py <tank>   (polls the event sqlite every 2 s, 300 s timeout)"""
import sqlite3, subprocess, sys, time

ROOT = "/home/accoleon/wowmidnight"
SLICE = "slice-i1304"
DB = f"{ROOT}/stacks/active/{SLICE}/logs/worldserver/bots-events.sqlite"
UNDER = (4237.6, -5546.6, 59.4)
NORTH = (4240.2, -5534.1, 61.6)
OFFS = [(0, 1.5), (0, -1.5), (1.5, 0), (-1.5, 0)]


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
    tank = sys.argv[1]
    since = int(time.time() * 1000)
    deadline = time.time() + 300
    while time.time() < deadline:
        r = q("SELECT e.t, json_extract(e.payload,'$.group') FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND "
              "e.subsystem='Group' AND e.feature='lead' AND e.type='regroup' AND json_extract(e.payload,'$.in_combat')=0 "
              "AND e.t>=? ORDER BY e.t DESC LIMIT 1", tank, since)
        if r:
            t, group = r[0]
            mem = sorted({m for (m,) in q("SELECT DISTINCT b.name FROM event e JOIN bot b ON b.guid=e.guid WHERE "
                                          "json_extract(e.payload,'$.group')=? AND e.t>=?", group, since - 600000)} - {tank})
            print(f"{time.strftime('%H:%M:%S')} deck: {group} tank {tank} out of combat t={t} members {mem}", flush=True)
            for (dx, dy), m in zip(OFFS, mem):
                con(f"bots place {m} 2825 {NORTH[0] + dx:.1f} {NORTH[1] + dy:.1f} {NORTH[2]}")
            con(f"bots place {tank} 2825 {UNDER[0]} {UNDER[1]} {UNDER[2]}")
            print(f"placed_ms={int(time.time() * 1000)}", flush=True)
            return 0
        time.sleep(2)
    return 1


if __name__ == "__main__":
    sys.exit(main())
