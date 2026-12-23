"""touches.py LOGS.pkl OURS.pkl: every mushroom touched (Toxic Spores applied, stacked or refreshed) by the time since the last Spoiled Supplies, the toucher's role and its health; and Putrid Bursts."""
import sys, pickle, bisect, collections as C, statistics as S
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb')); TANK = {'Guardian', 'Brewmaster', 'Blood'}; HEAL = {'Holy', 'Restoration'}
def hpat(s, t):
    i = bisect.bisect_right(s, (t, 999)) - 1; return s[i][1] if i >= 0 and t - s[i][0] <= 4 else None
def show(tag, rows, dur, bursts):
    n = len(rows); b = C.Counter(min(int(r[0] // 4) * 4, 36) for r in rows if r[0] is not None); role = C.Counter(r[1] for r in rows); h = sorted(r[2] for r in rows if r[2] is not None)
    print(f"{tag:14} touches/min {60*n/dur:4.1f} | since supplies s", ' '.join(f'{k}-{k+4}:{100*b[k]//max(n,1)}%' for k in range(0, 40, 4)), '|', ' '.join(f'{k} {100*v//n}%' for k, v in role.most_common()), '| health', f'q1 {h[len(h)//4]:.0f} median {S.median(h):.0f} below 50: {100*sum(x<50 for x in h)//len(h)}%' if h else '-', '| burst hits/min', f'{60*bursts/dur:.1f}')
al = []; D = 0; BU = 0
for r in L:
    sup = []
    for e in sorted(r['taken'], key=lambda e: e['t']):
        if e['abilityGameID'] == 1234734 and (not sup or e['t'] - sup[-1] > 20): sup.append(e['t'])
    hp = C.defaultdict(list)
    for k in ('cast', 'heal'):
        for e in r[k]:
            if e.get('maxHitPoints') and e.get('resourceActor') in (1, 2): hp[e['sourceID'] if e['resourceActor'] == 1 else e.get('targetID')].append((e['t'], 100 * e['hitPoints'] / e['maxHitPoints']))
    for v in hp.values(): v.sort()
    rows = []
    for e in r['debuff']:
        if e['abilityGameID'] == 1234846 and e['type'] in ('applydebuff', 'applydebuffstack', 'refreshdebuff') and e['targetID'] in r['spec']:
            s = r['spec'][e['targetID']]; i = bisect.bisect_right(sup, e['t']) - 1
            rows.append((e['t'] - sup[i] if i >= 0 else None, 'tank' if s in TANK else 'healer' if s in HEAL else 'damage', hpat(hp[e['targetID']], e['t'] - .05)))
    bu = sum(1 for e in r['taken'] if e['abilityGameID'] == 1245593)
    if rows: show('log ' + str(r['run']), rows, r['hi'] - r['lo'], bu); al += rows; D += r['hi'] - r['lo']; BU += bu
show('logs together', al, D, BU)
G = C.defaultdict(lambda: [[], 0, 0])
for p in O:
    healer = [g for g, v in p['mem'].items() if v[1] == 'healer'][0]; ng = {n: g for g, n in p['names'].items()}; hp = C.defaultdict(list); sup = []; last = {}; rows = []; bu = 0
    for e in p['ev']:
        if e[1] == healer and e[3] == 'projection': hp[ng[e[6]['member']]].append((e[0], e[6]['now_pct']))
        if e[3] == 'taken' and e[6]['spell'] == 1234734 and (not sup or e[0] - sup[-1] > 20): sup.append(e[0])
        if e[3] == 'taken' and e[6]['spell'] == 1245593: bu += 1
        if (e[2], e[3]) == ('encounter', 'soak') and e[6].get('result') in ('landed', 'touched', 'soaked') or (e[2], e[3]) == ('dispel', 'applied') and e[6]['aura'] == 1234846:
            if e[2] == 'dispel':
                i = bisect.bisect_right(sup, e[0]) - 1; r = p['mem'][e[1]][1]; rows.append((e[0] - sup[i] if i >= 0 else None, {'dps': 'damage'}.get(r, r), hpat(hp[e[1]], e[0] - .05)))
    show(f"{p['party']} {p['enc']}", rows, p['dur'], bu); g = G[p['party'][0]]; g[0] += rows; g[1] += p['dur']; g[2] += bu
for k, g in G.items(): show('together ' + k, *g)
