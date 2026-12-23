"""dispel.py LOGS.pkl OURS.pkl: the lowest member's health as the healer casts its dispel during The Hoardmonger, logged runs beside ours."""
import sys, pickle, bisect, collections as C, statistics as S
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb'))
def low(hp, t):
    v = []
    for s in hp.values():
        i = bisect.bisect_right(s, (t, 999)) - 1
        if i >= 0 and t - s[i][0] <= 4: v.append(s[i][1])
    return min(v) if len(v) >= 3 else None
def show(tag, v):
    v = sorted(x for x in v if x is not None); print(tag, 'dispels', len(v), 'lowest member: median', round(S.median(v)) if v else '-', 'below 50 %:', sum(x < 50 for x in v), v and [round(x) for x in v[:12]])
al = []
for r in L:
    hp = C.defaultdict(list)
    for k in ('cast', 'heal'):
        for e in r[k]:
            if e.get('maxHitPoints') and e.get('resourceActor') in (1, 2):
                g = e['sourceID'] if e['resourceActor'] == 1 else e.get('targetID')
                if g in r['spec']: hp[g].append((e['t'], 100 * e['hitPoints'] / e['maxHitPoints']))
    for v in hp.values(): v.sort()
    nm = lambda i: r['ab'].get(i) if isinstance(r['ab'].get(i), str) else (r['ab'].get(i) or {}).get('name', '')
    v = [low(hp, e['t'] - .05) for e in r['cast'] if e['type'] == 'cast' and nm(e['abilityGameID']) in ('Cleanse', 'Purify Spirit')]; al += v; show('log ' + str(r['run']), v)
show('logs together', al)
for side in 'bac':
    v = []
    for p in O:
        if p['party'][0] != side: continue
        hp = C.defaultdict(list); heal = [g for g, x in p['mem'].items() if x[1] == 'healer'][0]
        for e in p['ev']:
            if e[1] == heal and e[3] == 'projection': hp[e[6]['member']].append((e[0], e[6]['now_pct']))
        v += [low(hp, e[0]) for e in p['ev'] if e[1] == heal and e[3] == 'dispel_cast']
    show('ours ' + side, v)
