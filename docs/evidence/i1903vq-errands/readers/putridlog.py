"""putridlog.py LOG...: Putrid Burst 1245593 and Hearty Bellow 1235125 hits on players per stored log: raw, share of maximum health, and pairs on one player within 3 s"""
import os,sys,statistics as S
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from track import *
from collections import defaultdict
P=[];B=[];both=[];n=0;raw=[];sp=[]
for rid in sys.argv[1:]:
    try: r=ref(rid); pl=r.players(); dt=list(r.events('DamageTaken','Friendlies',check=False))
    except Exception as e: print(rid,str(e)[:60]); continue
    H=defaultdict(list); k=0
    for e in dt:
        if e.get('targetID') not in pl or e.get('tick') or e.get('type')!='damage': continue
        a=e.get('abilityGameID')
        if a==1234846: sp.append(1)
        if a not in(1245593,1235125): continue
        m=e.get('maxHitPoints') or 1; x=e.get('amount',0)/m; (P if a==1245593 else B).append(x); H[e['targetID']].append((e['timestamp'],a,x)); k+=a==1245593
        if a==1245593: raw.append(e.get('unmitigatedAmount',0))
    n+=1
    if k: print(rid,'putrid hits',k)
    for g,v in H.items():
        for t,a,x in v:
            if a==1245593: both+=[(rid,pl[g]['spec'].split('-')[-1],round((t-u)/1000,1),round(x,2),round(y,2)) for u,b,y in v if b==1235125 and abs(u-t)<=3000]
q=lambda v:f"n {len(v)} median {S.median(v):.2f} max {max(v):.2f}" if v else 'none'
print('logs',n,'putrid',q(P),'raw',sorted(raw)[len(raw)//2] if raw else '-','hearty',q(B),'pairs',both)
