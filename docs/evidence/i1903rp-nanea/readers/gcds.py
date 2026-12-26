"""Casts of members while their target order names a totem and they have struck it: by spell, count and the totem's loss. FILE"""
import sqlite3,json,sys,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
import subprocess
T=C.defaultdict(lambda:[0,0,0]); tm=C.Counter()
for k,i,s0,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
    mem={n:(g,s,r) for g,n,s,r in d.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
    iv=[]; op={}
    for t,p in d.execute("select t,payload from event_row where instance_id=? and type='order' and payload like '%272074%' order by t",(i,)):
        j=json.loads(p)
        if j['kind']!='target': continue
        if j['state']=='fired': op[j['bot']]=(t,j['target_guid'])
        elif j['state'] in('landed','missed','refused','cancelled') and j['bot'] in op: a=op.pop(j['bot']); iv.append((j['bot'],a[0]-300,t,a[1]))
    for b,a,e,u in iv:
        g,s,r=mem[b]; tm[rt,s]+=(e-a)/1e3
        D=[(t,sp,am) for t,sp,am in d.execute('select d.t,d.spell,d.amount from damage_done d join unit u on u.id=d.target where d.guid=? and d.t between ? and ? and u.entry=272074',(g,a,e+200))]
        for t,p in d.execute("select t,payload from event_row where guid=? and type='cast_verified' and t between ? and ?",(g,a+300,e+300)):
            j=json.loads(p); q=T[rt,s,j['spell']]; q[0]+=1; q[1]+=max(0,j['hp_from']-j['hp_to']) if j['target_entry']==272074 else 0
for (rt,s),v in tm.items():
    print(rt,s,'seconds on totems %.0f'%v,'casts',' '.join('%d x%d %dk'%(sp,q[0],q[1]/1e3/q[0]) for (a,b,sp),q in sorted(T.items(),key=lambda z:-z[1][0]) if (a,b)==(rt,s)))
