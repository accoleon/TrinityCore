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
for x in o:
    if x['spec']=='Subtlety' or not(x['sec'][0]=='g' or x['sec']=='trash'): continue
    st,ph,T,PT=party(x); dps=x['dmg']/max(1,x['alive'])/1e6; G=dict(x['gaps']); P=x['dpos']; TT=[q[0] for q in P]
    for k,s,a in causes(x):
        if not k.startswith(('chain order wait','walk why=move')): continue
        b=G[a]; m=(a+b)/2
        i=bisect.bisect_right(PT,m)-1; pn=ph[i][1] if i>=0 else 'none'
        j=bisect.bisect_right(T,m)-1; near='tank strikes nothing'
        if j>=0 and m-T[j]<3 and P:
            u=min(len(P)-1,bisect.bisect_left(TT,m)); d=math.dist(P[u][1:],st[j][1:3]) if st[j][1] is not None else 99
            near='tank strikes, '+('<=8' if d<=8 else '<=26' if d<=26 else '<=40' if d<=40 else '>40')+' yd'
        if near.endswith('>40 yd') and pn in('collapsed','collapse_bound') : EX.append((s,m-ph[i][0],d,x,a,b))
        K[k.split()[0],pn,near,'ranged' if x['spec']=='Elemental' else 'melee']+=s*dps; D[k.split()[0],pn,near,'ranged' if x['spec']=='Elemental' else 'melee']+=s
for k,v in K.most_common(26): print(round(v),'M',round(D[k]),'s',k)

from ep import ep
import random
random.seed(3); EX.sort(key=lambda e:-e[0]); print('long ones (s, since collapse, yd to tank):',[(round(e[0]),round(e[1]),round(e[2]),e[3]['party'],e[3]['spec'],round(e[4])) for e in EX[:24]])
for e in random.sample(EX[:40],4): print(f'since collapse {e[1]:.1f} yd {e[2]:.0f}'); print(ep(e[3],e[4],e[5],210)[:2600])
