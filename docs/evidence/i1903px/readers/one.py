import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); inst,a,b,spec=map(int,sys.argv[2:6])
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; t0=c.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(R,inst)).fetchone()[0]
g=c.execute('select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=? and m.spec=?',(R,inst,spec)).fetchone()[0]
o=[]
for t,s,k,h,ab,hp,m,x in c.execute('select t,spell,kind,health_removed,absorbed,hp,max_hp,absorbs from damage_taken where run_id=? and guid=? and t between ? and ?',(R,g,t0+a*1000,t0+b*1000)): o.append((t,f'HIT {s} {k} -{100*(h or 0)/m:.0f}% abs {100*(ab or 0)/m:.0f}% [{x}] hp {100*hp/m:.0f}'))
for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and type in ('health_return','defensive_order','defensive_worth','defensive_hold','defensive_forecast','cast','burst_hold','held')",(R,g,t0+a*1000,t0+b*1000)): o.append((t,f'{f}.{ty} {p[:230]}'))
for t,h in c.execute('select t,hp*100.0/max_hp from member_sample where run_id=? and guid=? and t between ? and ?',(R,g,t0+a*1000,t0+b*1000)): o.append((t,f'hp {h:.0f}'))
for t,x in sorted(o): print(f'{(t-t0)/1e3:.2f} {x}')
