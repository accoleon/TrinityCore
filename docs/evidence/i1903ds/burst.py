import sqlite3,json,sys,statistics as st
from collections import defaultdict
db,run=sys.argv[1],int(sys.argv[2])
c=sqlite3.connect(db)
S={102543:'Incarn',5217:'TF',1243807:'FF',1297761:'Heart',1236994:'Potion'}
allo=defaultdict(list)
for (name,) in c.execute("select distinct name from e where run_id=? and name like 'Tuf%'",(run,)).fetchall():
    ev=defaultdict(list)
    for t,ty,f,p in c.execute("select t,type,feature,payload from e where run_id=? and name=? order by t",(run,name)):
        p=json.loads(p)
        if ty in('cast_verified','cast_unverified') and p['spell'] in S: ev[S[p['spell']]].append((t-(p.get('read_ms') or 300))/1000)
        if ty=='used': ev['use:'+str(p.get('category') or p.get('kind') or p.get('item'))+':'+str(p.get('spell'))].append(t/1000)
        if ty=='aura' and p.get('spell') in (1236994,1297761,2825,32182) and p.get('what')!='remove': ev['aura%d'%p['spell']].append(t/1000)
    print(name,{k:len(v) for k,v in ev.items()})
    for t in ev['Incarn']:
        o={}
        for k,v in ev.items():
            if v and k!='Incarn': o[k]=round(min((x-t for x in v),key=abs),1)
        allo[name].append((round(t-ev['Incarn'][0]),o)); print('   ',round(t-ev['Incarn'][0]),{k:v for k,v in o.items() if abs(v)<200})
