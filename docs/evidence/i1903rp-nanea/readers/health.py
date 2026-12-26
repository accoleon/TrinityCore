#!/usr/bin/env python3
"""FILE INST FROM TO: each member's health every second, each hit of 5 percent and more, the heals and defensives cast."""
import sqlite3,sys,json,collections as C
f,i,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
k,s0=d.execute('select id,started_ms from keystone_run where instance_id=? order by run_id desc',(i,)).fetchone()
mem={g:(n,r) for g,n,r in d.execute('select guid,name,role from keystone_member where keystone_run=? order by role,name',(k,))}
H={g:{} for g in mem}
for t,g,h,mh in d.execute('select t,guid,hp,max_hp from member_sample where instance_id=? and t between ? and ? order by t',(i,s0+a*1e3,s0+b*1e3)):
    if g in H: H[g][int((t-s0)/1e3)]=100*h//max(1,mh)
print('sec  '+' '.join(n[0][:7].rjust(7) for n in mem.values()))
R=C.defaultdict(list)
for t,g,sp,hr,ab,mh,k_ in d.execute('select t,guid,spell,health_removed,absorbed,max_hp,killed from damage_taken where instance_id=? and t between ? and ? order by t',(i,s0+a*1e3,s0+b*1e3)):
    if g in mem and (hr or 0)+(ab or 0)>=.05*(mh or 1): R[int((t-s0)/1e3)].append(f"{mem[g][0][:4]} {sp} {100*((hr or 0)+(ab or 0))//mh}%{'(abs %d)'%(100*(ab or 0)//mh) if ab else ''}{' DEAD' if k_ else ''}")
nm={}
for t,g,p in d.execute("select t,guid,payload from event_row where instance_id=? and feature='rotation' and type='cast' and t between ? and ? order by t",(i,s0+a*1e3,s0+b*1e3)):
    if g in mem:
        j=json.loads(p)
        if mem[g][1]=='healer' or j.get('target') in ('self',mem[g][0]): R[int((t-s0)/1e3)].append(f"<{mem[g][0][:4]} {j.get('name',j.get('spell'))}>{str(j.get('target',''))[:8]}")
for s in range(int(a),int(b)): print(s,' '.join(str(H[g].get(s,'')).rjust(7) for g in mem),'|',' '.join(R[s])[:420])
