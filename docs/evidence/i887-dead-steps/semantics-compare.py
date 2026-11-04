import sys, collections
idx = {}
gopos = {}
for line in open('../logs/worldserver/i887-index-dump.tsv'):
    k, e, n, u, ph = line.rstrip('\n').split('\t')
    if k == 'gopos': gopos[int(e)] = int(n); continue
    idx[(k, int(e))] = (int(n), int(u), ph)
sql = {}
for f in ('creature', 'gameobject', 'trigger'):
    for i, line in enumerate(open(f'sql-{f}.tsv')):
        if i == 0: continue
        k, e, n, u, ph = line.rstrip('\n').split('\t')
        sql[(k, int(e))] = (int(n), int(u) if u != 'NULL' else 0, ph)
refs = []
for i, line in enumerate(open('guide-refs.tsv')):
    if i == 0: continue
    k, e = line.split('\t'); refs.append((k, int(e)))
tot = collections.Counter(); ok = collections.Counter(); bad = collections.defaultdict(list)
for k, e in refs:
    a = sql.get((k, e), (0, 0, '')); b = idx.get((k, e), (0, 0, ''))
    if k == 'trigger':
        same = a[2] == b[2] if (a[0] or b[0]) else True
    else:
        same = a[0] == b[0] and a[1] == b[1] and (not (a[0] and not a[1]) or a[2] == b[2])
        if k == 'gameobject': same = same and gopos.get(e, 0) == a[0]
    tot[k] += 1
    if same: ok[k] += 1
    else: bad[k].append((e, a, b))
for k in tot:
    print(f'{k}: {ok[k]}/{tot[k]} match')
    for e, a, b in bad[k][:50]:
        print(f'  MISMATCH {k} {e}: sql spawns={a[0]} unphased={a[1]} phases/triggers={a[2]!r}  index spawns={b[0]} unphased={b[1]} phases/triggers={b[2]!r}')
print('total:', sum(ok.values()), '/', sum(tot.values()))
