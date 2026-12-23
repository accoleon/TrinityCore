#!/usr/bin/env python3
"""stance_rules.py DB:RUNS: our Arms Warrior's Defensive Stance spans whose opening cast names its rule (a cast while moving): spans, seconds, hits, hits with 3 or more creatures struck in the 5 s."""
import sys, collections as C, bisect
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; BOSS = {241812, 244100, 246404}; tot = C.defaultdict(lambda: [0, 0., 0, 0, []]); allh = C.Counter()
db = mpc.Ours(sys.argv[1])
for P in db.parties():
    for g, m in P.members.items():
        if m['spec'] != 'Warrior-Arms': continue
        h = sorted((t, d['target_entry'] in BOSS, d.get('target_guid')) for t, _, d in db.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry') and d.get('amount')); ts = [x[0] for x in h]
        ln = [(t, d.get('line')) for t, _, d in db.rows([g], 'rotation', 'cast', P.start, P.last, P.run) if d.get('spell') == 386208]
        sw = sorted((t, x == 386208) for t, x, _, _ in mpc.our_casts(P, g, P.start, P.last, ('rotation', 'heal', 'cooldown', 'kick')) if x in (386208, 386164)); cur = None
        allh['trash'] += sum(not x[1] for x in h); allh['boss'] += sum(x[1] for x in h)
        for t, on in sw + [(P.last, False)]:
            if on and cur is None: cur = t
            elif not on and cur is not None:
                x = h[bisect.bisect_left(ts, cur):bisect.bisect_left(ts, t)]; w = C.defaultdict(set)
                for a, _, q in x: w[a // 5000].add(q)
                near = [l for a, l in ln if abs(a - cur) < 1500]
                k = ('boss' if any(b for _, b, _ in x) else 'trash', near[0] if near else 'standing'); y = tot[k]
                y[0] += 1; y[1] += (t - cur) / 1000; y[2] += len(x); y[3] += sum(len(w[a // 5000]) >= 3 for a, _, _ in x); y[4].append((t - cur) / 1000); cur = None
print('hits', dict(allh))
for k, v in sorted(tot.items(), key=str): print(k, f'spans {v[0]} seconds {v[1]:.0f} hits {v[2]} with 3+ creatures {v[3]} longest', [round(x) for x in sorted(v[4])[-5:]])
