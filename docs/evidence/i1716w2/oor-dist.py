import bisect, json, sqlite3, sys, statistics
db = sqlite3.connect(sys.argv[1]); eid = int(sys.argv[2])
t0, t1 = db.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
names = dict(db.execute("select guid, name from bot"))
samp = {}
for g, t, p in db.execute("select guid, t, payload from event where feature='encounter' and type='stand_sample' and t between ? and ? order by t", (t0-5000, t1)):
    samp.setdefault(g, []).append((t, json.loads(p)))
melee = {g for g, s in samp.items() if any(d.get('role') in ('melee','tank') for _, d in s)}
rows = []
for g, t, x, y, p in db.execute("select guid, t, x, y, payload from event where feature='rotation' and type='cast_refused' and t between ? and ?", (t0, t1)):
    d = json.loads(p)
    if g not in melee or d.get('result') != 'SPELL_FAILED_OUT_OF_RANGE' or not str(d.get('target','')).startswith("Nek"): continue
    s = samp.get(g, []); ts = [a for a, _ in s]; i = bisect.bisect_right(ts, t)
    near = min((s[j] for j in (i-1, i) if 0 <= j < len(s)), key=lambda e: abs(e[0]-t), default=None)
    rows.append((names[g], (t-t0)/1000, d['spell'], near and abs(near[0]-t), near and near[1].get('boss_yd'), near and near[1].get('boss_reach'), near and near[1].get('on_boss')))
for r in rows[:int(sys.argv[3]) if len(sys.argv) > 3 else 40]: print(r)
gap = [r[4]-r[5] for r in rows if r[3] is not None and r[3] < 1000 and r[4] is not None]
print('n', len(rows), 'with sample<1s', len(gap))
if gap: print('boss_yd - reach: quantiles', [round(q,1) for q in statistics.quantiles(gap, n=10)])
