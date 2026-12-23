from lib import *
import math,sys,pickle,os
out={}
for rid in ('26968381','22980036','26976463','27177711','26582959','26019547','27217303','27263458'):
    r,end=ref(rid); A,ab=r.master(); pl=r.players(); t=next(i for i,p in pl.items() if p['role']=='tank'); own=r.owner(); fr=set(pl)|set(own)
    pos=r.positions(); U={}
    def key(e,side): 
        i=e.get(side+'ID'); return (A.get(i,{}).get('gameID'),e.get(side+'Instance',0),i)
    dt=[e for e in r.events('DamageTaken') if e['type']=='damage']
    dd=[e for e in mpc.ref_damage_events(r,0,end) if e['type']=='damage']
    for e in dd:
        if e.get('targetID') in fr: continue
        k=key(e,'target'); u=U.setdefault(k,[r.fs(e['timestamp']),0,None,0,{}]); x=r.fs(e['timestamp'])
        u[0]=min(u[0],x); u[1]=max(u[1],x); u[3]+=e.get('amount',0)+e.get('absorbed',0)
        if e.get('overkill'): u[2]=x
    for e in dt:
        k=key(e,'source')
        if k[0] in fr or k[0] is None or e.get('targetID') not in pl: continue
        u=U.setdefault(k,[r.fs(e['timestamp']),0,None,0,{}]); u[0]=min(u[0],r.fs(e['timestamp']))
    try: B=[(r.fs(e['timestamp']),e['type'],e.get('stack'),(241808,e.get('targetInstance',0),e['targetID'])) for e in r.events('Buffs','Enemies',hi_s=(400 if rid=='22980036' else None)) if e['abilityGameID']==1238053]
    except Exception as x: B=[]
    tb=[(r.fs(e['timestamp']),e['type'],ab.get(e['abilityGameID'],e['abilityGameID']),e.get('sourceID')) for e in r.events('Buffs','Friendlies',check=False) if e.get('targetID')==t]
    sw=[(r.fs(e['timestamp']),(241808,e.get('sourceInstance',0),e['sourceID']),e.get('amount',0),e.get('absorbed',0),e.get('mitigated',0),e.get('unmitigatedAmount',0),e.get('hitType'),e.get('buffs')) for e in dt if e.get('targetID')==t and e['abilityGameID']==1 and A.get(e.get('sourceID'),{}).get('gameID')==241808]
    cs=[(r.fs(e['timestamp']),pl.get(e.get('sourceID'),{}).get('spec'),ab.get(e['abilityGameID']),e['abilityGameID'],e.get('targetID'),e.get('targetInstance',0)) for e in r.events('Casts') if e['type']=='cast' and e.get('sourceID') in pl]
    names={k:(A.get(k[2],{}).get('name')) for k in U}
    p0={k:next(iter([q for q in pos.get(f'{k[2]}.{k[1]}',[])]),None) for k in U}
    hp=[(q[0],q[4],q[5],q[1],q[2]) for q in pos.get(f'{t}.0',[])]
    out[rid]=dict(tank=t,spec=pl[t]['spec'],level=(r.record or {}).get('level'),U=U,B=B,tb=tb,sw=sw,cs=cs,names=names,p0=p0,hp=hp,rec={k:v for k,v in r.record.items() if k in('level','key','clear_ms','run_id')},pl=pl)
    print(rid,pl[t]['spec'],out[rid]['rec'],len(U),len(B),len(sw),sum(1 for u in U.values() if u[2]))
pickle.dump(out,open('lg.pkl','wb'))
