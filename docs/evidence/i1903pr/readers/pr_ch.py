import sqlite3,json
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
W={'aa':(1797992527196,1797992702261,95),'ab':(1797992498649,1797992689316,100),'ad':(1797992668104,1797992842974,110)}
t0,g=W['aa'][0],97
last=None
for t,f,ty,x,y,p in db.execute("select t,feature,type,x,y,payload from event where run_id=3 and guid=? and t between ? and ? and x is not null order by t",(g,t0+99800,t0+102500)):
    if f in('owner','encounter','avoid','steer') or last!=(round(x),round(y)): print('%.2f'%((t-t0)/1000),f,ty,'%.1f,%.1f'%(x,y),p[:150] if f in('owner','encounter','avoid','steer') else '')
    last=(round(x),round(y))
print('--- slams: circle, boss, landing of the throw, time left')
for k,(t0,t1,g0) in W.items():
  for role,g in(('Arms',g0+2),('Rog',g0+4)):
    for t,p in db.execute("select t,payload from event where run_id=3 and guid=? and t between ? and ? and subsystem='Combat' and feature='knockback' and type='started' and payload like '%1297794%' order by t",(g,t0,t1)).fetchall():
      d=json.loads(p)
      hz=db.execute("select t,payload from event where run_id=3 and guid between ? and ? and t between ? and ? and feature='avoid' and type='hazard' and payload like '%1297797%' order by t limit 1",(g0,g0+4,t-500,t+3000)).fetchone()
      h=json.loads(hz[1]) if hz else {}
      back=None
      for tt,x,y in db.execute("select t,x,y from event where run_id=3 and guid=? and t>? and t<? and x is not null and subsystem='Combat' and feature='damage' and type='done' and payload like '%\"kind\":\"melee\"%' order by t",(g,t+900,t+15000)): back=(tt-t)/1000; break
      print(k,role,'%.1f'%((t-t0)/1000),'boss %.1f,%.1f'%(d['origin_x'],d['origin_y']),'slam %.1f,%.1f'%(h.get('hazard_x',0),h.get('hazard_y',0)),'to %.1f,%.1f'%(d.get('to_x') or 0,d.get('to_y') or 0),'first melee swing after %.2fs'%(back or -1))
