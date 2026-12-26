# damage of the player hit by Rotten Supplies: the 3 s after the hit against the 3 s before; health at the hit
import pickle,collections as C,bisect,sqlite3,math
from log import q,key,REFS
A=C.defaultdict(list)
for x in REFS:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000; own={i:a.get('petOwner') for i,a in d['act'].items()}
    B=C.defaultdict(list)
    for e in T['DamageDone','Friendlies']:
        s=e.get('sourceID'); s=s if s in pl else own.get(s)
        if s in pl and e['type']=='damage': B[s].append((fs(e),(e.get('amount')or 0)+(e.get('absorbed')or 0)))
    H=C.defaultdict(list)
    for e in T['Healing','Friendlies'] if ('Healing','Friendlies') in T else []: pass
    P={s:[z[0] for z in v] for s,v in B.items()}; tot={s:[0] for s in B}
    for s,v in B.items():
        for z in v: tot[s].append(tot[s][-1]+z[1])
    sm=lambda s,a,b:tot[s][bisect.bisect(P[s],b)]-tot[s][bisect.bisect(P[s],a)]
    for e in T['DamageTaken','Friendlies']:
        if e.get('abilityGameID')==1297699 and pl.get(e['targetID'],{}).get('role')=='dps':
            t=fs(e); s=e['targetID']; b=sm(s,t-3,t); a=sm(s,t,t+3)
            A['log dps'].append((b,a)); A['log hp'].append(100*(e.get('hitPoints')or 0)/(e.get('maxHitPoints')or 1))
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
for p in ('pb','pn','pd'):
    d=sqlite3.connect(f'file:{J}{p}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    role=dict(d.execute('select guid,role from keystone_member')); B=C.defaultdict(list)
    for t,g,a in d.execute('select t,guid,coalesce(amount,0)+coalesce(absorbed,0) from damage_done where run_id=? order by t',(rn,)): B[g].append((t/1e3,a))
    P={s:[z[0] for z in v] for s,v in B.items()}; tot={s:[0] for s in B}
    for s,v in B.items():
        for z in v: tot[s].append(tot[s][-1]+z[1])
    sm=lambda s,a,b:tot[s][bisect.bisect(P[s],b)]-tot[s][bisect.bisect(P[s],a)]
    for t,g,hp,mh in d.execute('select t,guid,hp,max_hp from damage_taken where run_id=? and spell=1297699',(rn,)):
        if role.get(g)=='dps' and g in B: t/=1e3; A['ours dps'].append((sm(g,t-3,t),sm(g,t,t+3))); A['ours hp'].append(100*hp/mh)
for w in ('log','ours'):
    v=A[w+' dps']; print(w,'n',len(v),'damage 3 s after / 3 s before: %.2f'%(sum(a for b,a in v)/sum(b for b,a in v)),'mean before %.0fk after %.0fk'%(sum(b for b,a in v)/len(v)/1e3,sum(a for b,a in v)/len(v)/1e3),'health at hit',q(A[w+' hp']))
