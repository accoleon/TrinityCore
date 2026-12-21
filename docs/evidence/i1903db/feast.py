import sqlite3, json, sys, collections, statistics as st
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
# bot -> instance id via encounter? use map instance from cast rows; hits keyed by source_guid low + bot
casts = collections.defaultdict(list)
for t, guid, typ, p in c.execute("select t, guid, type, payload from event where run_id=? and subsystem='Combat' and feature='timeline' and type in ('enemy_cast','enemy_cast_begin') and payload like '%\"caster_entry\":245855%'", (run,)):
    j = json.loads(p)
    casts[(j['instance_id'], j['caster_guid'], j['spell'], typ)].append((t, guid))
# casts are logged once per instance? check duplicates
dup = collections.Counter()
for k, v in casts.items():
    ts = sorted(set(t for t, g in v))
    dup[len(v) == len(ts)] += 1
print('cast rows unique per t:', dict(dup))
feast = {k: sorted(set(t for t, g in v)) for k, v in casts.items() if k[2] == 1238687 and k[3] == 'enemy_cast'}
summ = {k: sorted(set(t for t, g in v)) for k, v in casts.items() if k[2] == 1238760 and k[3] == 'enemy_cast'}
hits = collections.defaultdict(list)
for t, guid, p in c.execute("select t, guid, payload from event where run_id=? and subsystem='Combat' and feature='damage' and type='taken' and payload like '%\"spell\":1238725%'", (run,)):
    j = json.loads(p)
    hits[j['source_guid']].append((t, guid, j['damage'] + j['absorbed']))
print('spirits (source_guid) with hits', len(hits))
rows = []
for sg, hs in hits.items():
    hs.sort()
    # split into channels: gap > 2500 ms
    ch = [[hs[0]]]
    for h in hs[1:]:
        if h[0] - ch[-1][-1][0] > 2500: ch.append([h])
        else: ch[-1].append(h)
    for k in ch:
        ticks = collections.Counter(round((h[0]-k[0][0])/1000) for h in k)
        rows.append((sg, len(k), len(set(h[1] for h in k)), len(ticks), (k[-1][0]-k[0][0])/1000, st.median(h[2] for h in k)))
print('channels', len(rows), 'spirits', len(hits))
print('hits/channel median', st.median(r[1] for r in rows), 'targets/channel', st.median(r[2] for r in rows), 'ticks', st.median(r[3] for r in rows), 'span s', st.median(r[4] for r in rows), 'hit', st.median(r[5] for r in rows))
print('channels per spirit', sorted(collections.Counter(r[0] for r in rows).values()))
print('hits per spirit', sorted(len(v) for v in hits.values()))
print('feast casts per (instance,caster_guid)', sorted(len(v) for v in feast.values()))
print('summon casts per', sorted(len(v) for v in summ.values()))
# intervals between feast casts per spirit
iv = []
for v in feast.values():
    iv += [(b-a)/1000 for a, b in zip(v, v[1:])]
iv.sort(); print('feast intervals s (n=%d) median %.1f p10 %.1f p90 %.1f' % (len(iv), st.median(iv), iv[len(iv)//10], iv[9*len(iv)//10]))
