"""Feeds the logged ability uses to roll models and compares the expected Slayer's Strikes with the logged ones; also ours."""
from lib import *
import sqlite3,random
exec(open('ss3.py').read().split('def attr')[0].split('import sqlite3,bisect')[1])
def expect(U,C,flat,icd=0.5,cleave=True):
    N=30; tot=0
    for _ in range(N):
        k=0; ready=-1e9
        for t,n,g,_x in U:
            for i in range(len(g) if (n=='Cleave' and cleave) else 1):
                if t<ready: continue
                k+=1
                if random.random()<(.25 if flat else C*k): tot+=1; k=0; ready=t+icd*1000
    return tot/N
def run(name,L):
    for lab,kw in (('flat 25',dict(C=0,flat=True)),('growing C=.0847',dict(C=.0847,flat=False)),('growing, Cleave one roll',dict(C=.0847,flat=False,cleave=False))):
        e=[expect(U,**kw) for U,_ in L]; print(f"{name:10} {lab:26} expected {sum(e):6.0f} logged {sum(s for _,s in L)}", ' '.join(f'{a:.0f}/{s}' for a,(_,s) in zip(e,L)))
if __name__=='__main__':
    R=[]
    for x in RUNS:
        try: r=ref(x); pl=r.players()
        except Exception: continue
        for a,v in pl.items():
            if v['spec']!='Warrior-Arms': continue
            ev=[(e['timestamp'],e['abilityGameID'],(e['targetID'],e.get('targetInstance'))) for e in r.events('DamageTaken','Enemies',check=False) if e.get('sourceID')==a and e['type']=='damage' and not e.get('tick')]
            if len(ev)<500: continue
            R.append((uses(ev),sum(s==445579 for _,s,_g in ev)))
    run('logs',R)
    c=sqlite3.connect('file:jw/jw.sqlite?mode=ro',uri=True); L=[]
    for g in range(99,156,5):
        ev=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=7 and guid=? and feature='damage' and type='done' order by t,id",(g,))]
        ev=[(t,d['spell'],d['target_guid']) for t,d in ev if d['kind']!='periodic']
        L.append((uses(ev),sum(s==445579 for _,s,_g in ev)))
    run('ours',L)
    print('uses by ability, logs',Counter(u[1] for U,_ in R for u in U)); print('ours',Counter(u[1] for U,_ in L for u in U))
