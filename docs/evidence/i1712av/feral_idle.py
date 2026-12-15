#!/usr/bin/env python3
"""Each Feral's time off the global cooldown in each pull, split by what the gap holds: a hazard move / cleave hold / out of
range cast (position), an Energy refusal (energy), else other. A gap is the time between two verified casts past 1.0 s.
usage: feral_idle.py <sqlite> <encounter id>[,<id>...]"""
import json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for enc in map(int, sys.argv[2].split(",")):
    o, e = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
    for g, name, active in db.execute("select guid, name, active_ms from encounter_player where encounter=? and spec=103", (enc,)):
        rows = db.execute("select t, feature, type, payload from event where guid=? and t between ? and ? order by t, id",
                          (g, o, e)).fetchall()
        casts = [o] + [t for t, f, ty, p in rows if f == "rotation" and ty == "cast_verified"] + [e]
        out = {"position": 0, "energy": 0, "other": 0}
        for a, b in zip(casts, casts[1:]):
            idle = b - a - 1000
            if idle <= 50:
                continue
            kinds = set()
            for t, f, ty, p in rows:
                if not (a < t <= b):
                    continue
                d = json.loads(p) if p.startswith("{") else {}
                if ty in ("hazard", "step_out") or (ty == "stand" and d.get("kind") == "cleave_hold") \
                        or (ty == "cast" and d.get("what") == "not_cast") or ty == "front_detour":
                    kinds.add("position")
                elif ty == "cast_refused" and d.get("result") == "SPELL_FAILED_NO_POWER":
                    kinds.add("energy")
            k = "position" if "position" in kinds else "energy" if "energy" in kinds else "other"
            out[k] += idle
        dur = e - o
        print(f"enc {enc} {name:10s} pull {dur/1000:6.1f}s active {active/dur*100:5.1f}%  off-GCD: "
              + "  ".join(f"{k} {v/1000:5.1f}s ({v/dur*100:4.1f}%)" for k, v in out.items()))
