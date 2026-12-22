"""Idle seconds of our dealers under a chain wait order: phase (draw/stand), and whether the tank struck a creature in the last 3 s with the member in reach of it."""
from cause import *
import sqlite3
r,o=pickle.load(open('gaps.pkl','rb')); K=C.Counter(); D=C.Counter(); Q={};EX=[]
cons={d:sqlite3.connect(f'file:{d}.sqlite?mode=ro',uri=True) for d in('ks','ky')}
def party(x):
    key=(x['run'],x['party'])
    if key in Q: return Q[key]
    c=cons[x['run'][:2]]; run=int(x['run'][2:])
    tk=[g for g,n,cl in c.execute("select guid,name,class from bot") if n.endswith(x['party']) and n[:4] in('Kedr','Viad')]
    # the tank whose events belong to the member's run
    tk=tk[0] if tk else 0
    st=[];ph=[]
    for t,f,ty,p,px,py in c.execute("select t,feature,type,payload,x,y from event where run_id=? and guid=? and ((feature='damage' and type='done') or (feature='pull' and type='chain')) order by t",(run,tk)):
        s=(t-x['t0'])/1000
        if f=='damage':
            if '"target_entry":0' not in p: st.append((s,px,py,'"kind":"melee"' in p))
        else:
            q=json.loads(p)['result']
            if q in('begin','stand','fight','timeout') or q.startswith('coll'): ph.append((s,q))
    Q[key]=(st,ph,[a[0] for a in st],[a[0] for a in ph]); return Q[key]

from ep import ep
import random
L=[];K=C.Counter()
for x in o:
    if x['spec']=='Subtlety' or not(x['sec'][0]=='g' or x['sec']=='trash'): continue
    st,ph,T,PT=party(x); dps=x['dmg']/max(1,x['alive'])/1e6; G=dict(x['gaps']); P=x['dpos']; TT=[q[0] for q in P]; ev=x['ev']; TE=[e[0] for e in ev]
    for k,s,a in causes(x):
        if not k.startswith('chain order stack') or s<0.6: continue
        b=G[a]; mv=moved(x,a,b); j=bisect.bisect_right(T,a+.5)-1; d=99
        if j>=0 and P and st[j][1] is not None:
            u=min(len(P)-1,bisect.bisect_left(TT,a)); d=math.dist(P[u][1:],st[j][1:3])
        if d>8 or mv/(b-a)>4: continue
        i=bisect.bisect_right(PT,a)-1; pn=ph[i][1] if i>=0 else 'none'
        since=a-ph[i][0] if i>=0 else -1
        # own swings and the tank's strikes in the stretch; what was refused
        sw=sum(a<=t<=b for t in x['swings']); tk=sum(a<=t<=b for t in T)
        E=ev[bisect.bisect_left(TE,a-.1):bisect.bisect_right(TE,b+.6)]
        nc=C.Counter(str(json.loads(e[2]).get('gate')) for e in E if e[1]=='rotation.cast' and '"not_cast"' in e[2])
        op=C.Counter('open_refused '+str(json.loads(e[2]).get('kind')) for e in E if e[1]=='pull.open_refused')
        K[pn,'<8s' if since<8 else '8s+','swings' if sw else 'no swing','tank strikes' if tk else 'tank none',(list(nc.most_common(1))+list(op.most_common(1))+[('-',0)])[0][0]]+=s*dps; L.append((s,x,a,b,sw,tk,since,pn))
for k,v in K.most_common(20): print(round(v),'M',k)
random.seed(5); L=[l for l in L if l[0]>1.3 and l[7]=='collapsed']
for s,x,a,b,sw,tk,since,pn in random.sample(L,6): print('#####',x['spec'],x['sec'],round(a,1),round(b-a,1),'swings',sw,'tank',tk,'since',round(since,1)); print(ep(x,a,b,170)[:1900])
