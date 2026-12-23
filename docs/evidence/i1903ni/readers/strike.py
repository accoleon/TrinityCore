"""strike.py OURS.pkl: the first hit of each bellow as the timeline spread it (the cast's damage over its hits) and as its direct hit, beside what landed (health and absorbs), % of maximum health."""
import sys, pickle, re, bisect, collections as C, statistics as S
O = pickle.load(open(sys.argv[1], 'rb')); R = C.defaultdict(list)
for p in O:
    ng = {n: g for g, n in p['names'].items()}; mx = {ng[e[6]['target']]: e[6]['target_max_hp'] for e in p['ev'] if e[3] == 'done' and e[6].get('target') in ng and e[6].get('target_max_hp')}
    rows = [e if len(e) == 7 else (e[0], 0, '', e[1], 0, 0, e[2]) for e in (p['extra'] if isinstance(p['extra'], list) else [])]
    for e in rows:
        if e[3] != 'entry' or e[6].get('spell') not in (1234681, 1235125) or e[6].get('source') != 'cast_bar': continue
        for part in e[6]['targets'].split(';'):
            m = re.match(r'\s*(\S+) share 1.00 impact_ms (\d+) hit (\d+) total (\d+) hits ([\d.]+)', part)
            if not m or m[1] not in ng or ng[m[1]] not in mx or p['mem'][ng[m[1]]][1] == 'tank': continue
            g = ng[m[1]]; land = e[0] + int(m[2]) / 1000
            got = [x[6]['health_removed'] + x[6]['absorbed'] for x in p['ev'] if x[3] == 'taken' and x[1] == g and x[6]['spell'] == e[6]['spell'] and abs(x[0] - land) < .7]
            if got: R[p['party'][0], e[6]['spell'], round(land)].append((100 * int(m[4]) / float(m[5]) / mx[g], 100 * int(m[3]) / mx[g], 100 * max(got) / mx[g]))
G = C.defaultdict(list)
for (side, spell, _), v in R.items(): G[side, spell] += v
for k, v in sorted(G.items()): print(k, 'members', len(v), 'median first hit: spread', round(S.median(x[0] for x in v)), 'direct', round(S.median(x[1] for x in v)), 'landed', round(S.median(x[2] for x in v)), '| median error', round(S.median(abs(x[0] - x[2]) for x in v)), '>', round(S.median(abs(x[1] - x[2]) for x in v)))
