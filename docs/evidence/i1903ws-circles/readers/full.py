"""full.py FILE INSTANCE NAME SECOND BEFORE [AFTER]: every row of a member (samples, casts, events in full, hits) before a second of its key."""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); i=int(sys.argv[2]); n=sys.argv[3]; s=float(sys.argv[4]); b=float(sys.argv[5]); a=float(sys.argv[6]) if len(sys.argv)>6 else .1
z,=c.execute('select started_ms from keystone_run where instance_id=?',(i,)).fetchone()
g,=c.execute('select guid from bot where name=?',(n,)).fetchone()
t=z+s*1000; w=(g,t-b*1000,t+a*1000); o=[]
for x,px,py,h,m,f,sp in c.execute('select t,x,y,hp,max_hp,flags,spell from member_sample where guid=? and t between ? and ?',w): o.append((x,0,f'S {px/100:.1f},{py/100:.1f} hp {100*h/m:.0f} flags {f} cast {sp}'))
for x,sp,d in c.execute('select t,spell,damage from damage_taken where guid=? and t between ? and ?',w): o.append((x,1,f'HIT {sp} {d}'))
for x,fe,ty,p in c.execute('select t,feature,type,payload from event_row where guid=? and t between ? and ? order by id',w): o.append((x,2,f'E {fe} {ty} {p}'))
for x,k,l in sorted(o,key=lambda r:r[0]): print(f'{(x-t)/1000:6.2f} {l}')
