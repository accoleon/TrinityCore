"""Poison Spear Volley 1247030: casts, targets a cast, hit per target in percent of health, stops: volley.py DB:RUN..."""
import json,sys,sqlite3
from collections import defaultdict as D, Counter
import statistics as st
L=json.load(open('logs.json')); SP={1247030,1247026,1247027,1247028,1247029,1247031}
for run,r in L.items():
    T=lambda t:(t-r['t0'])/1000; npc={a['id']:a for a in r['meta']['masterData']['actors']}
    ec=Counter((e['abilityGameID'],e['type']) for e in r['ecasts'] if npc.get(e['sourceID'],{}).get('gameID')==245146)
    H=[e for e in r['taken'] if e['abilityGameID']==1247030 and e['type']=='damage']
    g=D(list)
    for e in H: g[round(T(e['timestamp'])),e['sourceID'],e.get('sourceInstance',1)].append(e)
    pc=[100*(e.get('amount',0)+e.get('absorbed',0))/e['maxHitPoints'] for e in H if e.get('maxHitPoints',0)>1000]
    print(run,r['level'],'warbringer casts',dict(ec),'hits',len(H),'impacts',len(g),'pct',[round(x) for x in sorted(pc)][-12:],'unmit M',sorted({round(e.get('unmitigatedAmount',0)/1e6,2) for e in H})[-4:],'stops',Counter(e.get('extraAbilityGameID') for e in r['ints'] if e.get('extraAbilityGameID') in SP or npc.get(e['targetID'],{}).get('gameID')==245146))
for a in sys.argv[1:]:
    p,run=a.rsplit(':',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        R=c.execute('select t,guid,round(100.0*(health_removed+absorbed)/max_hp),original,source,outcome from damage_taken where run_id=? and instance_id=? and spell=1247030 order by t',(run,i)).fetchall()
        print(rt,i,'hits',len(R),[(round((t-s)/1000,1),p2,round(o/1e6,2)) for t,g,p2,o,so,oc in R][:8])
