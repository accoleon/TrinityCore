"""P(Slayer's Strike 470-600 ms after a Cleave) by enemies struck, all logs, with the growing chance's prediction for a cap on the rolls"""
from lib import *
import random
exec(open('ss3.py').read().split('def attr')[0].split('import sqlite3,bisect')[1])
P=defaultdict(lambda:[0,0]); M={c:defaultdict(lambda:[0,0]) for c in(1,3,5,8,20)}; tot=Counter(); real=0
for x in RUNS:
    try: r=ref(x); pl=r.players()
    except Exception: continue
    for a,v in pl.items():
        if v['spec']!='Warrior-Arms': continue
        ev=[(e['timestamp'],e['abilityGameID'],(e['targetID'],e.get('targetInstance'))) for e in r.events('DamageTaken','Enemies',check=False) if e.get('sourceID')==a and e['type']=='damage' and not e.get('tick')]
        if len(ev)<500: continue
        S=[t for t,s,_ in ev if s==445579]; real+=len(S); U=sorted(uses(ev),key=lambda u:u[0])
        for u in U:
            if u[1]=='Cleave':
                n=min(len(u[2]),12); P[n][0]+=1; P[n][1]+=any(470<=t-u[0]<=600 for t in S)
        for cap in M:
            for _ in range(20):
                k=0; rd=-1e9
                for t,n,g,_x in U:
                    hit=0
                    for i in range(min(cap,len(g)) if n=='Cleave' else 1):
                        if t<rd: continue
                        k+=1
                        if random.random()<.0847*k: k=0; rd=t+500; hit=1; tot[cap]+=1/20
                    if n=='Cleave': z=M[cap][min(len(g),12)]; z[0]+=1; z[1]+=hit
print('n   log'+''.join(f'   cap{c}' for c in M))
for n in sorted(P): print(n,f"{P[n][1]}/{P[n][0]}={P[n][1]/P[n][0]:.2f}",' '.join(f'{M[c][n][1]/M[c][n][0]:.2f}' for c in M))
print('all strikes: logged',real,{c:round(v) for c,v in tot.items()})
