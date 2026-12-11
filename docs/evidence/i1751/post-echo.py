"""Per pull: the time from the last Echo of Jawae damage to each melee bot's first damage on Nek'zali after it."""
import json, sqlite3, sys
db = sqlite3.connect(sys.argv[1])
names = dict(db.execute("select guid, name from bot"))
for eid, t0, t1, res in db.execute("select id, opened_ms, ended_ms, result from encounter where encounter_id=3470 order by id").fetchall():
    last = db.execute("select max(t) from event where feature='damage' and type='done' and json_extract(payload,'$.target_entry')=263050 and t between ? and ?", (t0, t1)).fetchone()[0]
    if not last:
        continue
    melee = {g for g, p in db.execute("select guid, payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0, t1)) if json.loads(p).get('role') in ('melee', 'tank')}
    gaps = {}
    for g in melee:
        r = db.execute("select min(t) from event where guid=? and feature='damage' and type='done' and json_extract(payload,'$.target_entry')=259927 and json_extract(payload,'$.source') is null and t > ? and t <= ?", (g, last, t1)).fetchone()[0]
        gaps[names.get(g, g)] = round((r - last) / 1000, 1) if r else None
    vals = sorted(v for v in gaps.values() if v is not None)
    print(f"== encounter {eid} {res}: last Echo damage at t={(last - t0) / 1000:.1f} s; melee first hit on Nek'zali after it (s): median {vals[len(vals)//2] if vals else '-'} max {vals[-1] if vals else '-'}")
    print("   " + ", ".join(f"{k} {v}" for k, v in sorted(gaps.items())))
