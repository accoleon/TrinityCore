import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pc/tree/docs/evidence/i1903or/readers')
from lib import *
import sqlite3,json,statistics as S,bisect
from aut import keys
q=lambda v:'n %d p10/25/50/75/90 '%len(v)+'/'.join(str(round(sorted(v)[int(len(v)*p)])) for p in(.1,.25,.5,.75,.9))+' share over 85: %.2f'%(sum(x>85 for x in v)/len(v))
for ref in('24460440','26019547','26582959'):
    r=mc.resolve_ref(ref,cache); tk=next(g for g,p in r.players().items() if p['role']=='tank')
    hp=sorted((e['timestamp'],100*e['hitPoints']/e['maxHitPoints']) for k in('DamageTaken','Healing') for e in r.events(k,'Friendlies',check=False) if e.get('targetID')==tk and e.get('resourceActor')==2 and e.get('maxHitPoints'))
    T=[x[0] for x in hp]
    for s,n in((119582,'PB'),(1241059,'CI'),(322101,'EH'),(1295247,'POT')):
        v=[hp[bisect.bisect_left(T,e['timestamp'])-1][1] for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e.get('sourceID')==tk and e['abilityGameID']==s and bisect.bisect_left(T,e['timestamp']) and e['timestamp']-T[bisect.bisect_left(T,e['timestamp'])-1]<800]
        if len(v)>5: print(ref,n,'health %',q(v))
for s,n in((119582,'PB'),(1241059,'CI')):
    v=[]
    for db in('or','oq'):
        for d,inst,st,ru,g,M,k in keys(db):
            for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and (type='stagger_cleared' or type like 'cast_%verified') and payload like ? and t between ? and ?",(ru,g,f'%:{s},%',st+36000,st+130000)):
                j=json.loads(p)
                if j.get('spell')!=s: continue
                v.append(d.execute('select 100.0*hp/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(ru,g,t)).fetchone()[0])
    print('ours or+oq',n,q(v))
