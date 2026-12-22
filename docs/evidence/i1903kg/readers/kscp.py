"""kscp.py: combo points Killing Spree gives back (1235074) a cast and when, every log"""
from lib import *
for x in RUNS:
    try: r=ref(x); pl=r.players()
    except Exception: continue
    ev=[]
    for dt in('Resources','Casts','Healing'):
        try: ev+=[e for e in r.events(dt,'Friendlies',check=False) if e.get('abilityGameID')==1235074]
        except BaseException as q: pass
    ks=[e for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e['abilityGameID']==51690]
    if ks: print(x,len(ks),'casts, 1235074 events',len(ev),ev[:1]); 
    G=defaultdict(int)
    for k in ks: G[len({e['timestamp'] for e in ev if 0<=e['timestamp']-k['timestamp']<=3000})]+=1
    if ks: print(dict(G),[e['timestamp']-ks[0]['timestamp'] for e in ev if 0<=e['timestamp']-ks[0]['timestamp']<=3000])
