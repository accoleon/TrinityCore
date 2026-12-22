"""echo.py RETAIL.json DB:RUN SUFFIX..: Primal Echo 1246957 and Poison Spear 1247030 of the Grizzled Warbringer: casts, players hit a cast; retail runs that hold the hits, then ours"""
import sys, json, collections as C; RJ=sys.argv.pop(1)
R=json.load(open(RJ))
for sp in (1246957,1247030):
    n=C.Counter(); casts=0
    for x in R['units']:
        if x['entry']!=245146 and sp==1246957: continue
        h=sorted((h[0],h[3]) for h in x['hits'] if h[1]==sp)
        if sp==1246957: casts+=sum(1 for c in x['casts'] if c[1]==sp and c[2]=='cast')
        i=0
        while i<len(h):
            j=i
            while j<len(h) and h[j][0]-h[i][0]<1: j+=1
            n[len({q[1] for q in h[i:j]})]+=1; i=j
    print('retail',sp,'casts',casts,'casts by players hit',sorted(n.items()))
from heart import *
for sp in (1246957,1247030):
    n=C.Counter(); by=C.Counter()
    for s in sys.argv[2:]:
        try: P=party(s)
        except StopIteration: continue
        if not P: continue
        h=sorted((t,d.get('source_guid'),m) for t,m,f,ty,d,x,y in rows(P,['damage']) if ty=='taken' and d.get('spell')==sp)
        g={}
        for t,u,m in h:
            k=next((k for k in g if k[0]==u and abs(k[1]-t)<1),None) or (u,t); g.setdefault(k,set()).add(m)
        for v in g.values(): n[len(v)]+=1; by.update(x[:4] for x in v)
    print('ours',sp,'casts by players hit',sorted(n.items()),'by member',by.most_common())
