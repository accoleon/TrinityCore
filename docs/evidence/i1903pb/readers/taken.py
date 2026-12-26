"""Ridge damage a key by member, percent of max health (landed+absorbed): taken.py logs.json DB:RUN..."""
import json,sys,sqlite3
from collections import defaultdict as D
S={1296519:'Ward',1309964:'Harsh',1239871:'Cryo'}
L=json.load(open(sys.argv[1]))
print('LOGS'); allr=D(list)
def spec(m):
    o={}
    pd=m['playerDetails']['data']['playerDetails']
    for role,ps in pd.items():
        for p in ps: o[p['id']]=(role[:4],p['icon'],p['name'])
    return o
for run,r in L.items():
    sp=spec(r['meta']); A=D(lambda:[0,0.0,0.0])
    for e in r['taken']:
        s=e.get('abilityGameID')
        if s in S and e['type']=='damage' and e['targetID'] in sp:
            a=A[S[s],e['targetID']]; a[0]+=1; mh=e.get('maxHitPoints') or 0
            v=e.get('amount',0)+e.get('absorbed',0)
            a[1]+=100*v/mh if mh>1000 else 0; a[2]+=v/1e6
    t=[]
    for n in S.values():
        P=[(sp[p][1].split('-')[1][:6],)+tuple(round(x,1) for x in v) for (k,p),v in A.items() if k==n]
        t.append(f"{n}: ticks {sum(x[1] for x in P)} pct {sum(x[2] for x in P):.0f}  "+' '.join(f"{x[0]}:{x[1]}/{x[2]:.0f}" for x in P)); allr[n,r['level']].append(sum(x[2] for x in P))
    print(run,'+%d'%r['level'],'\n   '+'\n   '.join(t))
print({k:(round(sum(v)/len(v)),[round(x) for x in v]) for k,v in allr.items()})
for a in sys.argv[2:]:
    p,run=a.rsplit(':',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); tot=D(list)
    print('OURS',a)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        M={g:(n,x) for g,n,x in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; o=[]
        for sid,n in S.items():
            R=c.execute('select guid,count(*),100.0*sum(health_removed+absorbed)/max(max_hp) from damage_taken where run_id=? and instance_id=? and spell=? group by guid',(run,i,sid)).fetchall()
            o.append(f"{n}: ticks {sum(x[1] for x in R)} pct {sum(x[2] for x in R):.0f}  "+' '.join(f"{M[x[0]][1]}:{x[1]}/{x[2]:.0f}" for x in R if x[0] in M)); tot[n,rt].append(sum(x[2] for x in R))
        print(next(iter(M.values()))[0][-3:],rt,'\n   '+'\n   '.join(o))
    print({k:(round(sum(v)/len(v)),[round(x) for x in v]) for k,v in tot.items()})
