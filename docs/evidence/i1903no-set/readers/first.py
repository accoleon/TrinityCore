"""The first and second gather beside the log: living creatures and their health by 10 s; who dealt."""
import sqlite3,json,sys
sys.argv=['x']+sys.argv[1:]
rt=sys.argv[1]; lo,hi=int(sys.argv[2]),int(sys.argv[3]); 
exec(open('/tmp/nh/logs.py').read().split('def log(r)')[0])
import collections
x=ref(rt[-8:]); ev=x.events('DamageDone','Friendlies',lo-5,hi,check=False)
C=collections.defaultdict(list)
D=collections.defaultdict(lambda:[0]*40)

for e in ev:
    t=x.fs(e['timestamp'])
    if e.get('resourceActor')==2 and e.get('maxHitPoints',0)>1e6: C[(e['targetID'],e.get('targetInstance',0))].append((t,e['hitPoints'],e['maxHitPoints']))
    if t>=lo: D['all'][int((t-lo)//10)]+=e.get('amount',0)+e.get('absorbed',0)
print('log dealt M/s ',' '.join('%.1f'%(v/1e7) for v in D['all'][:(hi-lo)//10]))
f={u:v[0][0] for u,v in C.items()}; l={u:v[-1][0] for u,v in C.items()}
print('log living    ',' '.join('%3d'%sum(f[u]<=t<l[u] for u in C) for t in range(lo,hi,10)))
T='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
db=sqlite3.connect(f'file:{sys.argv[4] if len(sys.argv)>4 else T+"nl.sqlite"}?mode=ro',uri=True); run=db.execute('select max(run_id) from keystone_run').fetchone()[0]
for i,s,k in db.execute('select instance_id,started_ms,id from keystone_run where run_id=? and route like ?',(run,'%'+rt[-8:])).fetchall():
    M=db.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,)).fetchall()
    B=collections.defaultdict(lambda:[0]*60)
    for t,g,a in db.execute('select t,guid,amount from damage_done where run_id=? and instance_id=? and t between ? and ?',(run,i,s+lo*1000,s+hi*1000)): B[g][int((t-s-lo*1000)//10000)]+=a
    n=(hi-lo)//10
    print('ours',i,'dealt  ',' '.join('%.1f'%(sum(B[g][j] for g in B)/1e7) for j in range(n)))
    cc=db.execute('select unit,begin_ms,coalesce(end_ms,9e15) from creature_combat where run_id=? and instance_id=?',(run,i)).fetchall()
    print('      living    ',' '.join('%3d'%sum(b<=s+t*1000<e for u,b,e in cc) for t in range(lo,hi,10)))
    for g,nm,sp,ro in M: print('       ',sp,ro,' '.join('%.2f'%(v/1e7) for v in B[g][:n]))
