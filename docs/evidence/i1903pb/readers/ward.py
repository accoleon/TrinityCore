"""Rumbling Ward: wards per key, pulses per ward, dispel/purge, Terra Rumbler life: ward.py logs.json DB:RUN"""
import json,sys,sqlite3
from collections import defaultdict as D, Counter
import statistics as st
L=json.load(open(sys.argv[1]))
for run,r in L.items():
    T=lambda t:round((t-r['t0'])/1000,1)
    npc={a['id']:a for a in r['meta']['masterData']['actors']}
    ru={i for i,a in npc.items() if a.get('gameID')==241911}
    W=D(list)
    for e in sorted(r['ebuffs'],key=lambda e:e['timestamp']):
        if e['abilityGameID'] in(1296518,) and e['targetID'] in ru: W[e['targetID'],e.get('targetInstance',1)].append((T(e['timestamp']),e['type']))
    casts=[(T(e['timestamp']),e['type'],e.get('sourceInstance',1)) for e in r['ecasts'] if e['abilityGameID']==1296518]
    pt=D(set)
    for e in r['taken']:
        if e['abilityGameID']==1296519: pt[e.get('sourceInstance',1)].add(round(T(e['timestamp']),0))
    dur=[]
    for k,v in W.items():
        o=None
        for t,ty in v:
            if ty=='applybuff': o=t
            elif ty=='removebuff' and o is not None: dur.append(round(t-o,1)); o=None
    first=D(list)
    for e in r['taken']:
        if e['sourceID'] in ru: first[e.get('sourceInstance',1)].append(T(e['timestamp']))
    dead={e.get('targetInstance',1):T(e['timestamp']) for e in r['edeaths'] if e['targetID'] in ru}
    disp=[(T(e['timestamp']),e.get('extraAbilityGameID')) for e in r['dispels'] if e.get('targetID') in ru]
    life=sorted((min(v),dead.get(k)) for k,v in first.items())
    print(run,'+%d'%r['level'],'casts',sum(c[1]=='cast' for c in casts),'begins',sum(c[1]=='begincast' for c in casts),'ints',sum(1 for e in r['ints'] if e.get('extraAbilityGameID')==1296518),'dispelled',len(disp),'ward s: median',st.median(dur) if dur else None,sorted(dur),'\n   lives',life,'sum',round(sum((b or a)-a for a,b in life)))
for a in sys.argv[2:]:
    p,run=a.rsplit(':',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        U=D(set)
        for t,u in c.execute('select distinct t,source from damage_taken where run_id=? and instance_id=? and spell=1296519',(run,i)): U[u].add(round((t-s)/1000,1))
        ww=[]
        for u,x in U.items():
            x=sorted(x); g=[[x[0]]]
            for t in x[1:]:
                if t-g[-1][-1]<.5: continue
                if t-g[-1][-1]>2.6: g.append([t])
                else: g[-1].append(t)
            ww+= [round(q[-1]-q[0]+2) for q in g]
        life=[(round((b-s)/1000),round(((e or b)-s)/1000),by) for b,e,by in c.execute("select begin_ms,end_ms,end_by from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and instance_id=? and u.entry=241911 order by 1",(run,i))]
        print(rt,'wards',len(ww),'median',st.median(ww) if ww else None,sorted(ww),'\n   lives',life,'sum',sum(b-a for a,b,_ in life))
