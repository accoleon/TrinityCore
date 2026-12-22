"""open_counts.py EVENTS.sqlite A_MS B_MS LETTERS PLAN : per side, a minute: tracked auras (applications, uptime), hits, sizes and casts of the spells the open entries touch."""
import collections as C, json, sqlite3, statistics as st, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
NM = {i: r.get("Name") for i, r in wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS").by_id.items()}
db, a, b, L, plan = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5].split(',')
side = {l: plan[i % len(plan)] for i, l in enumerate(L)}; n = C.Counter(side.values()); m = (b - a) / 6e4
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); B = dict(c.execute('select guid,name from bot')); T = C.defaultdict(lambda: C.defaultdict(list)); up = C.defaultdict(lambda: C.defaultdict(float)); op = {}
for t, g, k, p in c.execute("select t,guid,feature||'.'||type,payload from event where t between ? and ? and subsystem='Combat' and feature in ('damage','heal','metrics','rotation') and type in ('done','aura','cast_verified','cast_unverified') order by t", (a, b)):
    x = B.get(g, '')
    if x[-1:] not in side: continue
    d = json.loads(p); s = side[x[-1]]; w = x[:-1]
    if k == 'metrics.aura':
        if d['what'] == 'apply': T[(w, 'aura', d['spell'])][s].append(0); op[(g, d['spell'])] = t
        elif (g, d['spell']) in op: up[(w, d['spell'])][s] += t - op.pop((g, d['spell']))
    elif k in ('damage.done', 'heal.done'): T[(w, k[:-5] + (' crit' if d['crit'] else ''), d['spell'])][s].append(d['amount'])
    else: T[(w, 'cast', d['spell'])][s].append(0)
for k in sorted(T):
    v = T[k]; r = {s: round(len(v[s]) / n[s] / m, 2) for s in sorted(n)}
    if max(r.values()) < .15: continue
    print(*k, NM.get(k[2]), 'a minute', r, *(['median', {s: round(st.median(v[s])) for s in sorted(n) if len(v[s]) > 7}] if k[1][:4] in ('dama', 'heal') else []), *(['uptime', {s: round(up[(k[0], k[2])][s] / n[s] / (b - a), 2) for s in sorted(n)}] if k[1] == 'aura' else []))
