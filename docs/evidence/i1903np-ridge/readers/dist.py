# distance of each member to the tank during the stretch's fights, ours beside the own log (positions of the log's cast events). usage: dist.py DB RUN
import sys,sqlite3,pickle,statistics as S,collections as C,bisect
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; CA=pickle.load(open('casts.pkl','rb'))
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); O=C.defaultdict(list)
def q(v,p): v=sorted(v); return round(v[int(p*(len(v)-1))])
for i,r,st,kr in d.execute("select instance_id,route,started_ms,id from keystone_run where run_id=?",(run,)).fetchall():
    x=ours(d,run,i,r,st)
    if not x: continue
    M={g:(s,ro) for g,s,ro in d.execute("select guid,spec,role from keystone_member where keystone_run=?",(kr,))}; t=[g for g in M if M[g][1]=='tank'][0]; f={int(e[0]) for e in x['ev']}; T={}; R=[]
    for tt,g,X,Y,hp in d.execute("select t/1000,guid,x,y,hp from member_sample where run_id=? and instance_id=? and t>?",(run,i,st+x['b'][0]*1000)):
        if int(tt-st/1000) not in f or not hp: continue
        (T.__setitem__(tt,(X,Y)) if g==t else R.append((tt,g,X,Y)))
    for tt,g,X,Y in R:
        if g in M and tt in T: O[r,M[g][0]].append(((T[tt][0]-X)**2+(T[tt][1]-Y)**2)**.5/100)
for r in sorted({k[0] for k in O}):
    n=logrun(r); L=log(r,refs)['b']; c=CA[n]; tk=[i for i,(s,ro) in c['pl'].items() if 'ank' in str(ro)][0]
    P=[(e[0],e[4],e[5]) for e in c['casts'] if e[1]==tk and e[4] and L[0]<e[0]<L[4]]; tt=[p[0] for p in P]; V=C.defaultdict(list)
    for e in c['casts']:
        if e[1]==tk or not e[4] or not L[0]<e[0]<L[4]: continue
        k=min(bisect.bisect(tt,e[0]),len(P)-1)
        if abs(P[k][0]-e[0])<1.5: V[c['pl'][e[1]][0]].append(((P[k][1]-e[4])**2+(P[k][2]-e[5])**2)**.5/100)
    print(r,'LOG',{s:(q(v,.5),q(v,.75),q(v,.9)) for s,v in V.items()}); print('   ours',{k[1]:(q(v,.5),q(v,.75),q(v,.9)) for k,v in O.items() if k[0]==r})
