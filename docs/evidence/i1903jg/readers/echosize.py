"""echosize.py DB:RUN SUFFIX..: per party, Primal Echo's hit sizes before absorbs by tick (seconds after the cast's first hit), and the gap between the casts of two Warbringers"""
import sys,statistics as st; from heart import *
for s in sys.argv[2:]:
    try: P=party(s)
    except StopIteration: continue
    if not P: continue
    P['end']+=600000 if '-all' in sys.argv else 0
    h=sorted((t,d['source_guid'][-6:],m[:4],d['original'],d['outcome'],d.get('damage_mult'),d.get('health_mult')) for t,m,f,ty,d,x,y in rows(P,['damage']) if ty=='taken' and d.get('spell')==1246957)
    ca={}; k=C.defaultdict(list)
    for t,u,m,o,oc,a,b in h:
        L=ca.setdefault(u,[]); 
        if not L or t-L[-1]>8: L.append(t)
        k[round(t-L[-1])].append(o)
    al=sorted((t,u) for u,v in ca.items() for t in v)
    gaps=[round(b[0]-a[0],1) for a,b in zip(al,al[1:]) if a[1]!=b[1] and b[0]-a[0]<23]
    print(s,P['lv'],{i:(round(st.median(v)/1e3),round(min(v)/1e3),round(max(v)/1e3),len(v)) for i,v in sorted(k.items())},'gaps',gaps)
