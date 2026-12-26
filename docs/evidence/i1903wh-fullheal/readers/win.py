"""win.py DB inst_or_name t0 t1: healer casts, health and hits in a window (key seconds) of the fallen member."""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); who=sys.argv[2]; a,b=float(sys.argv[3]),float(sys.argv[4])
q,i,z=c.execute('select id,instance_id,started_ms from keystone_run where instance_id in (select instance_id from damage_taken where killed=1 and t-?0 between 0 and 0) or party like ?'.replace('?0','0'),(who+'%',)).fetchone() if not who.isdigit() else c.execute('select id,instance_id,started_ms from keystone_run where instance_id=?',(who,)).fetchone()
M={g:(n,r) for g,n,r in c.execute('select guid,name,role from keystone_member where keystone_run=?',(q,))}
R=[]
for g in M:
    for t,h,m,x,y,sp in c.execute('select t,hp,max_hp,x,y,spell from member_sample where guid=? and t between ? and ?',(g,z+a*1000,z+b*1000)):
        R.append((t,M[g][0][:10],'hp %.0f at %d,%d casting %s'%(100*h/m,x,y,sp)))
    for t,sp,hr,ab,h,m,k,kind in c.execute('select t,spell,health_removed,absorbed,hp,max_hp,killed,kind from damage_taken where guid=? and t between ? and ?',(g,z+a*1000,z+b*1000)):
        if m and ((hr or 0)+(ab or 0))/m>.05: R.append((t,M[g][0][:10],'HIT %s %s %.0f%% abs %.0f%% hp %.0f %s'%(sp,kind,100*(hr or 0)/m,100*(ab or 0)/m,100*(h or 0)/m,'KILLED' if k else '')))
    for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ?",(g,z+a*1000,z+b*1000)):
        if M[g][1]=='healer' or f in('rotation',) and ty in('last_answer','external_cast','full_heal'):
            if f in('move','movement','timeline'): continue
            R.append((t,M[g][0][:10],f'{f}/{ty} {p[:330]}'))
for t,n,s in sorted(R): print('%.2f'%((t-z)/1000),n,s)
