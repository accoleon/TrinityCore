# ref.py [RUN ...] : the walk into The Hoardmonger in the stored references: which creatures came along, the tank's and the healer's casts,
# the pack's yards from the tank, whom the pack hits
import sys,json,math,collections as C,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ij/tree/docs/evidence/i1903dy/readers')
from lib import *
V='-v' in sys.argv
ids=[a for a in sys.argv[1:] if a[0]!='-'] or sorted([k for k,v in RUNS.items() if v>=19],key=lambda k:RUNS[k])
sp=mpc.Spells()
for rid in ids:
    try:
        r=ref(rid); pl=r.players(); act,ab=r.master()
        nm=lambda k:act.get(k[0],{}).get('name','?')
        dm=[e for e in r.events('DamageDone','Friendlies',0,700,check=False) if e['type']=='damage' and e.get('targetID') not in pl]
        tk=[e for e in r.events('DamageTaken','Friendlies',0,700,check=False) if e['type']=='damage' and e.get('targetID') in pl]
        cs=[e for e in r.events('Casts','Friendlies',0,700,check=False) if e.get('sourceID') in pl and e['type']=='cast']
    except Exception as x: print('##',rid,'ERR',repr(x)[:200]); continue
    first,last={},{}
    for e in dm:
        k=(e['targetID'],e.get('targetInstance') or 0); t=r.fs(e['timestamp']); first.setdefault(k,t); last[k]=t
    hit1={}
    for e in tk:
        k=(e.get('sourceID'),e.get('sourceInstance') or 0); hit1.setdefault(k,r.fs(e['timestamp']))
    bk=[k for k in first if nm(k)=='The Hoardmonger']
    if not bk: print('##',rid,'no boss'); continue
    B=min(min(first[k] for k in bk),min([hit1.get(k,1e9) for k in bk]))
    contact={k:min(first.get(k,1e9),hit1.get(k,1e9)) for k in set(first)|set(hit1) if k[0] in act}
    trash=[k for k in first if nm(k)!='The Hoardmonger' and act.get(k[0],{}).get('type')=='NPC']
    car=[k for k in trash if contact[k]<B+1 and last[k]>B+0.5 and contact[k]>B-120]
    prev=[k for k in trash if contact[k]<B-0.5 and k not in car]
    pend=max([last[k] for k in prev if contact[k]<B-1],default=0)
    c0=min([contact[k] for k in car],default=B)
    print(f"## {rid} +{RUNS[rid]} boss {B:.0f} s; carried {len(car)}: {dict(C.Counter(nm(k) for k in car))}; first contact {c0-B:.1f} s; the last other creature hit {pend-B:.0f} s")
    boss_end=max(last[k] for k in bk)
    print('   boss last hit',round(boss_end-B),' carried last hits', sorted(round(last[k]-B) for k in car))
    T=next(p for p,v in pl.items() if v['role']=='tank'); H=next(p for p,v in pl.items() if v['role']=='healer')
    P=r.positions()
    if not car: continue
    def cl(p,lo,hi): return ' '.join(f"{sp.name(e['abilityGameID'])}@{r.fs(e['timestamp'])-B:.0f}" for e in cs if e['sourceID']==p and lo<=r.fs(e['timestamp'])<=hi)
    for p,v in pl.items(): print('  ',v['spec'],cl(p,c0-6,B+3)[:900])
    h=C.Counter()
    for e in tk:
        t=r.fs(e['timestamp'])
        if c0<=t<=B and (e.get('sourceID'),e.get('sourceInstance') or 0) in car: h[pl[e['targetID']]['spec']]+=e.get('amount',0)+e.get('absorbed',0)
    print('   hit on the walk by carried (k):',{k:v//1000 for k,v in h.items()})
    dw=C.Counter()
    for e in dm:
        t=r.fs(e['timestamp'])
        if c0<=t<=B and (e['targetID'],e.get('targetInstance') or 0) in car: dw[pl.get(e['sourceID'],{}).get('spec') or pl.get(act.get(e['sourceID'],{}).get('petOwner'),{}).get('spec','?')]+=e.get('amount',0)
    print('   damage on carried before the boss (k):',{k:v//1000 for k,v in dw.items()})
    try:
        hl=C.Counter()
        for e in r.events('Healing','Friendlies',c0,B,check=False):
            hl[(pl.get(e['sourceID'],{}).get('spec'),pl.get(e['targetID'],{}).get('spec'))]+=e.get('amount',0)
        print('   healing',{f'{a}>{b}':v//1000 for (a,b),v in hl.most_common(8)})
    except Exception as x: print('   healing',repr(x)[:80])
    if V:
        for i in range(int(c0)-4,int(B)+6):
            tp=r.near(f"{T}.0",i,1.5)
            if not tp: continue
            q=[(nm(k)[:9],r.near(f"{k[0]}.{k[1]}",i,1.0)) for k in car if contact[k]<=i+1]
            d=[f"{n}:{math.dist(v[1:3],tp[1:3]):.0f}" for n,v in q if v]
            m=[f"{v['spec'][:6]}:{math.dist(x[1:3],tp[1:3]):.0f}" for p,v in pl.items() if p!=T and (x:=r.near(f'{p}.0',i,1.5))]
            print(f"   {i-B:5.0f} tank ({tp[1]:.0f},{tp[2]:.0f}) members {' '.join(m)} pack {' '.join(d)}")
