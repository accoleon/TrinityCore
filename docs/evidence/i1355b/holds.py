#!/usr/bin/env python3
"""Pass reads for item 1355: holds.py <bots-events.sqlite> <since_ms> <until_ms>.
1: regroup gave_up with hold=walk, straggler_sight=false, straggler_yd<=12.
2: per group, each walk hold whose why says 'line of sight' (straggler within 12 yd): first holding row to the next
   regroup row of that group that is not 'holding'.
3: follow.stop rows with 'here_sight' in fails, and the same bot's next follow.stop row."""
import json, sqlite3, sys, statistics
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
a, b = int(sys.argv[2]), int(sys.argv[3])
rows = db.execute("select e.t,bt.name,e.type,e.payload from event e join bot bt using(guid) where e.subsystem='Group' and e.feature='lead' and e.type='regroup' and e.t between ? and ? order by e.t", (a, b)).fetchall()
print("pass 1: gave_up walk blind <=12 yd")
n1 = 0
for t, nm, _, p in rows:
    j = json.loads(p)
    if j.get('result') == 'gave_up' and j.get('hold') == 'walk' and j.get('straggler_sight') is False and j.get('straggler_yd', 99) <= 12:
        n1 += 1
        print(f"  t={t} {nm} {p[:300]}")
print(f"  count {n1}")
print("pass 2: walk holds whose why says line of sight")
durs = []
by = {}
for r in rows:
    by.setdefault(json.loads(r[3]).get('group'), []).append(r)
for g, rs in by.items():
    i = 0
    while i < len(rs):
        j = json.loads(rs[i][3])
        if j.get('result') == 'holding' and j.get('hold') == 'walk' and 'line of sight' in j.get('why', ''):
            k = i + 1
            while k < len(rs) and json.loads(rs[k][3]).get('result') == 'holding':
                k += 1
            end = rs[k] if k < len(rs) else None
            d = (end[0] - rs[i][0]) / 1000 if end else None
            res = json.loads(end[3]).get('result') if end else None
            print(f"  {g} t={rs[i][0]} why={j['why']!r} -> {res} after {d} s")
            if d is not None:
                durs.append(d)
            i = k
        else:
            i += 1
if durs:
    print(f"  holds {len(durs)} max {max(durs):.2f} s median {statistics.median(durs):.2f} s; >5 s: {sum(d > 5 for d in durs)}")
else:
    print("  holds 0")
print("pass 3: follow.stop rows with here_sight or sight_here in fails")
st = db.execute("select e.t,bt.name,e.payload from event e join bot bt using(guid) where e.subsystem='Group' and e.feature='follow' and e.type='stop' and e.t between ? and ? order by e.t", (a, b)).fetchall()
last = {}
c = 0
for idx, (t, nm, p) in enumerate(st):
    if any(k in (json.loads(p).get('fails') or '') for k in ('here_sight', 'sight_here')):
        c += 1
        nxt = next(((t2, p2) for t2, n2, p2 in st[idx + 1:] if n2 == nm), None)
        print(f"  t={t} {nm} {p[:260]}")
        if nxt:
            print(f"     next stop of {nm}: +{(nxt[0] - t) / 1000:.2f} s {nxt[1][:200]}")
print(f"  count {c}")
print("lead.sight eyes_meet=false rows:")
n = 0
for t, nm, p in db.execute("select e.t,bt.name,e.payload from event e join bot bt using(guid) where e.subsystem='Group' and e.feature='lead' and e.type='sight' and e.t between ? and ?", (a, b)):
    j = json.loads(p)
    if j.get('eyes_meet') is False:
        n += 1
        d = ((j['x'] - j['tank_x']) ** 2 + (j['y'] - j['tank_y']) ** 2) ** .5
        print(f"  t={t} {nm} member={j['member']} yd={d:.1f} core_los={j.get('core_los')}")
print(f"  count {n}")
