#!/usr/bin/env python3
"""Area strikes that reach a totem in an archive: waves of one member's spell in 60 ms with 2 and more targets, one of them a totem. FILE"""
import sys,sqlite3,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
ent=dict(d.execute('select id,entry from unit')); T={u for u,e in ent.items() if e in (248666,272074)}; W={}; R=C.defaultdict(lambda:[0,0,0])
for t,g,sp,u,i in d.execute('select t,guid,spell,target,instance_id from damage_done where run_id=? and amount>0 order by t',(rn,)):
    k=(g,sp); w=W.get(k)
    if not w or t-w[0]>60:
        w=W[k]=[t,set(),False]
    w[1].add(u)
    if u in T: R[sp,ent[u]][0]+=1; R[sp,ent[u]][2]=max(R[sp,ent[u]][2],0)
    if len(w[1])>=2 and (w[1]&T) and not w[2]:
        w[2]=True
        for e in {ent[x] for x in w[1]&T}: R[sp,e][1]+=1
print('spell, totem: strikes on it, of them waves with other targets'); 
for k,v in sorted(R.items(),key=lambda z:-z[1][1])[:16]: print(k,v[:2])
