"""onit.py LABEL=ARCHIVE.sqlite ...: our keys, first pull to second gather end: per damage dealer spec, on how many Starvation Effigies that lived 3 s and more it dealt damage,
the seconds until its first, and its share of the damage on them. Then the permutation p by key of the effigy's life and the finished casts (two sets)."""
import sys, sqlite3, json, random
from collections import defaultdict
from statistics import median, mean
SPEC = {250: 'Blood', 71: 'Arms', 262: 'Elemental', 261: 'Subtlety'}
per = {}
for arg in sys.argv[1:]:
    label, _, path = arg.partition('='); c = sqlite3.connect(f'file:{path}?mode=ro', uri=True); q = lambda s, *p: c.execute(s, p).fetchall()
    hit, late, dmg, n, keys = defaultdict(int), defaultdict(list), defaultdict(float), 0, []
    for kid, run, inst, st in q('select id,run_id,instance_id,started_ms from keystone_run'):
        mem = {g: SPEC[s] for g, s in q('select guid,spec from keystone_member where keystone_run=?', kid) if s in SPEC}
        end = next((t for t, p in q("select t,payload from event_row where instance_id=? and run_id=? and feature='pull' and type='pull' and t>=? order by t", inst, run, st - 5000) if json.loads(p).get('result') == 'cleared' and json.loads(p).get('pull_n') == 2), st + 400000)
        lives = []
        cut = {d['cast_id'] for d in (json.loads(p) for p, in q("select payload from event_row where type='enemy_cast_end' and run_id=? and json_extract(payload,'$.instance_id')=?", run, inst))}
        cast = [d for d in (json.loads(p) for p, in q("select payload from event_row where type='enemy_cast_begin' and run_id=? and json_extract(payload,'$.instance_id')=? and t between ? and ?", run, inst, st, end)) if d['spell'] == 1238801]
        for u, a, z in q('select cc.unit,cc.begin_ms,cc.end_ms from creature_combat cc join unit u on u.id=cc.unit where u.entry=245567 and cc.run_id=? and cc.instance_id=? and cc.begin_ms between ? and ? and cc.end_ms is not null', run, inst, st, end):
            lives.append((z - a) / 1000)
            if z - a < 3000: continue
            n += 1
            for g, spec in mem.items():
                r = q('select min(t),sum(amount) from damage_done where guid=? and run_id=? and target=? and t between ? and ?', g, run, u, a - 1000, z + 1000)[0]
                if r[0]:
                    hit[spec] += 1; late[spec].append((r[0] - a) / 1000); dmg[spec] += r[1]
        keys.append((mean(lives) if lives else 0, sum(d['cast_id'] not in cut for d in cast)))
    per[label] = keys; total = sum(dmg.values())
    print(label, 'effigies that lived 3 s and more:', n)
    for s in SPEC.values():
        L = sorted(late[s]); print(f'  {s:<10} struck {hit[s]:>4} ({100 * hit[s] / n:.0f} %)  first damage after s: median {median(L):.1f}, 90th percentile {L[int(.9 * (len(L) - 1))]:.1f}  share of the four {100 * dmg[s] / total:.0f} %')
if len(per) == 2:
    A, B = per.values(); r = random.Random(1)
    for i, name in ((0, 'mean effigy life of a key'), (1, 'Insatiable Hunger finished a key')):
        a, b = [x[i] for x in A], [x[i] for x in B]; o = abs(mean(a) - mean(b)); P = a + b; k = 0
        for _ in range(20000):
            r.shuffle(P); k += abs(mean(P[:len(a)]) - mean(P[len(a):])) >= o - 1e-12
        print(f'{name}: {mean(a):.2f} -> {mean(b):.2f}, permutation p {(k + 1) / 20001:.5f}')
