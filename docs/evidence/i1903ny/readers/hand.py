import pickle,glob
from collections import Counter,defaultdict
T=defaultdict(Counter); lead=Counter(); L2=defaultdict(list)
for p in sorted(glob.glob('/tmp/ny-pk/**/*.pkl',recursive=True)):
    D=pickle.load(open(p,'rb'));A=D['actors'];g=lambda i:(A.get(i) or {}).get('gameID')
    sw=[(e['timestamp'],e.get('unmitigatedAmount') or 0) for e in D['DamageTakenF'] if e['abilityGameID']==1 and g(e.get('sourceID'))==241812]
    mx=sorted(x for _,x in sw)[-5]
    ev=[(e['timestamp'],e['abilityGameID']) for e in D['CastsE'] if g(e.get('sourceID'))==241812 and e['type']=='begincast']
    pos=sorted((e['timestamp'],e['x']/100,e['y']/100) for k in('CastsE','DamageTakenE','DamageTakenF') for e in D[k] if 'x' in e and ((e.get('resourceActor')==1 and g(e.get('sourceID'))==241812) or (e.get('resourceActor')==2 and g(e.get('targetID'))==241812)))
    for t,s in ev:
        dur={1235125:3,1234681:3,1235129:4,1234021:4,1235072:1,1235075:1,1235076:1}.get(s)
        if not dur: continue
        for x,a in sw:
            d=(x-t)/1000-dur
            if 0<=d<4 and a: T[dur][(round(d*2)/2,'full' if a>0.75*mx else 'half')]+=1
        if dur==4:
            at=[(x,y) for q,x,y in pos if abs(q-t)<300]; be=[(q,x,y) for q,x,y in pos if t-3000<q<t-1300]
            last=[(round((x-t)/1000,2)) for x,a in sw if t-3000<x<t]
            if at and be:
                dd=((at[0][0]-be[-1][1])**2+(at[0][1]-be[-1][2])**2)**.5
                X,Y=at[-1]; mv=[(q-t)/1000 for q,x,y in pos if t-2500<q<t and ((x-be[-1][1])**2+(y-be[-1][2])**2)**.5>0.7]
                L2[p.split('/')[-1]].append((round(dd,1),last[-2:], round(mv[0],2) if mv else None))
    # swing gaps first in fight: t0
for k,v in T.items(): print(k,sorted(v.items()))
for k,v in L2.items(): print(k,'slam: (leap yd, last swings before, first moved at)',v)
