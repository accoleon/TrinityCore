import sqlite3,json,sys
i=int(sys.argv[1]); a=float(sys.argv[2]); b=float(sys.argv[3])
d=sqlite3.connect('file:%s?mode=ro'%(sys.argv[4] if len(sys.argv)>4 else '/tmp/qe/arch/qe.sqlite'),uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
st=d.execute('select started_ms,route from keystone_run where instance_id=? order by run_id desc',(i,)).fetchone(); print(st)
nm=dict(d.execute('select guid,name from bot'))
ent={(u):(e,n,l) for u,e,n,l in d.execute('select id,entry,name,low from unit')}
rows=[]
for t,g,f,ty,p in d.execute("select t,guid,feature,type,payload from event_row where t between ? and ? and (instance_id=? or guid in (select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.instance_id=?))",(st[0]+a*1000,st[0]+b*1000,i,i)):
    j=json.loads(p)
    if (f,ty)==('controller','order') and j.get('kind')=='target': rows.append((t,'ORDER %s %s %s %s#%s %s dmg %s'%(j['bot'],j['state'],j['reason'],j['target'],j['target_guid'],j['role'],j['damage'])))
    elif (f,ty) in (('controller','priority_enemy'),('controller','stand_focus'),('target','strike_walk'),('target','strike_covered'),('target','reach'),('target','assist'),('target','attack')): rows.append((t,'%s.%s %s %s'%(f,ty,nm.get(g),{k:v for k,v in j.items() if k not in('party','instance_id')})))
V=[u for u,x in ent.items() if x[0]==272074]
for u in V:
    r=d.execute('select min(t),max(t),x,y from creature_sample where unit=? and instance_id=? and t between ? and ?',(u,i,st[0]+a*1000-60000,st[0]+b*1000)).fetchone()
    if r[0]: rows.append((r[0],'++++ totem #%d at %.0f,%.0f'%(ent[u][2],r[2]/100,r[3]/100))); rows.append((r[1],'---- totem #%d last seen'%ent[u][2]))
for t,x in sorted(rows): print('%.1f'%((t-st[0])/1000),x[:230])
