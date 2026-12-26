#!/usr/bin/env python3
"""What strikes a totem first and last in an archive: spell, spec, seconds after the summon, was the totem the member's target. FILE ENTRY"""
import sys,sqlite3,collections as C
from log import q
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); e=int(sys.argv[2]); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
spec={g:(s,r) for g,s,r in d.execute('select guid,spec,role from keystone_member')}
D=C.defaultdict(list); H={}
for t,g,sp,u,i,a in d.execute('select t,guid,spell,target,instance_id,amount from damage_done where run_id=? and target in (select id from unit where entry=?) order by t',(rn,e)): D[i,u].append((t,g,sp,a))
for t,s,i in d.execute('select t,source,instance_id from damage_taken where run_id=? and spell in (1246825,1309931) order by t',(rn,)): H.setdefault((i,s),t-(420 if e==248666 else 2500))
F=C.Counter();L=C.Counter();T=C.defaultdict(list)
for k,v in D.items():
    v=[z for z in v if z[3]]
    if not v: continue
    s=H.get(k); F[v[0][2]]+=1; L[v[-1][2],spec.get(v[-1][1],('?',))[0]]+=1
    if s: T[v[0][2]].append((v[0][0]-s)/1e3)
print('first',[(k,n,q(T[k])) for k,n in F.most_common(25)]); print('last',L.most_common(30))
