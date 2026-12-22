"""health_table.py EVENTS.sqlite A_MS B_MS LETTERS PLAN : heals by the target's health, on self and others; damage taken; per side."""
import collections as C, json, sqlite3, statistics as st, sys
db, a, b, L, plan = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5].split(',')
side = {l: plan[i % len(plan)] for i, l in enumerate(L)}
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); B = dict(c.execute('select guid,name from bot')); H = C.defaultdict(list); T = C.defaultdict(list)
W = {322101: "Expel Harm", 77472: "Healing Wave", 22842: "Frenzied Regeneration", 474683: "Aessina's Renewal", 455179: "Elixir of Determination", 379: "Earth Shield", 414143: "Yu'lon's Grace", 396425: 'Well-Honed Instincts', 124507: 'Gift of the Ox', 382024: 'Earthliving'}
for g, k, p in c.execute("select guid,feature||'.'||type,payload from event where t between ? and ? and subsystem='Combat' and feature in ('heal','damage') and type in ('done','taken')", (a, b)):
    x = B.get(g, '')
    if x[-1:] not in side: continue
    d = json.loads(p); s = side[x[-1]]
    if k == 'heal.done' and d['spell'] in W:
        hp = d.get('target_hp_pct', 100 * d['target_hp'] / max(1, d['target_max_hp']))
        H[(x[:-1], W[d['spell']], 'self' if d['target'] == x else 'others', 'crit' if d['crit'] else 'normal', s)].append((hp, d['amount']))
    elif k == 'damage.taken': T[(x[:-1], s, d['source_entry'], d['spell'])].append((d['original'], d['damage'], d.get('damage_mult')))
for k, v in sorted(H.items()):
    bins = C.defaultdict(list)
    for hp, am in v: bins[min(4, int(hp // 20))].append(am)
    print(*k, len(v), 'median by health at the heal:', {f'{q * 20}-{q * 20 + 20}%': (len(z), round(st.median(z))) for q, z in sorted(bins.items())})
print('damage taken: median of taken over original, share of hits at 0.8 of the median')
for k, v in sorted(T.items(), key=str):
    v = [d / o for o, d, _ in v if o > 200]
    if len(v) > 30: m = st.median(v); print(*k, len(v), round(m, 3), 'quantiles', [round(q, 3) for q in st.quantiles(v, n=10)])
