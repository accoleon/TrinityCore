"""shots.py RETAIL.json DB:RUN SUFFIX..: Shoot 1246847 and Arc Lightning 1297778: hits by target role, size before mitigation, the most taken by one player from the spell in 6 s (as hits), and casts begun/done"""
import sys, json, collections as C, statistics as st; RJ=sys.argv.pop(1); R=json.load(open(RJ))
def worst(H):
    b=C.Counter()
    for v in H.values():
        v.sort(); i=0
        for j in range(len(v)):
            while v[j]-v[i]>6: i+=1
            b[j-i+1]+=1
    return sorted(b.items())
for sp in (1246847,1297778):
    for lo,hi in ((18,22),(23,25)):
        H=C.defaultdict(list); raw=[]; tk=[0,0]; bd=C.Counter()
        for x in R['units']:
            r=R['runs'][x['run']]
            if not lo<=r['level']<=hi: continue
            for q in x['hits']:
                if q[1]==sp: H[x['run'],q[3]].append(q[0]); raw.append(q[4]); tk[q[3]==r['tank']]+=1
            for q in x['casts']:
                if q[1]==sp: bd[q[2]]+=1
        if raw: print('retail',sp,f'+{lo}..{hi}','hits not tank/tank',tk,'raw',round(st.median(raw)/1e3),round(max(raw)/1e3),'hits on one player within 6 s',worst(H),dict(bd))
from heart import *
for sp in (1246847,1297778):
    for lv in (20,24):
        H=C.defaultdict(list); raw=[]; tk=C.Counter()
        for s in sys.argv[2:]:
            try: P=party(s)
            except StopIteration: continue
            if not P or P['lv']!=lv: continue
            for t,m,f,ty,d,x,y in rows(P,['damage']):
                if ty=='taken' and d.get('spell')==sp: H[m].append(t); raw.append(d['original']); tk[m[:4]]+=1
        if raw: print('ours',sp,f'+{lv}','hits by member',dict(tk),'raw',round(st.median(raw)/1e3),round(max(raw)/1e3),'hits on one player within 6 s',worst(H))
