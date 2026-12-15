#!/usr/bin/env python3
"""Each Feral's off-GCD time (between two verified casts, past 1.0 s) by the first position event inside the gap: the hazard
spell of avoid.hazard, cleave_hold, front_detour, liquid step_out, an out of range cast; an energy refusal; else other.
usage: feral_holds.py <sqlite> <encounter id>[,<id>...]"""
import collections, json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
total = collections.Counter()
for enc in map(int, sys.argv[2].split(",")):
    o, e = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
    for g, name in db.execute("select guid, name from encounter_player where encounter=? and spec=103", (enc,)):
        rows = db.execute("select t, feature, type, payload from event where guid=? and t between ? and ? order by t, id",
                          (g, o, e)).fetchall()
        casts = [o] + [t for t, f, ty, p in rows if f == "rotation" and ty == "cast_verified"] + [e]
        for a, b in zip(casts, casts[1:]):
            idle = b - a - 1000
            if idle <= 50:
                continue
            why = None
            energy = False
            for t, f, ty, p in rows:
                if not (a < t <= b):
                    continue
                d = json.loads(p) if p.startswith("{") else {}
                if ty == "hazard" and d.get("what") != "clear":
                    why = why or f"hazard {d.get('spell')} ({d.get('what')})"
                elif ty == "stand" and d.get("kind") == "cleave_hold":
                    why = why or f"cleave_hold {d.get('spell')}"
                elif ty == "front_detour":
                    why = why or f"front_detour {d.get('spell')} {d.get('what')}"
                elif ty == "step_out":
                    why = why or "liquid step_out"
                elif ty == "cast" and d.get("what") == "not_cast":
                    why = why or "out of range"
                elif ty == "cast_refused" and d.get("result") == "SPELL_FAILED_NO_POWER":
                    energy = True
            total[why or ("energy" if energy else "other")] += idle
dur = sum(e - o for o, e in db.execute(f"select opened_ms, ended_ms from encounter where id in ({sys.argv[2]})"))
for k, v in total.most_common():
    print(f"{v/1000:7.1f} s  {v/dur*100:5.1f}%  {k}")
