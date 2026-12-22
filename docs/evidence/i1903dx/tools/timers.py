"""Per creature and spell of the stretch, the 24 runs with hit events: first cast after the unit's first combat event and the repeat (begin to begin), the repeat split by whether the earlier cast completed; percentiles 10/25/50/75/90; completed share; the target split.
Usage: timers.py UNITS.json"""
import sys,json
from collections import defaultdict
runs=[r for r in json.load(open(sys.argv[1])) if r['hits']]
S={241869:[1240280,1241463],241872:[1309919],241876:[1239860],241911:[1296518],241814:[1241214,1297696],241816:[1238440],245139:[1246687,1297778],245143:[1246820],245145:[1246847,1246860,1266207],245146:[1246957,1246986],244889:[1290205,1296722,1309925]}
def q(v):
    v=sorted(v); n=len(v)
    return 'n%4d '%n+' '.join('%5.1f'%v[min(n-1,int(p*n))] for p in (.1,.25,.5,.75,.9)) if v else '-'
for e,L in S.items():
    for sp in L:
        first=[];rc=[];ri=[];beg=done=0;alive=0;never=0;life=[]
        for r in runs:
            for u in r['units'].values():
                if u['id']!=e: continue
                ev=[(t,ty) for t,s,ty,tg,hp in u['casts'] if s==sp]
                b=[];
                hasbeg=any(ty=='begincast' for _,ty in ev)
                for t,ty in ev:
                    if ty=='begincast': b.append([t,False])
                    elif ty=='cast':
                        if hasbeg and b and not b[-1][1] and t-b[-1][0]<8: b[-1][1]=True
                        elif not hasbeg: b.append([t,True])
                if not b:
                    never+=1; life.append(u['last']-u['first']); continue
                alive+=1; first.append(b[0][0]-u['first'])
                beg+=len(b);done+=sum(x[1] for x in b)
                for a,c in zip(b,b[1:]): (rc if a[1] else ri).append(c[0]-a[0])
                nm=u['name']
        print('%s %d %d: casters %d never %d (median life of those %.0f) begun %d completed %.0f%%\n   first    %s\n   after ok %s\n   after interrupted %s'%(nm,e,sp,alive,never,sorted(life)[len(life)//2] if life else 0,beg,100*done/max(beg,1),q(first),q(rc),q(ri)))
