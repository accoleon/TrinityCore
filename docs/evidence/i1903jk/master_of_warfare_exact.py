"""Master of Warfare 1269314 in the reference: the rolls made between the end of one upgrade 1269391 and the start of the next.
REF.pkl (i1903jl ref_den.pkl) BUFFS.json (wcl-ref events --ability 1269391 --json)"""
import pickle, json, sys, collections as C
r = next(x for x in pickle.load(open(sys.argv[1], 'rb')) if x['label'].startswith('Rq8v') and x['spec'] == 'Warrior-Arms')
ev = json.load(open(sys.argv[2]))['kills'][0]['events']
on = [e['t_s'] for e in ev if e['type'] == 'applybuff']; off = [e['t_s'] for e in ev if e['type'] == 'removebuff']
hits = C.defaultdict(list)
for d in sorted(r['dmg']): 
    if not hits[d[1]] or d[0] - hits[d[1]][-1] >= .3: hits[d[1]].append(d[0])
shift = min((sum(min(abs(a - h - s / 100) for h in hits[1269383]) for a in off), s / 100) for s in range(-2500, 2500, 5))[1] if False else None
# both clocks start at the pull; the offset is the median distance from an upgrade's end to the nearest Heroic Strike hit
best = max(range(-300, 301), key=lambda s: sum(any(abs(a - h - s / 10) < .12 for h in hits[1269383]) for a in off)); s = best / 10
print('clock offset', s, 'ends with a Heroic Strike', sum(any(abs(a - h - s) < .25 for h in hits[1269383]) for a in off), 'of', len(off))
sets = {'Mortal Strike, Overpower, Execute hits': (12294, 7384, 260798), 'and Slam': (12294, 7384, 260798, 1464), 'and Rend 772, Impending Victory 202168': (12294, 7384, 260798, 1464, 772, 202168)}
# the hit that comes with each upgrade
c = C.Counter()
for a in on:
    near = [(abs(a - h - s), k) for k, v in hits.items() for h in v if abs(a - h - s) < .06]
    c[min(near)[1] if near else None] += 1
print('nearest hit within 60 ms of an upgrade', c.most_common(9))
for name, ids in sets.items():
    t = sorted(h + s for i in ids for h in hits[i]); gaps = C.Counter(); last = 0
    for a, b in zip(on, off):
        gaps[sum(last + .02 < x <= a + .06 for x in t)] += 1; last = b
    n = sum(gaps.values()); rolls = sum(k * v for k, v in gaps.items())
    haz = {k: '%d/%d' % (gaps[k], sum(v for j, v in gaps.items() if j >= k)) for k in range(0, 13)}
    print(name, ': rolls while down', rolls, 'upgrades', n, 'chance %.3f' % (n / rolls)); print('   upgrades / still waiting, by roll number', haz)
    lo = max((sum(__import__('math').log(max(1e-9, min(1, C_ * k / 1e4) if True else 0)) * v + v * sum(__import__('math').log(max(1e-9, 1 - min(1, C_ * j / 1e4))) for j in range(1, k)) for k, v in gaps.items() if k > 0), C_ / 1e4) for C_ in range(100, 1200, 4))
    print('   best pseudo-random step %.4f' % lo[1])
