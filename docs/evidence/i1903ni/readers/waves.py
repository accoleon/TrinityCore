"""waves.py LOGS.pkl OURS.pkl: whom the three throws of each of the three waves of Spoiled Supplies strike: hits per member and set, repeats from wave to wave."""
import sys, pickle, collections as C
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb')); T = 1234734
SP = {250: 'Blood', 65: 'Holy', 261: 'Subtlety', 71: 'Arms', 262: 'Elemental', 268: 'Brew', 264: 'Resto', 103: 'Feral', 260: 'Outlaw'}
def run(tag, casts, hits, members, out, verbose):
    for c in casts:
        h = [x for x in hits if c <= x[0] <= c + 9]
        if len(h) < 3: continue
        n = C.Counter(x[1] for x in h)
        for m in members: out['permember', n[m]] += 1
        out['sets', 0] += 1; out['size', len(h)] += 1
        if verbose: print(f'  {tag} {c:6.1f}', ' '.join(f'{x[0]-c:.1f}{members[x[1]][:4]}({x[2]//1000}k)' for x in h))
o = C.Counter()
for r in L:
    cs = [e['t'] for e in r['bcast'] if e['abilityGameID'] == 1234233 and e['type'] == 'cast']
    h = [(e['t'], e['targetID'], e.get('amount', 0) + e.get('absorbed', 0)) for e in r['taken'] if e['abilityGameID'] == T and e['targetID'] in r['spec']]
    print(r['run']); run(r['run'][-3:], cs, h, r['spec'], o, True)
print('logs', sorted(o.items()))
o = C.Counter()
for p in O:
    cs = [e[0] for e in p['ev'] + p['extra'] if e[3] == 'raid_cooldown_cast' and e[6].get('spell') == 1234233]
    h = [(e[0], e[1], e[6]['health_removed'] + e[6]['absorbed']) for e in p['ev'] if e[3] == 'taken' and e[6]['spell'] == T]
    if not cs:
        t = -99
        for x in h:
            if x[0] - t > 12: t = x[0]; cs.append(t - 1.3)
    M = {g: SP.get(v[2], str(v[2])) for g, v in p['mem'].items()}
    print(p['party'], p['enc'], p['res']); run(p['party'], cs, h, M, o, p['party'][0] == 'b')
print('ours', sorted(o.items()))
