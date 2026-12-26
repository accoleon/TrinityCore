"""Ridge: dps by member and share on the Rumbler by what lives: tail.py DB:RUN"""
import json,sys,sqlite3
from collections import defaultdict as D
L=json.load(open('logs.json')); DD=json.load(open('logs_dd.json'))
STEP=6
for run,ev in DD.items():
    r=L[run]; npc={a['id']:a for a in r['meta']['masterData']['actors']}; own={a['id']:a.get('petOwner') for a in npc.values()}
    sp={p['id']:p['icon'].split('-')[1][:6] for ps in r['meta']['playerDetails']['data']['playerDetails'].values() for p in ps}
    B=D(lambda:D(lambda:D(int)));
    for e in ev:
        if e['type']!='damage': continue
        s=e['sourceID']; s=own.get(s) or s
        if s not in sp: continue
        n=npc.get(e['targetID'],{}).get('name','?'); B[int((e['timestamp']-r['t0'])/1000//STEP)*STEP][sp[s]][n]+=e.get('amount',0)+e.get('absorbed',0)
    print(run,r['level'])
    for t in sorted(B):
        al=D(int)
        for m in B[t].values():
            for n,v in m.items(): al[n]+=v
        print(t,' '.join(f"{m}:{sum(B[t][m].values())/STEP/1e3:.0f}k/{100*B[t][m]['Terra Rumbler']/max(1,sum(B[t][m].values())):.0f}%" for m in sp.values()),[(n[:10],round(v/STEP/1e3)) for n,v in sorted(al.items(),key=lambda x:-x[1])[:3]])
