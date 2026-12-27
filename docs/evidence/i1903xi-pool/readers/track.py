"""track.py ARCHIVE KEY NAMEPREFIX FROM TO [ALL]: a member's place, speed and aimed place second by second, its casts, auras and rows"""
import sys,json,sqlite3,math
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
key,who,a,b=sys.argv[2],sys.argv[3],float(sys.argv[4]),float(sys.argv[5])
kid,inst,st=[r for r in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)) if c.execute('select name from keystone_member where keystone_run=? limit 1',(r[0],)).fetchone()[0].endswith(key)][0]
g=[x for x,n in c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)) if n.startswith(who)][0]
out=[];p=None
for t,x,y,z,hp,mx,fl,sp,tg in c.execute('select t,x,y,z,hp,max_hp,flags,spell,target from member_sample where guid=? and run_id=? and t between ? and ? order by t',(g,run,st+a*1000,st+b*1000)):
    v='' if not p or t==p[0] else f"{math.dist((x,y),p[1:3])/100/((t-p[0])/1000):.1f} yd/s"
    out.append((t,f"at {x/100:.0f} {y/100:.0f} {z/100:.0f} {v} hp {100*hp/mx:.0f}% flags {fl} spell {sp}")); p=(t,x,y)
skip=set(sys.argv[7].split(',')) if len(sys.argv)>7 else set()
for t,f,ty,pl in c.execute('select t,feature,type,payload from event_row where guid=? and run_id=? and t between ? and ? order by t',(g,run,st+a*1000,st+b*1000)):
    if ty in skip or f in skip: continue
    d=json.loads(pl); out.append((t,f"  {f}.{ty} "+' '.join(f"{k}={v}" for k,v in d.items() if v not in('',None,0,False) and k not in('group','instance_id'))[:int(sys.argv[6]) if len(sys.argv)>6 else 200]))
for t,s,w,dur in c.execute('select t,spell,what,duration_ms from member_aura where guid=? and run_id=? and t between ? and ?',(g,run,st+a*1000,st+b*1000)): out.append((t,f"  aura {s} what {w} {dur}"))
for t,l in sorted(out,key=lambda r:r[0]): print(f"{(t-st)/1000:.2f} {l}")
