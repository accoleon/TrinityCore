#!/usr/bin/env python3
"""dps.py EVENTS.sqlite START_MS SECONDS SIMDIR [spec] [targets, 0 = all] [copy letters]: staged lone copies (mkstage.py names) against SimulationCraft: damage a
second per target count, then per spell: damage a second, hits a minute, mean hit (critical strikes included), casts a minute."""
import collections as C, json, re, sqlite3, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
db, a, secs, sim = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
only = sys.argv[5] if len(sys.argv) > 5 else ''; onlyn = int(sys.argv[6]) if len(sys.argv) > 6 else 0
letters = sys.argv[7] if len(sys.argv) > 7 else 'abcdefgh'
SN = wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS")
nm = lambda i: 'Melee' if i == 0 else (SN.id(i).get("Name") if SN.id(i) else '?')
N = dict(a=1, c=3, f=6, j=10); P = {'Tethou': 'subtlety', 'Gouglor': 'elemental'}
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); bots = {}
for g, n in c.execute("select guid,name from bot"):
    m = re.match(r'(Tethou|Gouglor)([acfj])([a-h])$', n)
    if m and m[3] in letters: bots[g] = (P[m[1]], N[m[2]])
D = C.defaultdict(lambda: C.defaultdict(lambda: [0, 0, 0, 0, 0])); casts = C.defaultdict(C.Counter); tot = C.Counter(); per = C.Counter()
for g, k, p in c.execute("select guid,subsystem||'.'||feature||'.'||type,payload from event where t between ? and ? and subsystem='Combat' and feature in ('damage','rotation')", (a, a + secs * 1000)):
    if g not in bots: continue
    b = bots[g]; d = json.loads(p)
    if k == 'Combat.damage.done':
        x = D[b][(d['spell'], d.get('source_entry') or 0)]; x[0] += d['amount']; x[1] += 1; tot[b] += d['amount']; per[g] += d['amount']
        if not d.get('crit'): x[2] += d['amount']; x[3] += 1
    elif k in ('Combat.rotation.cast_verified', 'Combat.rotation.cast_unverified'): casts[b][d['spell']] += 1
best = C.Counter()
for g, n in per.items(): best[bots[g]] = max(best[bots[g]], n)
copies = C.Counter(bots[g] for g, n in per.items() if n > best[bots[g]] / 5)  # an idle copy's leftovers are no copy
for b in sorted(copies):
    J = json.load(open(f'{sim}/{b[0]}-{b[1]}.json'))['sim']; pl = J['players'][0]; dps = pl['collected_data']['dps']['mean']; T = J['options']['max_time']
    print(f"{b[0]} {b[1]}: ours {tot[b]/copies[b]/secs/1e3:.0f}k SimulationCraft {dps/1e3:.0f}k ratio {tot[b]/copies[b]/secs/dps:.2f} ({copies[b]} copies)")
    if not only or b[0] != only or (onlyn and b[1] != onlyn): continue
    S = {}
    def walk(stats, own=''):
        for s in stats:
            r = s.get('direct_results', {}); t = s.get('tick_results', {}); h = r.get('hit', {}); th = t.get('hit', {})
            cnt = sum(v['count']['mean'] if isinstance(v.get('count'), dict) else v.get('count', 0) for q in (r, t) for kk, v in q.items() if kk in ('hit', 'crit', 'glance'))
            av = h.get('avg', {}); av = av.get('mean', 0) if isinstance(av, dict) else av
            if not av: av = th.get('avg', {}); av = av.get('mean', 0) if isinstance(av, dict) else av
            S.setdefault((s.get('id', 0) if s.get('id') or 1 else 0, own + s['name']), [s.get('portion_aps', {}).get('mean', 0) if isinstance(s.get('portion_aps'), dict) else 0, cnt / T * 60, (s.get('portion_aps', {}).get('mean', 0) * 60 / (cnt / T * 60) if cnt and isinstance(s.get('portion_aps'), dict) else 0), s.get('num_executes', {}).get('mean', 0) / T * 60])
            walk(s.get('children', []), own)
    walk(pl['stats'])
    for pet, st in (pl.get('stats_pets') or {}).items(): walk(st, pet + ':')
    print(f"  {'spell':46}{'k/s':>8}{'hits/m':>8}{'hit':>9}{'casts':>7}")
    rows = [(v[0] / copies[b] / secs, 'ours', k[0], nm(k[0]) + (f' <{k[1]}>' if k[1] else ''), v[1] / copies[b] / secs * 60, v[0] / max(1, v[1]), casts[b].get(k[0], 0) / copies[b] / secs * 60) for k, v in D[b].items()]
    for s, n in casts[b].items():
        if (s, 0) not in D[b]: rows.append((0, 'ours', s, nm(s), 0, 0, n / copies[b] / secs * 60))
    rows += [(v[0], 'sim', k[0], k[1], v[1], v[2], v[3]) for k, v in S.items()]
    for side in ('ours', 'sim'):
        print('  --', side)
        for d, s, i, n, h, av, ca in sorted((r for r in rows if r[1] == side and (r[0] > 300 or r[6] > .3)), key=lambda r: -r[0]): print(f"  {str(i) + ' ' + n:46.46}{d/1e3:8.1f}{h:8.1f}{av/1e3:9.1f}{ca:7.1f}")
