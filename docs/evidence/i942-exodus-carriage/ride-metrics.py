#!/usr/bin/env python3
"""Item 942 per-bot ride metrics from a stack's bots-events.sqlite (read-only).

    ride-metrics.py <bots-events.sqlite> <bot> [<bot> ...]

Per bot, its last 44928 click and the events up to its 24438 turn-in: the click result, `ride seated` (entry, root),
`ride set_down` with its 2D distance to Liam 37065 (-2222.06, 1809.64), the move/leg events between seated and
set_down, the longest walk/travel leg between the click and the turn-in (Travel.steer.leg path_len and d2,
Travel.executor.trip_open plan_len_yd), the farthest the bot stood from Liam between set_down and turn-in, and the
seconds from set_down to turned_in.
"""
import json
import math
import sqlite3
import sys

LIAM = (-2222.06, 1809.64)


def main() -> int:
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    print("bot | click | seated entry/root | set_down (x, y) yd_to_Liam | move/leg seated..set_down | max leg yd click..turn-in"
          " (path_len / d2 / trip plan) | max yd from Liam set_down..turn-in | s set_down..turned_in")
    for name in sys.argv[2:]:
        guid = db.execute("SELECT guid FROM bot WHERE name=?", (name,)).fetchone()[0]
        click = db.execute("SELECT id, payload FROM event WHERE guid=? AND feature='interact' AND type='click' "
                           "AND json_extract(payload,'$.entry')=44928 ORDER BY id DESC LIMIT 1", (guid,)).fetchone()
        rows = db.execute("SELECT id, t, subsystem||'.'||feature||'.'||type, x, y, payload FROM event WHERE guid=? AND id>=? "
                          "ORDER BY id", (guid, click[0])).fetchall()
        seated = setdown = turned = None
        legs = []
        for r in rows:
            p = json.loads(r[5])
            if r[2] == "Guide.interact.ride" and p.get("result") == "seated" and not seated:
                seated = (r, p)
            elif r[2] == "Guide.interact.ride" and p.get("result") == "set_down" and not setdown:
                setdown = (r, p)
            elif r[2] == "Guide.quest.turned_in" and p.get("quest") == 24438:
                turned = (r, p)
                break
            if r[2] in ("Travel.steer.leg", "Travel.executor.move", "Travel.executor.trip_open"):
                legs.append((r, p))
        if not (seated and setdown and turned):
            print(f"{name} | incomplete: seated={bool(seated)} set_down={bool(setdown)} turned_in={bool(turned)}")
            continue
        sd_id, sd_t = setdown[0][0], setdown[0][1]
        between = sum(1 for r, _ in legs if seated[0][0] < r[0] < sd_id and r[2] != "Travel.executor.trip_open")
        max_len = max((p.get("path_len", 0) for r, p in legs if r[2] == "Travel.steer.leg"), default=0)
        max_d2 = max((p.get("d2", 0) for r, p in legs if r[2] == "Travel.steer.leg"), default=0)
        max_plan = max((p.get("plan_len_yd", 0) for r, p in legs if r[2] == "Travel.executor.trip_open"), default=0)
        after = [r for r in rows if sd_id <= r[0] <= turned[0][0] and r[3] is not None]
        far = max((math.hypot(r[3] - LIAM[0], r[4] - LIAM[1]) for r in after), default=0)
        sx, sy = setdown[0][3], setdown[0][4]
        print(f"{name} | {json.loads(click[1]).get('result')} | {seated[1].get('entry')}/{seated[1].get('root_entry')} | "
              f"({sx:.1f}, {sy:.1f}) {math.hypot(sx - LIAM[0], sy - LIAM[1]):.1f} | {between} | "
              f"{max_len:.1f} / {max_d2:.1f} / {max_plan:.1f} | {far:.1f} | {(turned[0][1] - sd_t) / 1000:.1f}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
