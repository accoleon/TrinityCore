"""The resource at each cast, both sides (Warcraft Logs' classResources, our power_before): how it changes to the next cast by the ability cast, its
mean and the share of casts within 15 percent of the cap, by creatures struck; major cooldowns included. power.py DB SPEC TYPE"""
from out import *
import json
db, spec, typ = sys.argv[1], sys.argv[2], int(sys.argv[3])
def seq_log(s):
    r = ref('log-' + s.name); g = next(a for a, p in r.players().items() if p['spec'] == spec); out = []
    for e in r.events('Casts', 'Friendlies', check=False):
        if e.get('sourceID') == g and e['type'] == 'cast':
            q = next((c for c in e.get('classResources') or [] if c['type'] == typ), None)
            if q: out.append((r.fs(e['timestamp']), SPELLS.name(e['abilityGameID']), q['amount'], q['max'], q.get('cost', 0)))
    return out
d = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
def seq_ours(s):
    g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec)
    return [((t - s.st) / 1000, SPELLS.name(json.loads(p)['spell']), json.loads(p)['power_before'], 0, 0) for t, p in d.execute("select t,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ? order by t", (s.run, g, s.st, s.st + 2000000)) if 'power_before' in p and 'not_cast' not in p]
def table(S, f):
    dl = C.defaultdict(list); lv = C.defaultdict(list); mx = 0; co = C.defaultdict(C.Counter)
    for s in S:
        q = f(s); o = seconds(s, spec)
        for a, b_ in zip(q, q[1:]):
            mx = max(mx, a[2])
            if int(a[0]) in o and b_[0] - a[0] < 4:
                k = min(o[int(a[0])][1], 3); dl[k, a[1]].append(b_[2] - a[2]); lv[k].append(a[2]); co[a[1]][a[4]] += 1
    return dl, lv, mx, co
import statistics as st
L = logs(spec); A = table([s for s in L if s.name in MAIN[:1]], seq_log); Z = table(L, seq_log); B = table(ours(db), seq_ours)
print('largest amount seen: 229', A[2], 'all', Z[2], 'ours', B[2]); print('costs in the logs', {k: v.most_common(3) for k, v in Z[3].items() if any(v)})
for k in range(4):
    f = lambda X: (st.mean(X[1][k]), sum(v >= X[2] * .85 for v in X[1][k]) / len(X[1][k])) if X[1][k] else (0, 0)
    print(f'\n{BINS[k]} mean at a cast, share near the cap:', *(f'{f(X)[0]:.0f} {f(X)[1]:.2f}' for X in (A, Z, B)))
    for q in sorted({x[1] for x in Z[0] if x[0] == k} | {x[1] for x in B[0] if x[0] == k}, key=lambda q: -len(B[0].get((k, q), [])))[:14]:
        v = [X[0].get((k, q), []) for X in (A, Z, B)]
        if len(v[1]) > 5 or len(v[2]) > 10: print(f'  {q[:24]:24}', ' | '.join(f'n {len(x):4} mean {st.mean(x):6.1f} median {st.median(x):5.0f}' if x else 'n    0' + ' ' * 27 for x in v))
