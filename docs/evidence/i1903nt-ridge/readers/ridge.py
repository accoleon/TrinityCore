import sys,os,sqlite3,pickle,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
print([c[1] for c in d.execute('pragma table_info(damage_done)')])
last=None
for part in (1,3):
  print('=== part',N[part])
  for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    if (part,route)!=last:
        last=(part,route); r=refs[logrun(route)]; L=log(route,refs); s,z=L['b'][part],L['b'][part+1]
        w=C.defaultdict(C.Counter)
        for k,u in r['U'].items():
            for e in u['ev']:
                if s<=e[0]<z: w[int((e[0]-s)//10)][k]+=e[1]
        print(route,'LOG %ds units struck/10s, M/s:'%(z-s),' '.join(f"{len(w[i])}:{sum(w[i].values())/1e7:.1f}" for i in range(int((z-s)//10)+1)))
    x=ours(d,run,inst,route,st)
    if not x or x['b'][part] is None: continue
    s=x['b'][part]; z=x['b'][part+1] or x['now']
    w=C.defaultdict(C.Counter)
    for t,u,a in d.execute("select t,target,amount from damage_done where run_id=? and instance_id=? and t between ? and ?",(run,inst,st+s*1000,st+z*1000)): w[int((t-st-s*1000)//10000)][u]+=a
    print('   ',inst,'%ds'%(z-s),' '.join(f"{len(w[i])}:{sum(w[i].values())/1e7:.1f}" for i in range(min(22,int((z-s)//10)+1))))
