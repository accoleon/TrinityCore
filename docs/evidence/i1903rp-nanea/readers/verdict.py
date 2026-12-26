#!/usr/bin/env python3
"""verdict.py FILE.sqlite: every party's first fight with Loa Speaker Nanea beside its log: seconds, half-second waves of Volatile Flames, the life of the
totems of each summon by the order they die, deaths; then the medians by group."""
import sys,sqlite3,pathlib,statistics as S,collections as C
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/'i1903ph/readers'))
from lg import load
RUN={'log-24953478':24953478,'log-23320902':23320902,'log-24460440':24460440,'blood':26968381}
def ranks(lives):       # (start, life) of a fight's totems, three a summon
    lives.sort(); out=[[],[],[]]; g=[]
    for z in lives+[(1e12,0)]:
        if g and z[0]-g[0][0]>12:
            for r,l in enumerate(sorted(x[1] for x in g)[:3]): out[r].append(l)
            g=[]
        g.append(z)
    return out
def waves(ts): return len({int(t*2) for t in ts})
LOG={}
for rt,run in RUN.items():
    o=load(run); gid=lambda i:(o['act'].get(i) or {}).get('gameID')
    dd=o['ev']['DamageDone','Friendlies']; na=[e['s'] for e in dd if gid(e.get('targetID'))==244889]; a,b=min(na),max(na)
    fl=[e for e in o['ev']['DamageTaken','Friendlies'] if e.get('abilityGameID')==1309931 and e.get('targetID') in o['pl'] and a<=e['s']<=b+1]
    D=C.defaultdict(list); F=C.defaultdict(list)
    for e in dd:
        if gid(e.get('targetID'))==272074 and (e.get('amount') or 0)>0: D[e.get('targetInstance',0)].append(e['s'])
    for e in fl: F[e.get('sourceInstance',0)].append(e['s'])
    # Three totems appear at once: those of one summon share the earliest sign of one of them.
    st={u:min([v[0]]+([F[u][0]-2.5] if u in F else [])) for u,v in D.items()}
    lives=[]
    for u,v in D.items():
        s=min(x for x in st.values() if abs(x-st[u])<6); lives.append((s,max(v)-s))
    LOG[rt]=(b-a,waves(e['s'] for e in fl),ranks(lives))
med=lambda v:S.median(v) if v else float('nan')
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
G=C.defaultdict(list); AT=[]
for i,s0,rt in d.execute('select instance_id,started_ms,route from keystone_run order by instance_id').fetchall():
    row=d.execute('select begin_ms,end_ms,end_by from creature_combat join unit on unit.id=unit where creature_combat.instance_id=? and entry=244889 order by begin_ms',(i,)).fetchone()
    if not row or rt not in LOG or not row[1]: print(i,rt,'no fight with her that ends'); continue
    b,e,by=row
    T=C.defaultdict(list); F=C.defaultdict(list)
    for t,u in d.execute('select t,target from damage_done join unit on unit.id=target where damage_done.instance_id=? and entry=272074 and amount>0 and t between ? and ?',(i,b,e)): T[u].append(t/1e3)
    for t,u in d.execute('select t,source from damage_taken where instance_id=? and spell=1309931 and t between ? and ?',(i,b,e)): F[u].append(t/1e3)
    st={u:min([min(v)]+([min(F[u])-2.5] if u in F else [])) for u,v in T.items()}
    lives=[(s:=min(x for x in st.values() if abs(x-st[u])<6),max(v)-s) for u,v in T.items()]
    dead,=d.execute('select count(*) from damage_taken where instance_id=? and killed=1 and t between ? and ?',(i,b,e+3000)).fetchone()
    w=waves(t for v in F.values() for t in v); r=ranks(lives); L=LOG[rt]; sec=(e-b)/1e3
    AT.append((rt,len(lives)//3,w)); print(f'{i:2} {rt:13} {by:8} {sec:4.0f} s ({sec/L[0]:.2f} of the log)  deaths {dead:2}  waves {w:2} (log {L[1]})  life by order {[round(med(x),1) for x in r]}')
    G[rt].append((sec,w,r,by,dead))
print()
for rt,v in G.items():
    L=LOG[rt]; al=[x for q in v for y in q[2] for x in y]; la=[x for y in L[2] for x in y]; th=[x for q in v for x in q[2][2]]
    print(f'{rt:13} first tries won {sum(q[3]=="yielded" for q in v)} of {len(v)}, without a death {sum(q[3]=="yielded" and not q[4] for q in v)}; life median {med(al):.1f} / log {med(la):.1f} = {med(al)/med(la):.2f}; third {med(th):.1f} / {med(L[2][2]):.1f} = {med(th)/med(L[2][2]):.2f}; waves median {med([q[1] for q in v])} / {L[1]} = {med([q[1] for q in v])/L[1]:.2f}; seconds {med([q[0] for q in v]):.0f} / {L[0]:.0f} = {med([q[0] for q in v])/L[0]:.2f}')
print('summons a fight: log',{r:len(L[2][0]) for r,L in LOG.items()},'wave',[(r[-8:],n) for r,n,_ in AT])
