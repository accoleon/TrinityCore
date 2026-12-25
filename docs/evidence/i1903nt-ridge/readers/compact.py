# in the own logs: seconds from the stand a burst window counts from until the pack is compact (share of its creatures within 8 yd of the tank), beside
# the damage dealers' first presses. usage: compact.py [GUIDE]
import re,sys,pickle,collections as C
from parts import *
TANKS={250,104,268,66,73,581}; HEAL={65,257,264,105,270,256,1468}
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb'))
W=C.OrderedDict()
for m in re.finditer(r'^burst route (\S+)/(\d+) \+(\d+) spec (\d+) \| (.*?)  # log ([\d.]+) s',GD,re.M):
    w=W.setdefault((m[1],int(m[2]),int(m[3])),dict(log=float(m[6]),st={}))
    w['st'][int(m[4])]=[(a.split('@')[0],float(a.split('@')[1])) for a in m[5].split(', ')]
for (route,pull,s),w in W.items():
    if logrun(route) not in K or logrun(route) not in refs: continue
    r=refs[logrun(route)]; k=K[logrun(route)]; tank=[q for q,p in k['pl'].items() if p[1]=='tank'][0]
    tp=[(c[0],c[4],c[5]) for c in k['casts'] if c[1]==tank and c[4] is not None]
    o=w['log']-s; U=[u for u in r['U'].values() if u['entry']!=246591 and any(o-8<=e[0]<o+15 for e in u['ev'])]
    out=[]; 
    for t in range(-4,26):
        T=o+t; near=[q for q in tp if abs(q[0]-T)<=1.5]
        if not near: out.append('?'); continue
        q=min(near,key=lambda c:abs(c[0]-T)); n=c=0
        for u in U:
            if u['ev'][-1][0]<T: continue
            n+=1
            e=[v for v in u['ev'] if v[6] is not None and abs(v[0]-T)<=1.5]
            if e:
                v=min(e,key=lambda v:abs(v[0]-T)); c+=((v[6]-q[1])**2+(v[7]-q[2])**2)**.5<=1000
        out.append(f"{c}/{n}")
    D=[(a,x) for sp,l in w['st'].items() if sp not in TANKS|HEAL for a,x in l if a!='haste']
    big=[x for a,x in D if a!='potion']
    print(route,pull,f"+{s}",'first dealer press',min((x for a,x in D),default=None),'spell',min(big,default=None),'| from stand -4..25:',' '.join(out))
