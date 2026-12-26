# the Brewmaster of 24460440: its first death before 125 s and the health it lost by source over the 30 s before it (a key without one: 60 to 90 s); the median over the keys, thousands
import sqlite3,sys,json,statistics as S,collections as C
for n in('oh','ok','ol'):
    d=sqlite3.connect(f'file:{n}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; N=dict(d.execute('select id,name from unit')); print('# i1903'+n); T=C.defaultdict(list); nd=0; F=[]
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
        g,=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()
        x=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(run,g,st,st+125000)).fetchone()[0]; e=x or st+90000; nd+=bool(x)
        if x: F.append((x-st)/1000)
        c=C.Counter()
        for u,s,h in d.execute('select source,spell,health_removed from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,e-30000,e)): c['Stagger' if s==124255 else (N.get(u) or '?')+(' melee' if not s else f' {s}')]+=(h or 0)/1000
        for k in c: T[k].append(c[k])
        print(f' key {inst}:',f'dead {(x-st)/1000:.0f} s' if x else 'lives',f'lost {sum(c.values()):.0f}k in 30 s:','; '.join(f'{k} {v:.0f}' for k,v in c.most_common(5)))
    print(f' tank dead before 125 s in {nd} of 10, median {S.median(F):.0f} s; median by source:','; '.join(f'{k} {S.median(v+[0]*(10-len(v))):.0f}' for k,v in sorted(T.items(),key=lambda z:-sum(z[1]))[:6]))
