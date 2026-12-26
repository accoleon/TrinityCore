#!/usr/bin/env python3
"""surge.py LOGS.json [DB:RUN[:FROM-TO] ...] - an aura on a member that hits everyone round its bearer, logs beside ours.

Per key: casts, notice (cast to aura to first hit), bearers at once, hits a cast, how the aura ends and after how long,
members hit twice or more within 4 s, by how many casters, the share of maximum health in that window."""
import json, sys, sqlite3, collections, statistics as st
AURA, HIT, NPC = 1239860, 1239871, 241876
D = collections.defaultdict
med = lambda v: st.median(v) if v else float('nan')
def q(v, p): v = sorted(v); return v[min(len(v)-1, int(p*len(v)))] if v else float('nan')

def logs(path):
    for run, r in json.load(open(path)).items():
        if r['level'] != 20: continue
        T = lambda e: (e['timestamp']-r['t0'])/1000
        actor = {a['id']: a for a in r['meta']['masterData']['actors']}
        k = dict(name='log-'+run, casts=[], auras=[], hits=[], life=D(lambda: [9e9, 0]), begin=0)
        for e in r['ecasts']:
            if e.get('abilityGameID') == AURA:
                if e['type'] == 'begincast': k['begin'] += 1
                else: k['casts'].append((T(e), e.get('sourceInstance', 1), e.get('targetID')))
        op = {}
        dp = [(e['targetID'], T(e), e['sourceID']) for e in r['dispels'] if e.get('extraAbilityGameID') == AURA]
        for e in sorted(r['debuffs'], key=lambda e: e['timestamp']):
            if e['abilityGameID'] != AURA: continue
            key = (e['targetID'], e.get('sourceInstance', 1))
            if e['type'] == 'applydebuff': op[key] = T(e)
            elif e['type'] == 'removedebuff' and key in op:
                by = [s for t, x, s in dp if t == key[0] and abs(x-T(e)) < .3]
                k['auras'].append((op.pop(key), T(e), key[0], key[1], 'none' if not by else 'self' if by[0] == key[0] else 'other'))
        mx = {}
        for e in sorted(r['taken'], key=lambda e: e['timestamp']):
            if e.get('maxHitPoints') and e.get('resourceActor') == 2: mx.setdefault(e['targetID'], []).append(e['maxHitPoints'])
        nm = {p: med(v) for p, v in mx.items()}; cur = dict(nm)
        for e in sorted(r['taken'], key=lambda e: e['timestamp']):
            p = e['targetID']
            if e.get('maxHitPoints') and e.get('resourceActor') == 2: cur[p] = e['maxHitPoints']
            if e.get('abilityGameID') == HIT and p in nm:
                k['hits'].append((T(e), p, e.get('sourceInstance', 1), 100*e.get('unmitigatedAmount', 0)/nm[p],
                    100*(e.get('amount', 0)+e.get('absorbed', 0))/nm[p], e.get('hitPoints'), 100*cur[p]/nm[p]))
        for e in r['taken']+r['ecasts']+r['edebuffs']:
            for s, i in ((e.get('sourceID'), e.get('sourceInstance', 1)), (e.get('targetID'), e.get('targetInstance', 1))):
                if actor.get(s, {}).get('gameID') == NPC:
                    f = k['life'][i]; f[0] = min(f[0], T(e)); f[1] = max(f[1], T(e))
        yield k

def ours(arg):
    p = arg.split(':'); c = sqlite3.connect(f'file:{p[0]}?mode=ro', uri=True)
    for ks, i, s, rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id', (p[1],)).fetchall():
        k = dict(name=f"{p[0].split('/')[-1][:2]} {rt} i{i}", casts=[], auras=[], hits=[], life={}, begin=0)
        op = {}
        for t, ty, pl in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type in ('applied','ended','cast') order by id", (p[1], i)):
            d = json.loads(pl)
            if d.get('aura') != AURA: continue
            t = (t-s)/1000
            if ty == 'applied': op[d['app']] = [t, None, d['target_guid'], d.get('caster_guid', d.get('caster')), 'none']; k['casts'].append((t, d.get('caster_guid', d['app']), d['target_guid']))
            elif d['app'] in op:
                if ty == 'cast' and d.get('result') == 'removed': op[d['app']][4] = 'self' if d['dispeller_guid'] == d['target_guid'] else 'other'
                elif ty == 'ended': op[d['app']][1] = t
        k['auras'] = [tuple(x) for x in op.values() if x[1]]
        nm = {g: m for g, m in c.execute('select guid,max(n) from (select guid,max_hp n,count(*) k from damage_taken where run_id=? and instance_id=? group by 1,2 having k>30) group by 1', (p[1], i))}
        for t, g, src, o, hr, ab, hp, m in c.execute('select t,guid,source,original,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and instance_id=? and spell=? order by t', (p[1], i, HIT)):
            if nm.get(g): k['hits'].append(((t-s)/1000, g, src, 100*o/nm[g], 100*((hr or 0)+(ab or 0))/nm[g], hp, 100*m/nm[g]))
        def caster(a):
            v = [h for h in k['hits'] if h[1] == a[2] and -.1 <= h[0]-a[0] <= .15]
            used = {x[3] for x in fixed if x[2] == a[2] and x[1] > a[0]+.05}
            return next((h[2] for h in v if h[2] not in used), None)
        fixed = []
        for a in sorted(k['auras']): fixed.append((a[0], a[1], a[2], caster(a), a[4]))
        k['auras'] = fixed
        for u, b, e in c.execute('select cc.unit,begin_ms,end_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and instance_id=? and u.entry=?', (p[1], i, NPC)):
            if e: k['life'][u, b] = ((b-s)/1000, (e-s)/1000)
        yield k

def row(k):
    H = k['hits']; A = k['auras']
    first = [min((h[0]-a[0] for h in H if -.2 <= h[0]-a[0] < 1.6), default=None) for a in A]
    first = [x for x in first if x is not None]
    ev = sorted([(a, 1) for a, *_ in A]+[(a[1], -1) for a in A]); n = 0; most = 0; over = 0; last = 0
    for t, d in ev:
        if n > 1: over += t-last
        n += d; last = t; most = max(most, n)
    ev = sorted([(a, 1) for a, b in k['life'].values()]+[(b, -1) for a, b in k['life'].values()]); n = 0; last = 0; T = D(float)
    for t, d in ev: T[n] += t-last; n += d; last = t
    alive = sum(T[x] for x in T if x > 0) or 1
    B = D(list)
    for h in H: B[h[1]].append(h)
    win = []
    for m, L in B.items():
        i = 0
        while i < len(L):
            w = [h for h in L[i:] if h[0]-L[i][0] <= 4]; win.append((len(w), len({h[2] for h in w}), sum(h[4] for h in w), sum(h[3] for h in w), L[i][0], m)); i += len(w)
    V = D(set)
    for h in H: V[round(h[0]*4), h[2]].add(h[1])
    return dict(key=k['name'], casts=len(k['casts']), begin=k['begin'], first=med(first), dur=med([a[1]-a[0] for a in A]), dur90=q([a[1]-a[0] for a in A], .9),
        by=dict(collections.Counter(a[4] for a in A)), most=most, over=over, alive=alive, conc=sum(x*T[x] for x in T)/alive, ge3=100*sum(T[x] for x in T if x >= 3)/alive, hits=len(H),
        per_volley=st.mean([len(v) for v in V.values()]) if V else 0, per_cast=len(H)/max(1, len(k['casts'])), windows=len(win), twice=sum(w[0] > 1 for w in win), two_casters=sum(w[1] > 1 for w in win),
        big=sum(w[2] > 60 for w in win), raw=med([h[3] for h in H]), net=med([h[4] for h in H]), worst=sorted((round(w[2]) for w in win), reverse=True)[:4], lowmax=sum(h[6] < 90 for h in H))
if __name__ == '__main__':
    groups = [('logs +20', [row(k) for k in logs(sys.argv[1])])]+[(a.split('/')[-1], [row(k) for k in ours(a)]) for a in sys.argv[2:]]
    F = ['casts', 'first', 'dur', 'dur90', 'most', 'over', 'alive', 'conc', 'ge3', 'hits', 'per_volley', 'per_cast', 'windows', 'twice', 'two_casters', 'big', 'raw', 'net', 'lowmax']
    print('key'.ljust(24), *[f.rjust(7)[:11] for f in F], 'by / worst 4 s windows')
    for g, R in groups:
        for r in R if len(sys.argv) < 4 or g.startswith('logs') else []: print(r['key'].ljust(24), *[f'{r[f]:7.1f}' for f in F], r['by'], r['worst'], 'begincast', r['begin'])
        R = [r for r in R if r['casts']]
        for lab, f in (('mean', st.mean), ('median', st.median)): print(f'{g[:15]} {lab} n={len(R)}'.ljust(24), *[f'{f([r[x] for r in R]):7.1f}' for x in F])
