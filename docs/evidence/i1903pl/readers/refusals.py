"""refusals.py: every route pull refused beside a fight for the projection (`Group.pull.leftover`, `N:projection`), the asks of one pull in one fight as one case, with the head's projection and this tree's.
The fight at the first and at the last ask: the creatures the party struck around it, with their health less what they had taken; the pull: its creatures at full health from the walk's end. Model: the last `decide` row's. Pools are taken as full, patrols and enrage stacks left out.
Then what came: the seconds until one of the pull's creatures fought, the least health of the tank and of another member and the deaths in the 40 s after the first ask."""
import facts as X, units as U, collections as C, json, pickle, sqlite3, sys, math
R = X.R; PULL = U.NS['PULL']; SP = U.SP; F = R.load('no', 'nb', 'mj'); R.health(F); head, tree = X.lib('head', X.HEAD), X.lib('tree'); out = []
for src in ('no', 'nb', 'mj'):
    c = sqlite3.connect(f'file:{X.B.W}/raw/{src}.sqlite?mode=ro', uri=True); nm = dict(c.execute('select name,guid from bot')); by = {}
    for f in pickle.load(open(f'{R.W}/f_{src}.pkl', 'rb')): by[f['group'], f['seq']] = f
    dec = C.defaultdict(list); asks = C.defaultdict(list); start = {}
    for t, ty, p in c.execute("select t,type,payload from event where run_id=3 and subsystem='Group' and ((feature='pull' and type in ('capacity','leftover')) or (feature='run' and type='keystone')) order by t"):
        p = json.loads(p); g = p.get('group')
        if p.get('result') == 'running': start.setdefault(g, t)
        if ty == 'capacity' and p['result'] == 'decide': dec[g].append((t, p))
        if ty == 'leftover' and p['result'] == 'refused':
            for w in (p.get('why') or '').split(','):
                if w.endswith(':projection'): asks[g].append((t, int(w.split(':')[0]), p))
    for g, A in asks.items():
        cases = []
        for t, n, p in A:
            if cases and cases[-1][0][1] == n and t - cases[-1][-1][0] < 45000: cases[-1].append((t, n, p))
            else: cases.append([(t, n, p)])
        for case in cases:
            t0, n, _ = case[0]; prior = [d for t, d in dec[g] if t <= t0 and (g, d['seq']) in by]
            if not prior or 'tank_spread' not in prior[-1]: continue
            d = prior[-1]; f = by[g, d['seq']]; k = R.mult(f['level']) / R.mult(24); rt = 'keystone/blood' if f['spec'] == 'Blood' else 'keystone'
            role = {m.split(':')[0]: m.split(':')[1] for m in d['members'].split()}; ids = {nm[m]: m for m in role if m in nm}; q = ','.join(map(str, ids)); hit = C.defaultdict(list); low = {'t': 1.0, 'o': 1.0}
            for t, gu, ty, fe, p in c.execute(f"select t,guid,type,feature,payload from event where guid in ({q}) and t between ? and ? and subsystem='Combat' and feature='damage' and type in ('taken','done')", (t0 - 150000, t0 + 150000)):
                p = json.loads(p); u = p.get('target_guid') if ty == 'done' else p.get('source_guid'); e = p.get('target_entry') if ty == 'done' else p.get('source_entry')
                if ty == 'taken' and t0 <= t <= t0 + 40000: w = 't' if role[ids[gu]] == 't' else 'o'; low[w] = min(low[w], p['hp'] / max(1, p['max_hp']))
                if u and u.startswith(('Creature', 'Vehicle')): hit[u, e].append((t, p.get('amount', 0) if ty == 'done' else 0, bool(p.get('killed')) and ty == 'done'))
            dead = [x for x in c.execute(f"select t,guid from event where guid in ({q}) and feature='death' and type='died' and t between ? and ?", (t0, t0 + 40000))]
            spawn = [s for s in PULL.get((rt, n), []) if s in SP and SP[s][0] in R.SEED]; ent = C.Counter(SP[s][0] for s in spawn); res = []; came = None
            fresh = sorted((min(x[0] for x in v), e) for (u, e), v in hit.items() if e in ent and min(x[0] for x in v) > t0)
            later = [t for t, e in fresh]
            for t, _, p in (case[0], case[-1]):
                T = []
                for (u, e), v in hit.items():
                    if e not in R.SEED or min(x[0] for x in v) > t or max(x[0] for x in v) < t - 10000 or any(x[2] and x[0] <= t for x in v): continue
                    full = R.HP.get(e, 25e6) * k; hp = full - sum(x[1] for x in v if x[0] <= t)
                    if hp > 0: T.append([hp, e, *(x * k for x in R.SEED[e]), 0.0, 1.0, 0.0])
                old, new = p['beside_yd'] / 8, max(0, p['beside_yd'] - 30) / 8; pull = lambda at: [[R.HP.get(SP[s][0], 25e6) * k, SP[s][0], *(x * k for x in R.SEED[SP[s][0]]), at, 0.0, 0.0] for s in spawn[:p['beside']]]
                a, oa = X.project(head, f, T + pull(old), cut=False, t=t); b, ob = X.project(tree, f, T + pull(new), cut=False, t=t, packs=len(U.NS['packs'](rt, n))); caps = [X.project(tree, f, T + pull(new), cut=False, t=t, packs=len(U.NS['packs'](rt, n)), party_heal=f['d']['party_heal'] * m)[0] for m in (1.2, 1.5, 10)]; lone, _ = X.project(tree, f, T, cut=False, t=t) if T else (0, 0)
                res.append((len(T), a if oa[2] > 0 else 1.0, b if ob[2] > 0 else 1.0, lone, X.running(src, f['d'], t)[1:], ob[0] / max(1e-9, ob[0] + ob[1]), caps))
            out.append(dict(src=src, lv=f['level'], g=g[-1], at=(t0 - start.get(g, t0)) / 1000, n=n, asks=len(case), span=(case[-1][0] - t0) / 1000, res=res, m=sum(ent.values()), beside=case[0][2]['beside'], yd=case[0][2]['beside_yd'], after=(later[0] - t0) / 1000 if later else None, low=low, dead=len(dead), scale=d['scale'], srv=case[0][2]['proj_survival_s']))
pickle.dump(out, open(f'{X.B.W}/refusals.pkl', 'wb'))
flip = lambda x, i: x['res'][i][1] > .2 * x['scale'] and x['res'][i][2] <= .2 * x['scale']; ok = lambda x, i, j: x['res'][i][j] <= .2 * x['scale']
print('set, level | refused pulls | the replayed head refuses at the first ask | this tree refuses | seconds from the first ask to the pull\'s first creature, median | deaths within 40 s: cases')
for s in (('no',), ('nb', 'mj')):
    for lv in (20, 24):
        w = [x for x in out if x['src'] in s and x['lv'] == lv]
        if not w: continue
        aft = sorted(x['after'] for x in w if x['after'] is not None); fl = [x for x in w if ok(x, 0, 2)]
        print(f"{'+'.join(s)} +{lv} | {len(w)} | {sum(not ok(x, 0, 1) for x in w)} | {sum(not ok(x, 0, 2) for x in w)} | {aft[len(aft) // 2]:.0f} | {sum(x['dead'] > 0 for x in w)}; of those this tree lets go at the first ask ({len(fl)}): {sum(x['dead'] > 0 for x in fl)}")
print('\n* the head refuses and this tree does not (at the first or the last ask)\nset level party | at s | pull | creatures fighting + pull | yd | first ask: head, tree, the fight alone | last ask after s: head, tree | tank share | majors left s, haste left s | pull began after s | least health tank, others | deaths in 40 s')
for x in out:
    a, b = x['res']; print(f"{'*' if flip(x, 0) or flip(x, 1) else ' '} {x['src']} +{x['lv']} {x['g']} | {x['at']:5.0f} | {x['n']:2} | {a[0]:2}+{x['beside']}{'' if x['beside'] == x['m'] else '(route ' + str(x['m']) + ')'} | {x['yd']:.0f} | {a[1]:.2f} {a[2]:.2f} {a[3]:.2f} | {x['span']:.0f}: {b[1]:.2f} {b[2]:.2f} | {a[5]:.0%} | {','.join('%.0f' % y for y in a[4][0]) or '-'} {a[4][1]:.0f} | {'-' if x['after'] is None else '%.0f' % x['after']} | {x['low']['t']:.0%} {x['low']['o']:.0%} | {x['dead']}")

print('\nthe healing limit: refused cases of this tree at the first ask by pull, and how many pass with the limit x 1.2, x 1.5, without one')
G = C.defaultdict(list)
for x in out:
    if not ok(x, 0, 2): G[x['lv'], x['n']].append(x)
for k, v in sorted(G.items()): print(f"+{k[0]} pull {k[1]} | {len(v)} refused |", ' '.join(str(sum(x['res'][0][6][i] <= .2 * x['scale'] for x in v)) for i in range(3)), '| chance', ' '.join('%.2f>%.2f>%.2f' % (x['res'][0][2], x['res'][0][6][1], x['res'][0][6][2]) for x in v))
