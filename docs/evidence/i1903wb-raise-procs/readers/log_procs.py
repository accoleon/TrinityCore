"""Strikes of the item procs in the logs: distance wearer to the struck, targets a strike, creatures struck before any contact."""
from wl import *
import collections as C,statistics as S,math
P={1310209:10,1306639:8,1310088:6}
tot=C.Counter();n=C.defaultdict(list);far=C.defaultdict(list);opn=C.Counter();pat=C.Counter();spread=C.defaultdict(list);ex=[];late=C.defaultdict(list)
for r in RUNS:
    try: f=ref(r);pl=f.players()
    except BaseException as e: continue
    if level(r)<14: continue
    A,ab=f.master();fs=f.fs;ow=f.owner()
    dn=[e for e in f.events('DamageDone','Friendlies',check=False) if e['type']=='damage'];tk=f.events('DamageTaken','Friendlies',check=False)
    key=lambda e,w:f"{e.get(w+'ID')}.{e.get(w+'Instance',0) or 0}"
    ent=lambda q:A.get(int(q.split('.')[0]),{}).get('gameID')
    first={}
    for e in sorted([(fs(e['timestamp']),key(e,'target')) for e in dn]+[(fs(e['timestamp']),key(e,'source')) for e in tk]): first.setdefault(e[1],e[0])
    G=C.defaultdict(list)
    for e in dn:
        if e['abilityGameID'] in P: G[e['abilityGameID'],e['sourceID'],e['timestamp']].append(e)
    for (sp,g,ts),v in G.items():
        t=fs(ts);tot[sp]+=1;n[sp].append(len(v))
        at=f.near(f"{g}.0",t,1.0);pts=[]
        for e in v:
            q=key(e,'target');p=f.near(q,t,.5)
            if p: pts.append(p)
            if p and at: far[sp].append(math.hypot(p[1]-at[1],p[2]-at[2]))
        if len(pts)>1: spread[sp].append(max(math.hypot(a[1]-b[1],a[2]-b[2]) for a in pts for b in pts))
        new=[key(e,'target') for e in v if first[key(e,'target')]>=t-.02]
        old=[1 for e in v if first[key(e,'target')]<t-.02]
        if new and old:
            opn[sp]+=1;ex.append((r,'+%d'%level(r),round(t,1),pl.get(g,{}).get('spec'),ab.get(sp),len(old),'old',[A[int(q.split('.')[0])].get('name') for q in new]))
pc=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else None
for s in P: print(ab.get(s),s,'DB2 radius',P[s],'strikes',tot[s],'targets median/p90/max',pc(n[s],.5),pc(n[s],.9),pc(n[s],1),'| wearer to struck yd median/p90/max',[round(pc(far[s],p) or 0,1) for p in(.5,.9,1)],'| farthest pair p90/p99/max',[round(pc(spread[s],p) or 0,1) for p in(.9,.99,1)],'| first blow on an unfought one beside a fought',opn[s],'%.2f%%'%(100*opn[s]/max(1,tot[s])))
for x in ex: print(x)
