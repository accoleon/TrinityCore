#!/usr/bin/env python3
"""Deaths of members up to second CUT of each key, by what dealt the blow. FILE CUT"""
import sys,sqlite3,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); cut=float(sys.argv[2]); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
ent=dict(d.execute('select id,name from unit')); role=dict(d.execute('select guid,role from keystone_member')); R=C.defaultdict(list)
for k,i,s0,rt,party in d.execute('select id,instance_id,started_ms,route,party from keystone_run where run_id=? order by route,id',(rn,)).fetchall():
    L=[((t-s0)/1e3,role.get(g),sp,ent.get(s)) for t,g,sp,s in d.execute('select t,guid,spell,source from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t',(rn,i,s0,s0+cut*1000))]
    print(rt,party.split(',')[0][:14],len(L),' '.join('%d:%s:%s:%s'%z for z in L)); R[rt].append(len(L))
print({k:(sum(v),v) for k,v in R.items()})
