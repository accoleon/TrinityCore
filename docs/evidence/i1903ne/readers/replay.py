"""replay.py WORK PROJECT GUIDE: over the recorded keys (WORK/pk/*.pkl of i1903mj's mj.py) the carries the guide names, what the projection says of each with the model the party
had learned by then, and the seconds it saves. PROJECT: the program of project.cpp. Rows: the incoming rates of bot_gather_incoming at +24, scaled by level."""
import pickle, os, re, subprocess, sys, collections as C
W, X, G = sys.argv[1:4]
g = open(G).read(); route = {'blood': {}, 'guide': {}}; into = {}
for rt, n, sp, b in re.findall(r'^route keystone(/blood)? (\d+) spawn ([\d,]+)(?: into (\d+))?', g, re.M):
    for s in sp.split(','): route['blood' if rt else 'guide'][int(s)] = int(n)
    if b: into[('blood' if rt else 'guide', int(n))] = int(b)
ROW = {241808: (122700, 0, 0), 241809: (37504, 0, 0), 241812: (311647, 310558, 3105580), 241813: (87965, 17949, 418000), 241814: (49563, 0, 313000), 241872: (95172, 0, 0),
       241874: (72013, 1395, 96000), 244100: (203537, 132512, 1325120), 245139: (28319, 0, 242000), 245145: (117140, 0, 0), 245190: (92960, 0, 0), 246404: (192633, 240211, 2402110)}
NAME = {241812: 'The Hoardmonger', 244100: 'Sentinel of Winter', 246404: 'Nalorakk'}
BHP = {20: {241812: 135.3e6, 244100: 121.8e6, 246404: 125.3e6}, 24: {241812: 198.2e6, 244100: 178.4e6, 246404: 183.4e6}}
KIT = {'Blood': (.55, .22, .28, .02, 0, 1.15), 'Brewmaster': (1.6, .33, .3, .041, 0, .58)}; SP = {'Holy': 1.22, 'Restoration': .99}
POOL = {'Blood': 1.64e6, 'Brewmaster': 1.4646e6}
# tank pools without cooldowns; the healer's and dealers' are the middle ones of the recorded `damage taken` rows
cases = []; info = {}
for f in sorted(os.listdir(W + '/pk')):
    P = pickle.load(open(f'{W}/pk/{f}', 'rb')); tank = next(r for r in P['mem'].values() if r in KIT); healer = next(r for r in P['mem'].values() if r in SP)
    rt = 'blood' if tank == 'Blood' else 'guide'; sc = 1.1 ** (P['lv'] - 24)   # the level's damage
    guid = {}; hits = C.defaultdict(list); die = {}; dam = C.Counter(); ent = {}
    for e in P['ev']:
        d = e[4]
        if (e[2], e[3]) == ('pull', 'engaged') and d.get('spawn_id'): guid[d['guid']] = d['spawn_id']
        if (e[2], e[3]) == ('damage', 'done'):
            hits[d['target_guid']].append(e[0]); dam[d['target_guid']] += d['amount']; ent[d['target_guid']] = d['target_entry']
            if d.get('killed'): die[d['target_guid']] = e[0]
    learned = [(e[0], e[4]) for e in P['ev'] if (e[2], e[3]) == ('pull', 'capacity') and e[4].get('result') == 'learn']
    decided = [(e[0], e[4]) for e in P['ev'] if (e[2], e[3]) == ('pull', 'capacity') and e[4].get('result') == 'decide']
    done = set()
    for n, a, b, res, h, i in P['enc']:
        boss = next(k for k, v in NAME.items() if v == n)
        if boss in done: continue
        done.add(boss)
        pulls = [k[1] for k, v in into.items() if k[0] == rt and v == boss]
        pack = [x for x, s in guid.items() if route[rt].get(s) in pulls and hits[x]]
        if not pack: info[(P['s'], boss)] = None; continue
        t0 = min(hits[x][0] for x in pack); t1 = max(die.get(x, hits[x][-1]) for x in pack)
        m = [x for t, x in learned if t < a]; m = m[-1] if m else learned[0][1]; d1 = [x['d1'] for t, x in decided if t < a][-1] * m['damage_mult'] / next(x['damage_mult'] for t, x in reversed(decided) if t < a)
        # the seconds in which nothing but the carried creatures was fought
        mine = sorted((hits[x][0], die.get(x, hits[x][-1])) for x in pack)
        other = sorted((hits[x][0], die.get(x, hits[x][-1])) for x in hits if x not in pack and hits[x][-1] < a + 1)
        excl = sum(1 for k in range(int(t0 * 2), int(t1 * 2)) if any(p <= k / 2 <= q for p, q in mine) and not any(p <= k / 2 <= q for p, q in other)) / 2
        k = KIT[tank]; ts = [(dam[x], ent[x], *[v * sc for v in ROW[ent[x]]], 0) for x in pack] + [(BHP[P['lv']][boss], boss, *[v * sc for v in ROW[boss]], 1)]
        label = f"{P['s']}/{boss}"
        cases.append(' '.join(map(str, [label, POOL[tank], .965e6, 1.0e6, d1, m['aoe_exp'], 0, m['party_heal'], m['other_own'], m['other_reach'], SP[healer], k[0], m['tank_reach'], m['tank_heal_taken'], k[3], k[4], k[5], len(ts)] + [y for t in ts for y in t])))
        nan = [e[0] for e in P['ev'] if (e[2], e[3]) == ('damage', 'done') and e[4]['target'] == 'Loa Speaker Nanea' and e[0] < a and e[4]['amount'] > 3e4] if boss == 246404 else []
        info[(P['s'], boss)] = dict(lv=P['lv'], t0=t0, t1=t1, a=a, b=b, res=res, excl=excl, pack=C.Counter(ent[x] for x in pack), beaten=max(nan) if nan else None)
out = subprocess.run([X], input='\n'.join(cases) + '\n', text=True, capture_output=True, check=True).stdout
proj = {l.split()[0]: [float(x) for x in l.split()[1:]] for l in out.splitlines()}
ch = lambda d: 100 * (1 - 2.718281828 ** -d)
print("limits: 32 % for the chance of a death the pack adds, 32 % for the tank's whole chance while the pack lives beside the boss")
print(f"{'key':7s} {'boss':19s} {'creatures':34s} | pack fought, boss pulled at s | pack alone | pack beside the boss: dead after, chance | boss alone, same s | added | tank | taken | boss alone to its death: chance | boss dead: alone, with | only the pack fought s | fetch s | saved s")
tot = C.Counter()
for (s, boss), d in info.items():
    if not d: print(f"{s:7s} {NAME[boss]:19s} no route pull of this party's route is carried into it"); continue
    p = proj[f'{s}/{boss}']; take = p[15] > 0
    # the walk with the pack beyond the walk the party makes to the boss anyway: none at the two whose pack stands on the way; Nalorakk's pack is fetched, 173 yd there and 128 yd to its stand,
    # less the 22 s in which he cannot be attacked after Loa Speaker Nanea is beaten
    fetch = max(0.0, 173 / 7 + 4 + 173 / 7 + 5 - 22) if boss == 246404 else 5 + 27 if boss == 244100 else 5
    # the boss is hit less while the pack lives, the projection's cleave the other way round: counted only as a loss
    slower = max(0.0, p[9] - p[12])
    saved = d['excl'] - fetch - slower
    if take and saved > 0: tot[s] += saved
    print(f"{s} +{d['lv']} {NAME[boss]:19s} {' '.join(f'{n}x{e}' for e, n in d['pack'].items()):34s} | {d['t0']:.0f}..{d['t1']:.0f}, {d['a']:.0f} | {p[0]:.0f} s {ch(p[1]):.0f} % | {p[3]:.0f} s {ch(p[4]):.0f} % | {ch(p[7]):.0f} % | {100*p[16]:.0f} % | {ch(p[5]):.0f} % | {'yes' if take else 'NO'} | {ch(p[13]):.0f} % | {p[12]:.0f}, {p[9]:.0f} | {d['excl']:.0f} | {fetch:.0f} | {saved:.0f}")
print('saved per key (estimate, taken carries only):', {k: round(v) for k, v in tot.items()})
