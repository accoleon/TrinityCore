"""Classify melee OUT_OF_RANGE refusals on Nek'zali by the bot's last encounter event and its stand spot distance."""
import bisect, json, sqlite3, sys
db = sqlite3.connect(sys.argv[1])
eid = int(sys.argv[2])
t0, t1 = db.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
melee = {g for g, p in db.execute("select guid, payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0, t1)) if json.loads(p).get('role') in ('melee', 'tank')}
ctx = {}
for g, t, ty, p in db.execute("select guid, t, type, payload from event where feature in ('encounter') and type in ('stand','move','walk_out','carried','soak','stand_sample') and t between ? and ? order by t", (t0 - 5000, t1)):
    ctx.setdefault(g, []).append((t, ty, json.loads(p)))
cls = {}
for g, t, p in db.execute("select guid, t, payload from event where type='cast_refused' and t between ? and ?", (t0, t1)):
    d = json.loads(p)
    if g not in melee or d.get('result') != 'SPELL_FAILED_OUT_OF_RANGE' or not str(d.get('target', '')).startswith("Nek'zali"):
        continue
    evs = ctx.get(g, [])
    i = bisect.bisect_right([e[0] for e in evs], t) - 1
    label = 'no encounter event'
    # last non-sample event within 3 s
    j = i
    while j >= 0 and evs[j][1] == 'stand_sample':
        j -= 1
    if j >= 0 and t - evs[j][0] <= 3000:
        ty, pl = evs[j][1], evs[j][2]
        if ty == 'stand':
            label = f"stand {pl.get('kind')} spot_yd {'>3' if pl.get('spot_yd', 0) > 3 else '<=3'}"
        elif ty == 'move':
            label = f"move why {pl.get('why')} {'>3' if pl.get('dest_yd', 0) > 3 else '<=3'} yd to go"
        else:
            label = ty
    else:
        label = 'no stand/move in 3 s (chase or other layer)'
    cls[label] = cls.get(label, 0) + 1
for k, v in sorted(cls.items(), key=lambda kv: -kv[1]):
    print(f"{v:4d}  {k}")
