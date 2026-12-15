#!/usr/bin/env python3
"""One Feral bot's events during one pull: t from the pull, feature.type, the payload's key fields.
usage: feral_timeline.py <sqlite> <encounter id> <bot name>"""
import json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
enc, name = int(sys.argv[2]), sys.argv[3]
o, e = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
g = db.execute("select guid from encounter_player where encounter=? and name=?", (enc, name)).fetchone()[0]
skip = {"damage.done", "damage.taken", "damage.white", "heal.done", "owner.claim", "owner.release", "steer.leg", "metrics.aura"}
keys = ("spell", "result", "power_now", "why", "what", "spell_id", "dest_yd", "walk_yd", "gap_ms", "kind", "in_place",
        "target", "target_yd", "other_yd", "distance", "victim_yd", "hazard_yd", "radius", "chosen")
for t, f, ty, x, y, p in db.execute(
        "select t, feature, type, x, y, payload from event where guid=? and t between ? and ? order by t, id", (g, o, e)):
    k = f"{f}.{ty}"
    if k in skip:
        continue
    d = json.loads(p) if p.startswith("{") else {}
    bits = " ".join(f"{kk}={round(d[kk],1) if isinstance(d[kk], float) else d[kk]}" for kk in keys if kk in d)
    print(f"{(t-o)/1000:7.2f} {k:28s} ({x or 0:.0f},{y or 0:.0f}) {bits}")
