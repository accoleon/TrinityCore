import sqlite3, json, sys
f, name = sys.argv[1], sys.argv[2]
enc = int(sys.argv[3]) if len(sys.argv) > 3 else 1
c = sqlite3.connect(f"file:{f}?mode=ro", uri=True)
o, e = c.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
g = [r[0] for r in c.execute("select guid from bot where name like ?", (name + '%',))]
rows = c.execute(f"select t,feature,type,payload from event where guid in ({','.join(map(str,g))}) and t between ? and ? and ((feature='metrics' and type='spellhit') or (feature='rotation' and type like 'cast%') or feature='avoid' or feature='encounter') order by t", (o, e)).fetchall()
casts = []
cur = None
for t, feat, typ, p in rows:
    d = json.loads(p)
    sp = str(d.get('spell', ''))
    if typ == 'spellhit' and sp in ('47666', '47750'):
        if cur: cur['bolts'].append((t - cur['t'], sp, d.get('amount')))
        continue
    if typ in ('cast_verified', 'cast_unverified') or (typ == 'cast' and d.get('what') in ('face_hold',)):
        if sp.startswith('47540'):
            cur = {'t': t, 'bolts': [], 'next': None}
            casts.append(cur)
            continue
        if cur and cur['next'] is None and typ != 'spellhit':
            cur['next'] = (t - cur['t'], typ, sp, d.get('what'))
    if feat in ('avoid', 'encounter') and cur and cur['next'] is None and t - cur['t'] < 2500:
        cur.setdefault('moves', []).append((t - cur['t'], feat, typ))
tot = 0
for x in casts:
    tot += len(x['bolts'])
    print((x['t'] - o) / 1000, len(x['bolts']), [b[0] for b in x['bolts']], 'next', x['next'], x.get('moves', ''))
print('casts', len(casts), 'bolts', tot)
dmg = [x for x in casts if x['bolts'] and x['bolts'][0][1] == '47666']
heal = [x for x in casts if x['bolts'] and x['bolts'][0][1] == '47750']
for lbl, L in (('damage', dmg), ('heal', heal)):
    nb = [len([b for b in x['bolts']]) for x in L]
    amts = [b[2] for x in L for b in x['bolts'] if b[2] is not None]
    if L:
        from collections import Counter
        print(lbl, 'casts', len(L), 'bolts', sum(nb), 'per cast %.2f' % (sum(nb) / len(L)), 'dist', sorted(Counter(nb).items()), 'amount/bolt %.0f' % (sum(amts) / max(1, len(amts))), 'amount/cast %.0f' % (sum(amts) / len(L)))
        pos = {}
        for x in L:
            for i, b in enumerate(x['bolts'][:4]):
                pos.setdefault(i, []).append(b[2])
        print('  mean by bolt position:', {i + 1: round(sum(v) / len(v)) for i, v in pos.items()})
print('no-bolt casts', len([x for x in casts if not x['bolts']]))
