"""Cryo Surge 1239871 by key: cryo.py DB RUN [UNTIL_S]: volleys on a member (ticks under 3 s apart), ticks of each, and dispels refused with why."""
import json,sqlite3,sys
from collections import Counter,defaultdict
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); until=float(sys.argv[3]) if len(sys.argv)>3 else 1e9; tot=Counter()
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
    M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; suf=next(iter(M.values()))[0][-2:]
    T=defaultdict(list)
    for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1239871 and t<? order by t',(run,i,s+until*1000)):
        v=T[g]
        if v and t-v[-1][-1]<3000: v[-1].append(t)
        else: v.append([t])
    V=sorted((round((v[0]-s)/1000),M[g][0][:6],len(v)) for g,x in T.items() for v in x)
    W=Counter()
    for p, in c.execute("select payload from event_row where run_id=? and instance_id=? and payload like '%interference%' and payload like '%spell%'",(run,i)): 
        d=json.loads(p); W[d.get('name') or d.get('spell_name') or d.get('spell')]+=1
    tot['volleys']+=len(V); tot['ticks']+=sum(v[2] for v in V); tot['of 5 ticks or more']+=sum(v[2]>=5 for v in V); tot['refused interference']+=sum(W.values())
    print(suf,rt,'ticks',sum(v[2] for v in V),V,'refused across an edge',dict(W))
print(dict(tot))
