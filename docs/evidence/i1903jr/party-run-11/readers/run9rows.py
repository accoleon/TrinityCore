"""run9rows.py DB RUN: per party, the rows merge round G is read by. Seconds from the key's `running` row.
pulled: The Hoardmonger's encounter opens. 10-12: all spawns of route pull 9 dead to all of route pull 12 dead. berry: gate picks and errands of Berry Bush
11000480, and of them those with an open offering nearer to the puller in the pick's own list. use: gate.use rows by result. tender: Earthwhisper Tenders engaged,
by spawn. wipes by route pull: the route pulls of the gather last decided before the wipe."""
import sys, json, csv, collections as C, statistics as st
from pathlib import Path
from common import *
db, R = sys.argv[1], int(sys.argv[2])
T = Path('/home/accoleon/wowmidnight/stacks/active/i1903jr/tree/docs/evidence/i1903gf'); route = C.defaultdict(list)
for l in (T / 'route.tsv').read_text().splitlines()[1:]: x = l.split('\t'); route[int(x[2])].append(int(x[4]))
def route_now(n):
    # the branch's keystone route pull 15 names Tender 11000566 where run 8's named 11000591
    return [11000566 if (n == 15 and s == 11000591) else s for s in route[n]]
BERRY = 11000480
A = C.defaultdict(list)
for P in parties():
    s, lv = P['s'], P['lv']; E = [(t, g, k, J(p)) for t, g, k, p, x, y in P['ev']]
    pulled = next((a for n, a, z, r, i in P['enc'] if 'Hoard' in n), None)
    kills = {}; tend = C.Counter()
    for t, g, k, d in E:
        if k == 'pull.kill' and d.get('spawn_id'): kills.setdefault(d['spawn_id'], t)
    for sp, ent in {(d.get('spawn_id'), d.get('guid')) for t, g, k, d in E if k == 'pull.engaged' and d.get('entry') == 241814}: tend[sp] += 1
    dead = lambda n: max(kills[q] for q in route_now(n)) if all(q in kills for q in route_now(n)) else None
    p9, p12 = dead(9), dead(12)
    picks = [(t, d) for t, g, k, d in E if k == 'gate.pick']; berry = [(t, d) for t, d in picks if d['spawn'] == BERRY]; nearer = []
    for t, d in berry:
        c = {int(z.split(':')[0]): float(z.split(':')[2]) for z in d['costs'].split()}
        if any(v < c.get(BERRY, 0) for q, v in c.items() if q != BERRY): nearer.append((round(t), round(c[BERRY]), sorted((q - 11000000, round(v)) for q, v in c.items() if q != BERRY and v < c[BERRY])))
    errands = [round(t) for t, g, k, d in E if k == 'gate.errand' and d.get('spawn') == BERRY]
    used_berry = [round(t) for t, g, k, d in E if k == 'gate.use' and d.get('spawn') == BERRY and d.get('result') == 'used']
    use = C.Counter(d.get('result') for t, g, k, d in E if k == 'gate.use')
    pulls = []; wp = []
    dec = [(t, d.get('route_pulls', '')) for t, g, k, d in E if k == 'pull.capacity' and d.get('result') == 'decide']
    for w in P['wipes']:
        boss = next((n for n, a, z, r, i in P['enc'] if a <= w <= z + 20), None)
        if boss: wp.append((round(w), boss)); continue
        prev = [r for t, r in dec if t < w]
        wp.append((round(w), sorted({int(x.split('.')[0]) for x in prev[-1].split(',') if x}) if prev else []))
    A['pulled', lv].append(pulled); A['1012', lv].append(p12 - p9 if p9 and p12 else None)
    A['use', lv].append(use); A['berry', lv].append(len(berry)); A['nearer', lv].append(len(nearer))
    A['w2021', lv].append(sum((not isinstance(ps, str) and any(q in (20, 21) for q in ps)) for _, ps in wp))
    print(f"{s} +{lv}: pulled {pulled and round(pulled)}; 10-12 {p12 and p9 and round(p12 - p9)}; berry picks {len(berry)} with a nearer free {len(nearer)} {nearer[:3]} errands {errands} used {used_berry}; use {dict(use)}; tender {({(k or 0) - 11000000: v for k, v in tend.items()})}; wipes (boss, or the route pulls of the gather) {wp}")
for lv in (20, 24):
    f = lambda k: sorted(round(v) for v in A[k, lv] if v is not None)
    m = lambda v: st.median(v) if v else None
    print(f"+{lv}: pulled median {m(f('pulled'))} {f('pulled')}; 10-12 median {m(f('1012'))} {f('1012')}; use {dict(sum(A['use', lv], C.Counter()))}; berry picks {sum(A['berry', lv])}, with a nearer free {sum(A['nearer', lv])}; wipes in gathers of route pulls 20/21 {sum(A['w2021', lv])}")
