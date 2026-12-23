"""health.py LOGS.pkl OURS.pkl: each member's health where a bellow's first damage lands and the lowest in it, and what heals and absorbs it had a second; per role."""
import sys, pickle, collections as C, statistics as S
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb'))
SP = {250: 'Blood', 65: 'Holy', 261: 'Subtlety', 71: 'Arms', 262: 'Elemental', 268: 'Brewmaster', 264: 'Restoration', 103: 'Feral', 260: 'Outlaw'}
BEL = (1234681, 1235125)
def rep(tag, dur, spec, hp, dmg, heal, absb, bell):
    # hp: g -> [(t, pct)]
    print(f'== {tag} {dur:.0f} s')
    for g, s in sorted(spec.items(), key=lambda x: x[1]):
        a, lo = [], []
        for b in bell:
            pre = [p for t, p in hp[g] if b - 2.5 <= t <= b + 0.05]; inn = [p for t, p in hp[g] if b < t <= b + 5]
            if pre: a.append(pre[-1])
            if inn: lo.append(min(inn))
        f = lambda v: ' '.join(f'{x:3.0f}' for x in v)
        print(f"  {s:11} dmg {dmg[g]/dur/1000:5.0f} k/s absorbed {absb[g]/dur/1000:5.0f} healed {heal[g]/dur/1000:5.0f} | below 50% {100*sum(1 for t,p in hp[g] if p<50)/max(len(hp[g]),1):3.0f}% of reads, med {S.median([p for t,p in hp[g]]) if hp[g] else 0:3.0f} | at bellow {f(a)} | lowest in {f(lo)}")
for r in L:
    hp = C.defaultdict(list); dmg = C.Counter(); heal = C.Counter(); ab = C.Counter(); mx = {}
    for k in ('cast', 'heal'):
        for e in r[k]:
            if e.get('maxHitPoints') and e.get('resourceActor') == 1 and e['sourceID'] in r['spec']: hp[e['sourceID']].append((e['t'], 100 * e['hitPoints'] / e['maxHitPoints'])); mx[e['sourceID']] = e['maxHitPoints']
            elif e.get('maxHitPoints') and e.get('resourceActor') == 2 and e.get('targetID') in r['spec']: hp[e['targetID']].append((e['t'], 100 * e['hitPoints'] / e['maxHitPoints']))
    for v in hp.values(): v.sort()
    for e in r['taken']: dmg[e['targetID']] += e.get('amount', 0) + e.get('absorbed', 0)
    for e in r['heal']:
        if e['type'] == 'absorbed': ab[e['targetID']] += e.get('amount', 0)
        else: heal[e['targetID']] += e.get('amount', 0)
    bell = [e['t'] for e in r['bcast'] if e['abilityGameID'] in BEL and e['type'] == 'cast']
    rep(r['run'], r['hi'] - r['lo'], r['spec'], hp, dmg, heal, ab, bell); print('   max', {r['spec'][g]: v for g, v in mx.items()})
for p in O:
    hp = C.defaultdict(list); dmg = C.Counter(); heal = C.Counter(); ab = C.Counter(); mx = {}; gid = {}
    for e in p['ev']:
        d = e[6]
        if e[3] == 'taken' and e[2] == 'damage': hp[e[1]] += [(e[0] - .001, 100 * d['hp'] / d['max_hp']), (e[0], 100 * max(d['hp'] - d['health_removed'] + d.get('own_absorbed', 0), 0) / d['max_hp'])]; mx[e[1]] = d['max_hp']; dmg[e[1]] += d['health_removed'] + d['absorbed']; ab[e[1]] += d['absorbed']
        elif e[2] == 'heal' and e[3] == 'done':
            for g, n in p['names'].items():
                if n == d['target']: heal[g] += d['effective']; hp[g].append((e[0], d['target_hp_pct']))
    for v in hp.values(): v.sort(key=lambda x: x[0])
    first = []
    for e in p['ev']:
        if e[3] == 'taken' and e[6]['spell'] in BEL and (not first or e[0] - first[-1] > 15): first.append(e[0])
    rep(f"{p['party']} {p['enc']} {p['res']}", p['dur'], {g: SP[v[2]] for g, v in p['mem'].items()}, hp, dmg, heal, ab, first); print('   max', {SP[p['mem'][g][2]]: v for g, v in mx.items()})
