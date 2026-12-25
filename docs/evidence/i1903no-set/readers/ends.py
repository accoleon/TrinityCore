"""The first gather's creatures in the order they die: seconds, and the damage a second the party dealt and the living members by 10 s. python3 ends.py <archive> <run>"""
import sqlite3,sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903no/tree/docs/evidence/i1903no-set/readers')
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2])
N={'log-24953478':15,'log-24460440':15,'log-23320902':16,'log-23351536':18,'log-27677950':8}; SUMMON={245567,254923,254924}; OFF={0xbb,0xc9,0xcd,0xce,0xd0}
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
    if rt not in N: continue
    n=c.execute('select min(substr(name,-2)) from keystone_member where keystone_run=?',(k,)).fetchone()[0]; U={}
    for u,nm,low,e,b,en,hp in c.execute('select q.unit,u.name,u.low,u.entry,begin_ms,end_ms,end_hp from creature_combat q join unit u on u.id=q.unit where q.run_id=? and q.instance_id=? and begin_ms>? order by begin_ms',(run,i,s)):
        if e in SUMMON or low in OFF: continue
        x=U.setdefault(u,[nm,(b-s)/1000,None]); x[2]=(en-s)/1000 if en and not hp else None
    g=sorted(U.values(),key=lambda x:x[1])[:N[rt]]; D=[0]*18
    for t,a in c.execute('select t,amount from damage_done where run_id=? and instance_id=? and t between ? and ?',(run,i,s,s+179000)): D[int((t-s)//10000)]+=a
    print(rt[4:],n,'joined',' '.join('%d'%x[1] for x in g[::4]),'dies',' '.join(f"{x[0].split()[-1][:6]}{x[2]:.0f}" if x[2] else x[0].split()[-1][:6]+'?' for x in sorted(g,key=lambda x:x[2] or 999)),'| M/s',' '.join('%.1f'%(v/1e7) for v in D))
