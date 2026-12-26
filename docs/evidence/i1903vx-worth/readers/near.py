"""near.py FILE.sqlite INSTANCE MEMBER_NAME DIE_SECOND [BEFORE AFTER]: the member's projection and health, and every external line about it, over the seconds before its death."""
import sqlite3,sys,json
f,i,n,s=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]); B,A=(float(x) for x in (sys.argv[5:7] or (7,1)))
c=sqlite3.connect(f); z=c.execute('select started_ms from keystone_run where instance_id=?',(i,)).fetchone()[0]; t0=z+s*1000-B*1000; t1=z+s*1000+A*1000
g=c.execute('select guid from keystone_member where name=?',(n,)).fetchone()[0]; q=c.execute('select id from keystone_run where instance_id=?',(i,)).fetchone()[0]
h=[r[0] for r in c.execute("select guid from keystone_member where keystone_run=? and role='healer'",(q,))][0]
rows=[]
for t,now,pr,lo in c.execute('select t,now_pct,projected_pct,loss_pct from heal_projection where member=? and t between ? and ?',(g,t0,t1)): rows.append((t,f'projection now {now} projected {pr} loss {lo}'))
for t,x,y,hp,m,fl,sp in c.execute('select t,x,y,hp,max_hp,flags,spell from member_sample where guid=? and t between ? and ?',(g,t0,t1)): rows.append((t,f'MEMBER hp {100*hp/m:.0f}'))
for t,x,y,hp,m,fl,sp in c.execute('select t,x,y,hp,max_hp,flags,spell from member_sample where guid=? and t between ? and ?',(h,t0,t1)): rows.append((t,f'healer hp {100*hp/m:.0f} casts {sp}'))
for t,sp,hr,ab,m,k in c.execute('select t,spell,health_removed,absorbed,max_hp,killed from damage_taken where guid=? and t between ? and ?',(g,t0,t1)): rows.append((t,f'  hit {sp} {100*(hr+ab)/m:.0f}% {"KILLED" if k else ""}'))
for t,w,ty,p in c.execute("select t,guid,type,payload from event_row where guid in(?,?) and t between ? and ? and type not in('gate','walk')",(g,h,t0,t1)):
    j=json.loads(p)
    if ty in('external_wait','external_cast','external_release','external','external_refused','last_answer','defensive_worth','defensive_forecast','root_order','blow_heal','blow_order','fall') or (ty=='order' and (j.get('kind')=='external' or j.get('spell') in(6940,1022,633,471195,642,498,5277,31224))): rows.append((t,f"    {'H' if w==h else 'M'} {ty} "+str({a:(round(b) if isinstance(b,float) else b) for a,b in j.items() if a not in('by','bot','party','line','source')})[:330]))
for t,x in sorted(rows,key=lambda r:r[0]): print(f'{(t-z)/1000-s:6.1f} {x}')
