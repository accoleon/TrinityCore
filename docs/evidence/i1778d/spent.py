#!/usr/bin/env python3
"""Each plan entry closed replanned:spent_off_plan, by cause: an own cast of the planned spell by the row's healer (a group
cooldown order record with reason own, same bot and spell, in the 5 s before the close), an ordered cast of it (an order
of another window fired by the same bot and spell), or another.

usage: spent.py <bots-events.sqlite> --since-ms MS [--until-ms MS] --suffixes ya,yb,..."""
import argparse, json, sqlite3
from collections import Counter
ap = argparse.ArgumentParser(); ap.add_argument("db"); ap.add_argument("--since-ms", type=int, required=True)
ap.add_argument("--until-ms", type=int, default=1 << 62); ap.add_argument("--suffixes", required=True)
a = ap.parse_args(); sfx = set(a.suffixes.split(","))
db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
encs = db.execute("select id, instance_id, encounter_id, opened_ms, ended_ms from encounter where encounter_id in (3470,3421) and opened_ms between ? and ?",
                  (a.since_ms, a.until_ms)).fetchall()
boss = {3470: "Nek'zali", 3421: "Twin Fangs"}
tally = Counter()
for t, pl in db.execute("select t, payload from event where type='cooldown_plan' and payload like '%spent_off_plan%' and t between ? and ?", (a.since_ms, a.until_ms)):
    d = json.loads(pl)
    if d["what"] != "outcome" or d["bot"][-2:] not in sfx:
        continue
    enc = next((e for e in encs if e[1] == d["instance"] and e[3] - 2000 <= t <= e[4] + 5000), None)
    b = boss[enc[2]] if enc else "?"
    cause = "another"
    for ot, opl in db.execute("select t, payload from event where type='order' and t between ? and ? and payload like ?", (t - 5000, t, f'%"bot":"{d["bot"]}"%')):
        o = json.loads(opl)
        if o.get("kind") == "group_cooldown" and o.get("spell") == d["spell"] and o.get("state") == "fired":
            cause = "own cast of the planned spell" if o.get("reason") == "own" else "ordered cast of the planned spell (another window)"
    tally[(b, cause)] += 1
    rel = round((t - enc[3]) / 1000.0, 1) if enc else None
    print(f"{b} i{d['instance']} entry {d['entry']} {d['bot']} {d['spell']} driver {d['driver']} closed at {rel}s eta {round(d['eta_ms']/1000,1)}s: {cause}")
for (b, c), n in sorted(tally.items()):
    print(f"TOTAL {b}: {c} {n}")
