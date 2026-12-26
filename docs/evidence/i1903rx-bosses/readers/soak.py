import sqlite3,json,sys,math
from dl import fights,nm
db,inst,lo,hi=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
d=sqlite3.connect(f'file:../db/{db}.sqlite?mode=ro',uri=True)
F=[f for f in fights(d,3208) if f[2]==inst and f[1]==3 or (db!='live' and f[2]==inst)][0]; eid,run,inst,a,e,res,ks=F
M={g:n[:6] for g,n in d.execute('select guid,name from keystone_member where keystone_run=?',(ks[0],))}
L=[]
for t,g,ty,p in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and (type like 'soak%' or type='order' or feature='hold' or type in ('arena_walk_in','arena_in','wanderer','root_order'))",(run,inst,a+lo*1000,a+hi*1000)):
    q=json.loads(p)
    if ty=='order' and q.get('kind') not in('soak','hold','tank'): continue
    L.append((t,M.get(g,q.get('bot','?')[:6]),ty,json.dumps({k:(round(v,1) if isinstance(v,float) else v) for k,v in q.items() if k not in ('instance_id','party','order_id','attempt','replaces','spell_name','group','target_guid')})[:300]))
for t,g,sp,hr,mx,k in d.execute('select t,guid,spell,health_removed,max_hp,killed from damage_taken where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,a+lo*1000,a+hi*1000)):
    if g in M: L.append((t,M[g],'HIT','%s %d%% %s'%(nm(sp),100*hr/mx,'KILLED' if k else '')))
if '-p' in sys.argv:
    for t,g,x,y,h,mx,f,s in d.execute('select t,guid,x/100.0,y/100.0,hp,max_hp,flags,spell from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,inst,a+lo*1000,a+hi*1000)):
        if g in M: L.append((t,M[g],'@','(%.0f,%.0f) %d%% fl%s sp%s edge-circle %.1f'%(x,y,100*h/mx,f,s,math.hypot(x-4587.5,y+5209.5))))
for t,g,ty,s in sorted(L): print('%.1f'%((t-a)/1000),g,ty,s)
