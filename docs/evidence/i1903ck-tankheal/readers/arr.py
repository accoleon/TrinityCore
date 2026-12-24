"""Yards from the tank for each member at the gather's stand -10..+15 s, median over keys; log beside."""
import sys; A=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
import math, statistics as S
from collections import defaultdict
wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs'); r=m.resolve_ref('26968381',wc); pl=r.players()
bl=[k for k,v in pl.items() if 'Blood' in v['spec']][0]
O=(-10,-5,0,3,6,9,12,15)
for g,st in((1,35),(2,132)):
    for p in pl:
        if p==bl: continue
        v=[]
        for o in O:
            a=r.near(f'{p}.0',st+o,2.5); b=r.near(f'{bl}.0',st+o,2.5); v.append(round(math.dist(a[1:3],b[1:3])) if a and b else None)
        print('LOG g',g,pl[p]['spec'],dict(zip(O,v)))
    T=defaultdict(lambda:defaultdict(list))
    for db in A:
        o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
        for P in o.parties(24):
            ch=[x['stand'] for _,x in P.chains().items() if x['stand'] and x['pack']>=8]
            if len(ch)<g: continue
            tk=[k for k,v in P.members.items() if 'Blood' in v['spec']][0]
            for off in O:
                w=ch[g-1]+off*1000; pos={k:o.q('select x,y from member_sample where guid=? and run_id=? and t between ? and ? order by abs(t-?) limit 1',k,P.run,w-1000,w+1000,w) for k in P.members}
                for k,v in P.members.items():
                    if k!=tk and pos[k] and pos[tk]: T[v['spec']][off].append(math.dist(pos[k][0],pos[tk][0])/100)
    for s in T: print('ours g',g,s,{k:f'{S.median(v):.0f} ({max(v):.0f})' for k,v in T[s].items()})
print(r.near(f'{bl}.0',132,2.5))
