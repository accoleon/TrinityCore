"""totems.py RETAIL.json DB:RUN SUFFIX..: Volatile Totems 272074 of Loa Speaker Nanea: Volatile Flames 1309931 hits a totem sends one player, seconds from the totem's first to last hit, size before mitigation, hits of players over 100 yd away (ours)"""
import sys,json,collections as C,statistics as st; RJ=sys.argv.pop(1); R=json.load(open(RJ))
for lo,hi in((18,22),(23,25)):
    k=[];life=[];raw=[];casts=0;nx=0
    for x in R['units']:
        if not lo<=R['runs'][x['run']]['level']<=hi: continue
        if x['entry']==244889:
            z=sum(1 for c in x['casts'] if c[1]==1309925 and c[2]=='cast'); casts+=z; nx+=z>0
        h=[q for q in x['hits'] if q[1]==1309931]
        if h: g=C.Counter(q[3] for q in h); k.append(max(g.values())); life.append(max(q[0] for q in h)-min(q[0] for q in h)); raw+=[q[4] for q in h if q[4]]
    if k: print(f'retail +{lo}..{hi} totem casts {casts} in {nx} fights, totems that hit {len(k)}, hits a player {st.median(k)} max {max(k)} {sorted(C.Counter(k).items())}, seconds first to last hit {st.median(life):.1f}, raw {st.median(raw)/1e3:.0f}k')
from heart import *
for lv in(20,24):
    k=[];life=[];raw=[];n=0
    for s in sys.argv[2:]:
        try: P=party(s)
        except StopIteration: continue
        if not P or P['lv']!=lv: continue
        G=C.defaultdict(list)
        for t,m,f,ty,d,x,y in rows(P,['damage']):
            if ty=='taken' and d.get('spell')==1309931: G[d['source_guid']].append((t,m)); raw.append(d['original'])
        for v in G.values(): k.append(max(C.Counter(m for _,m in v).values())); life.append(v[-1][0]-v[0][0])
    if k: print(f'ours +{lv} totems that hit {len(k)}, hits a player {st.median(k)} max {max(k)} {sorted(C.Counter(k).items())}, seconds first to last hit {st.median(life):.1f}, size {st.median(raw)/1e3:.0f}k')
