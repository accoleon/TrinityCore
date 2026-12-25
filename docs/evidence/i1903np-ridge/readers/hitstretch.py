# hits in the stretch: the five own logs and the keys of DB RUN, for every member, a minute of the stretch. usage: hitstretch.py DB RUN SPELL..
import sys,sqlite3,pickle
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for sp in map(int,sys.argv[3:]):
    lo=[];oo=[]
    for r in ('blood','log-23320902','log-23351536','log-24460440','log-24953478'):
        x=log(r,refs); a,z=x['b'][0],x['b'][-1]; lo.append((sum(h[4]==sp and a<=h[0]<=z for u in refs[logrun(r)]['U'].values() for h in u['hit']),(z-a)/60))
    for i,r,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=?",(run,)).fetchall():
        x=ours(d,run,i,r,st)
        if not x: continue
        z=x['b'][-1] or x['now']
        oo.append((d.execute("select count(*) from damage_taken where run_id=? and instance_id=? and spell=? and t between ? and ?",(run,i,sp,st,st+z*1000)).fetchone()[0],z/60))
    f=lambda v:f"{sum(a for a,_ in v)/max(1,sum(b for _,b in v)):.1f} a minute (a key {[a for a,_ in v]})"
    print(sp,'logs',f(lo),'| ours',f(oo))
