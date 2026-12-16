#!/usr/bin/env python3
"""Harmful-liquid rows and melee idle gaps of one raid finder instance on the Pit of Fangs route, read from a slice's
bots-events.sqlite. The window is Nek'zali's death (encounter 3470 kill) to The Twin Fangs pull (encounter 3421 opened;
else the instance's first engage of Vexhul 257361 or Ithraz 257368).

  1. Hazard.liquid rows of the instance's bots in the window: all, step_outs in combat and out of it, and the step_outs
     whose bot wrote a chase posture row (take_spot_behind, chase_short) in the 3 s before;
  2. the dry-spot posture rows (melee_dry_spot, melee_dry_edge, melee_dry_release) and the dry_melee target switches;
  3. per melee bot, the gaps over 3 s between its consecutive damage-done rows while the raid fights (the other bots of
     the instance write a damage-done row at least every 2 s through the gap): the proxy for a melee bot idle out of reach.

usage: liquid_chase_check.py <bots-events.sqlite> <instance_id>
"""
import json
import sqlite3
import sys

MELEE = ("Gedorzeix", "Kiatox", "Brebroularx", "Tharmax", "Saeleitou", "Butei", "Doukrath", "Thaedrelx")
CHASE = ("take_spot_behind", "chase_short")


def main() -> int:
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    inst = int(sys.argv[2])
    t0 = db.execute("SELECT ended_ms FROM encounter WHERE encounter_id=3470 AND result='kill' AND instance_id=? ORDER BY id LIMIT 1", (inst,)).fetchone()[0]
    bots = [r[0] for r in db.execute("SELECT DISTINCT guid FROM encounter_player p JOIN encounter e ON e.id=p.encounter "
                                     "WHERE e.instance_id=? AND e.encounter_id=3470 AND p.is_bot=1", (inst,))]
    q = ",".join("?" * len(bots))
    t1 = db.execute("SELECT opened_ms FROM encounter WHERE encounter_id=3421 AND instance_id=? AND opened_ms>? ORDER BY id LIMIT 1", (inst, t0)).fetchone()
    if not t1:
        t1 = db.execute(f"SELECT MIN(t) FROM event WHERE subsystem='Combat' AND feature='rotation' AND type='engage' AND t>? AND guid IN ({q}) "
                        f"AND json_extract(payload,'$.entry') IN (257361, 257368)", (t0, *bots)).fetchone()
    t1 = t1[0] if t1 and t1[0] else db.execute("SELECT MAX(t) FROM event").fetchone()[0]
    names = dict(db.execute("SELECT guid, name FROM bot"))
    print(f"instance {inst}: window {(t1 - t0) / 1000.0:.1f} s (Nek'zali death -> Twin Fangs pull), {len(bots)} bots")

    rows = db.execute(f"SELECT guid, type, round(x,1), round(y,1), round(z,2), t, payload FROM event WHERE subsystem='Hazard' AND feature='liquid' "
                      f"AND t BETWEEN ? AND ? AND guid IN ({q}) ORDER BY t", (t0, t1, *bots)).fetchall()
    steps = [r for r in rows if r[1] == "step_out"]
    in_combat = [r for r in steps if json.loads(r[6]).get("combat")]
    chase_caused = []
    for r in steps:
        prior = db.execute("SELECT json_extract(payload,'$.what'), json_extract(payload,'$.target') FROM event WHERE guid=? AND subsystem='Combat' "
                           "AND feature='spacing' AND type='posture' AND t BETWEEN ? AND ? ORDER BY t DESC", (r[0], r[5] - 3000, r[5])).fetchall()
        hit = [p for p in prior if p[0] in CHASE]
        if hit:
            chase_caused.append((r, hit[0]))
    print(f"Hazard.liquid rows in window: {len(rows)}; step_outs {len(steps)} (in combat {len(in_combat)}, out of combat {len(steps) - len(in_combat)}); "
          f"step_outs after a chase posture row within 3 s: {len(chase_caused)}")
    for r in steps:
        p = json.loads(r[6])
        print(f"  +{(r[5] - t0) / 1000.0:7.1f} s {names.get(r[0], r[0]):14} step_out at ({r[2]}, {r[3]}, {r[4]}) combat {p.get('combat')} victim {p.get('victim')}")
    for r, hit in chase_caused:
        print(f"  chase-caused: +{(r[5] - t0) / 1000.0:7.1f} s {names.get(r[0], r[0]):14} after {hit[0]} '{hit[1]}'")

    dry = db.execute(f"SELECT json_extract(payload,'$.what'), COUNT(*) FROM event WHERE subsystem='Combat' AND feature='spacing' AND type='posture' "
                     f"AND t BETWEEN ? AND ? AND guid IN ({q}) AND json_extract(payload,'$.what') LIKE 'melee_dry%' GROUP BY 1", (t0, t1, *bots)).fetchall()
    sw = db.execute(f"SELECT COUNT(*) FROM event WHERE subsystem='Combat' AND feature='target' AND type='assist' AND t BETWEEN ? AND ? AND guid IN ({q}) "
                    f"AND json_extract(payload,'$.reason')='dry_melee'", (t0, t1, *bots)).fetchone()[0]
    print(f"dry-spot rows: {dict(dry)}; dry_melee target switches: {sw}")

    import bisect
    raid = [r[0] for r in db.execute(f"SELECT t FROM event WHERE guid IN ({q}) AND subsystem='Combat' AND feature='damage' AND type='done' "
                                     f"AND t BETWEEN ? AND ? ORDER BY t", (*bots, t0, t1))]

    def fighting(a, b, own):
        i = bisect.bisect_right(raid, a)
        last = a
        while i < len(raid) and raid[i] < b:
            if raid[i] - last > 2000:
                return False
            last = raid[i]
            i += 1
        return b - last <= 2000

    print("melee idle gaps (consecutive damage-done rows of a melee bot over 3 s while the raid deals damage at least every 2 s):")
    worst = 0.0
    for g in bots:
        n = names.get(g, str(g))
        if not any(n.startswith(m) for m in MELEE):
            continue
        ts = [r[0] for r in db.execute("SELECT t FROM event WHERE guid=? AND subsystem='Combat' AND feature='damage' AND type='done' AND t BETWEEN ? AND ? ORDER BY t",
                                       (g, t0, t1))]
        gaps = [(b - a) / 1000.0 for a, b in zip(ts, ts[1:]) if b - a > 3000 and fighting(a, b, g)]
        lg = max(gaps, default=0.0)
        worst = max(worst, lg)
        print(f"  {n:14} damage rows {len(ts):5}  gaps > 3 s: {len(gaps):3}  longest {lg:5.1f} s")
    print(f"worst melee gap: {worst:.1f} s")
    return 0


if __name__ == "__main__":
    sys.exit(main())
