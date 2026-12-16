#!/usr/bin/env python3
"""The Pit of Fangs causeway acceptance on one raid finder instance, read from a slice's bots-events.sqlite: the
window is Nek'zali's death (encounter 3470 kill) to The Twin Fangs pull (encounter 3421 opened).

  1. Hazard.liquid rows of the instance's bots in the window (all of them, and those on the causeway's span
     x 528..575, |y| <= 16), by bot;
  2. per bot, the events written over the venom gap under the causeway (x 541.5..561, |y| <= 15.7): count and
     lowest z (the causeway's centre-line top is z 467.8, its corners 468.4; the venom surface 466.2);
  3. the bots with no event past the gap (x > 561) in the window.

usage: causeway_check.py <bots-events.sqlite> <instance_id>
"""
import sqlite3
import sys

TOP_Z = 467.7


def main() -> int:
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    inst = int(sys.argv[2])
    t0 = db.execute("SELECT ended_ms FROM encounter WHERE encounter_id=3470 AND result='kill' AND instance_id=? ORDER BY id LIMIT 1", (inst,)).fetchone()[0]
    bots = [r[0] for r in db.execute("SELECT DISTINCT guid FROM encounter_player p JOIN encounter e ON e.id=p.encounter "
                                     "WHERE e.instance_id=? AND e.encounter_id=3470 AND p.is_bot=1", (inst,))]
    if not bots:
        print("no encounter_player rows")
        return 1
    q = ",".join("?" * len(bots))
    t1 = db.execute("SELECT opened_ms FROM encounter WHERE encounter_id=3421 AND instance_id=? AND opened_ms>? ORDER BY id LIMIT 1", (inst, t0)).fetchone()
    if not t1:  # the encounter row is written when the pull ends: the instance's first engage of Vexhul (257361) or Ithraz stands in
        t1 = db.execute(f"SELECT MIN(t) FROM event WHERE subsystem='Combat' AND feature='rotation' AND type='engage' AND t>? AND guid IN ({q}) "
                        f"AND json_extract(payload,'$.entry') IN (257361, 257368)", (t0, *bots)).fetchone()
    t1 = t1[0] if t1 and t1[0] else db.execute("SELECT MAX(t) FROM event").fetchone()[0]
    names = dict(db.execute("SELECT guid, name FROM bot"))
    print(f"instance {inst}: window {(t1 - t0) / 1000.0:.1f} s (Nek'zali death -> {'Twin Fangs pull' if t1 else 'last event'}), {len(bots)} bots")
    rows = db.execute(f"SELECT guid, type, round(x,1), round(y,1), round(z,2), (t-?)/1000.0 FROM event WHERE subsystem='Hazard' AND feature='liquid' "
                      f"AND t BETWEEN ? AND ? AND guid IN ({q}) ORDER BY t", (t0, t0, t1, *bots)).fetchall()
    on_span = [r for r in rows if 528 <= r[2] <= 575 and abs(r[3]) <= 16]
    walking = db.execute(f"SELECT COUNT(*) FROM event WHERE subsystem='Hazard' AND feature='liquid' AND type='step_out' AND t BETWEEN ? AND ? "
                         f"AND guid IN ({q}) AND json_extract(payload,'$.combat')=0", (t0, t1, *bots)).fetchone()[0]
    print(f"Hazard.liquid rows in window: {len(rows)} (on the causeway's span: {len(on_span)}); step_outs out of combat: {walking}")
    for r in rows:
        print(f"  +{r[5]:7.1f} s {names.get(r[0], r[0]):14} {r[1]:9} at ({r[2]}, {r[3]}, {r[4]})")
    gap = db.execute(f"SELECT guid, COUNT(*), MIN(z), MAX(z) FROM event WHERE t BETWEEN ? AND ? AND guid IN ({q}) AND x BETWEEN 541.5 AND 561 "
                     f"AND ABS(y) <= 15.7 AND z IS NOT NULL GROUP BY guid", (t0, t1, *bots)).fetchall()
    low = [g for g in gap if g[2] < TOP_Z]
    print(f"bots with events over the gap: {len(gap)}; lowest z {min((g[2] for g in gap), default=0):.2f}; below {TOP_Z}: {len(low)}")
    for g in sorted(gap, key=lambda g: g[2]):
        print(f"  {names.get(g[0], g[0]):14} events {g[1]:4}  z {g[2]:.2f}..{g[3]:.2f}")
    past = {r[0] for r in db.execute(f"SELECT DISTINCT guid FROM event WHERE t BETWEEN ? AND ? AND guid IN ({q}) AND x > 561", (t0, t1, *bots))}
    missing = [names.get(b, b) for b in bots if b not in past]
    print(f"bots past the gap (x > 561) in the window: {len(past)}/{len(bots)}" + (f"; not: {', '.join(missing)}" if missing else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
