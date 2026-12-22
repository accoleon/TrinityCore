"""off3.py: the berry use of every stored log: the way to it, the moment its member first deals damage or heals after it, against the other members' first damage"""
import sys,math,statistics as st;sys.path.insert(0,'/tmp/gs')
from lib import *
rows=[]
for x,l in sorted(RUNS.items(),key=lambda a:-a[1]):
    r=ref(x);act,ab=r.master();pl=r.players();C=r.events("Casts","Friendlies",check=False)
    b=[e for e in C if e['abilityGameID']==1239001 and e['type']=='begincast'] or [e for e in C if e['abilityGameID']==1239001]
    if not b: print(x,l,'none');continue
    e=b[0];t=r.fs(e['timestamp']);s=e['sourceID'];own={a:v.get("petOwner") for a,v in act.items() if v.get("petOwner")};tank=(r.by_role("tank") or [None])[0]
    F={}
    for d in r.events("DamageTaken","Enemies",check=False):
        k=own.get(d.get('sourceID'),d.get('sourceID'))
        if k in pl and act.get(d.get('targetID'),{}).get('type')=='NPC' and not own.get(d.get('targetID')): F[k]=min(F.get(k,1e9),r.fs(d['timestamp']))
    ck=[r.fs(c['timestamp']) for c in C if c['sourceID']==s and c['type']=='cast' and r.fs(c['timestamp'])>t+3.2 and c['abilityGameID']!=1239001]
    o=sorted(v for k,v in F.items() if k not in(s,tank));p=r.near(f"{s}.0",t,8);q=r.near(f"{s}.0",F.get(s,t),3)
    print(x,'+%d'%l,'use %.1f'%t,'tank first %.1f'%F.get(tank,-1),'others first',['%.1f'%v for v in o],'user first dmg %.1f'%F.get(s,-1),'next cast %.1f'%(ck[0] if ck else -1),'pos',p and [round(v,1) for v in p[:3]],q and round(math.dist(p[1:3],q[1:3])) if p else None)
