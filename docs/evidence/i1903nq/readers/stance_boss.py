#!/usr/bin/env python3
"""stance_boss.py DB: Arms' Defensive Stance spans that ended in a boss fight, by encounter and the rule line that began them: count, seconds, median length, spans that
took under 10 % of maximum health, health lost a span (percent of the maximum) and the spells that took most."""
import sqlite3, json, sys, collections as C
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); R = C.defaultdict(list); T = 0
for e, eid, a, z in db.execute("select id,encounter_id,opened_ms,ended_ms from encounter where run_id=3").fetchall():
    for g, n in db.execute("select p.guid,b.name from encounter_player p join bot b on b.guid=p.guid where encounter=? and p.spec=71", (e,)).fetchall():
        if n[-2] not in 'ab': continue
        T += (z - a) / 1000; line = on = None; dmg = 0; causes = C.Counter()
        for t, f, ty, p in db.execute("select t,feature,type,payload from event where guid=? and run_id=3 and t between ? and ? and ((feature='metrics' and type='aura' and payload like '%386208%') or (feature='rotation' and type='cast' and payload like '%\"spell\":386208%') or (feature='damage' and type='taken')) order by t", (g, a - 20000, z)).fetchall():
            d = json.loads(p)
            if ty == 'cast': line = d.get('line')
            elif f == 'metrics':
                if d['what'] == 'apply': on = t; dmg = 0; causes = C.Counter()
                elif d['what'] == 'remove' and on and t > a: R[(eid, line)].append(((t - max(on, a)) / 1000, dmg, causes)); on = None
            elif on: x = (d.get('damage') or 0) / max(1, d.get('max_hp') or 1) * 100; dmg += x; causes[d.get('spell')] += x
print('boss seconds', round(T), 'spans', sum(map(len, R.values())), 'under 10 %', sum(x[1] < 10 for v in R.values() for x in v), 'seconds', round(sum(x[0] for v in R.values() for x in v)))
for k, v in sorted(R.items(), key=str):
    v.sort(key=lambda x: x[0]); c = sum((x[2] for x in v), C.Counter())
    print(k, 'spans', len(v), 'seconds', round(sum(x[0] for x in v)), 'median', round(v[len(v)//2][0], 1), 'under 10 %', sum(x[1] < 10 for x in v), 'lost a span', round(sum(x[1] for x in v) / len(v)), {s: round(y) for s, y in c.most_common(3)})
