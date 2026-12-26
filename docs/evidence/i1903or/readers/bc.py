from lib import *
import collections as C,sqlite3
for i in pal():
    r=mc.resolve_ref(i,cache); pl=r.players(); hp=next(g for g,p in pl.items() if p['spec']=='Paladin-Holy'); n=C.Counter(); a=C.Counter(); o=C.Counter(); src=C.Counter(); so=C.Counter(); first=C.Counter()
    for e in r.events('Healing','Friendlies',check=False):
        if e.get('sourceID')==hp and e['type']=='heal' and e['abilityGameID']==53652 and e['targetID'] in pl:
            s=pl[e['targetID']]['spec']; n[s]+=1; a[s]+=e.get('amount',0); o[s]+=e.get('overheal',0)
            if 30<r.fs(e['timestamp'])<100: first[s]+=1
    print(i,'tank',next(p['spec'] for p in pl.values() if p['role']=='tank'),'beacon heals',dict(n),'overheal',{s:round(o[s]/max(1,o[s]+a[s]),2) for s in n},'30-100 s',dict(first))
d=sqlite3.connect('file:../oq.sqlite?mode=ro',uri=True); un=dict(d.execute('select id,name from unit')); sp={n:s for n,s in d.execute('select name,spec from keystone_member')}
n=C.defaultdict(lambda:[0,0,0])
for ta,am,ef in d.execute('select target,amount,effective from heal_done h where spell=53652 and guid in (select guid from keystone_member where spec=65) and run_id=(select max(run_id) from keystone_run)'):
    x=n[sp.get(un.get(ta))]; x[0]+=1; x[1]+=ef; x[2]+=am
print('ours',{k:(v[0],round(1-v[1]/v[2],2)) for k,v in n.items()})
