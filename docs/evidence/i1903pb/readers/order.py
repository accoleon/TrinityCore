"""The ridge fight around the last Terra Rumbler: creatures met and when each died, s after the fight's first blow: order.py logs.json DB:RUN"""
import json,sys,sqlite3
from collections import defaultdict as D
L=json.load(open(sys.argv[1]))
AB={'Terra Rumbler':'RUM','Frigid Mauler':'mau','Frostfang':'fang','Glacial Revenant':'REV','Avatar of Determination':'AVA','The Winter Squall':'SQU'}
def show(tag,U,rum):
    # U: name,first,last ; keep those overlapping rum life
    a,b=rum
    V=[u for u in U if u[1]<b and u[2]>a and u[0] in AB]
    # widen
    t0=min(u[1] for u in V)
    V.sort(key=lambda u:u[2]); print(tag,f'rumbler {a:.0f}-{b:.0f}, from {t0:.0f}:',' '.join(f"{AB[u[0]]}[{u[1]-t0:.0f}-{u[2]-t0:.0f}]" for u in V))
for run,r in L.items():
    npc={a['id']:a for a in r['meta']['masterData']['actors']}; F={};E={}
    T=lambda t:(t-r['t0'])/1000
    for e in r['taken']+r['ecasts']+r['edebuffs']:
        for s,i in ((e.get('sourceID'),e.get('sourceInstance',1)),(e.get('targetID'),e.get('targetInstance',1))):
            if s in npc and npc[s].get('gameID') and not npc[s].get('petOwner'):
                k=(s,i);t=T(e['timestamp']); F[k]=min(F.get(k,9e9),t); E[k]=max(E.get(k,0),t)
    for e in r['edeaths']:
        k=(e['targetID'],e.get('targetInstance',1)); E[k]=T(e['timestamp'])
    U=[(npc[k[0]]['name'],F[k],E.get(k,0)) for k in F]
    R=sorted((f,e) for n,f,e in U if n=='Terra Rumbler')
    show(run+' +%d'%r['level'],U,R[-1])
for a in sys.argv[2:]:
    p,run=a.rsplit(':',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        U=[(n,(b-s)/1000,((e or b)-s)/1000) for n,b,e in c.execute("select u.name,begin_ms,end_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and instance_id=?",(run,i))]
        R=sorted((f,e) for n,f,e in U if n=='Terra Rumbler'); show(rt+' i%d'%i,U,R[-1])
