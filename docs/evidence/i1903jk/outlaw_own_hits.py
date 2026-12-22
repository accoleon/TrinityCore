"""outlaw_own_hits.py EVENTS.sqlite A_MS B_MS LEFT : our Outlaws' normal hits over agility x versatility, divided by LEFT (the share armor
and Mystic Touch leave), beside outlaw_by_date.py's logged players (before mitigation, over agility x versatility)."""
import collections as C, json, sqlite3, statistics as st, sys
db, a, b, left = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), float(sys.argv[4])
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); H = C.defaultdict(list); V = []
for g, in c.execute("select guid from bot where name like 'Saed%'").fetchall():
    w = None
    for ty, p in c.execute("select type,payload from event where guid=? and t between ? and ? and feature='damage' and type in('white','done') order by t,rowid", (g, a, b)):
        d = json.loads(p)
        if ty == 'white':
            w = d['primary'] * (1 + d['vers_pct'] / 100); V.append((d['primary'], d['vers_pct'], d['ap'] / d['primary'] if d['hand'] == 'main' else 0))
            if d['hand'] == 'main' and d['outcome'] == 'normal': H['main hand swing'].append(d['original'] / left / w)
        elif w and not d['crit'] and d['spell'] in (86392, 193315, 2098): H[{86392: 'Main Gauche', 193315: 'Sinister Strike', 2098: 'Dispatch'}[d['spell']]].append((d['amount'] + (d.get('absorbed') or 0)) / left / w)
print('agility %.0f versatility %.1f%%' % (st.median(x[0] for x in V), st.median(x[1] for x in V)))
for k, v in H.items(): print(k, len(v), 'median %.2f' % st.median(v), 'quartiles %.2f %.2f' % tuple(st.quantiles(v, n=4)[::2]))
