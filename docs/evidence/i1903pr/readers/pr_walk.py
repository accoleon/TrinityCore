import sqlite3,json,collections
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
W={'aa':(1797992527196,1797992702261,95),'ab':(1797992498649,1797992689316,100),'ad':(1797992668104,1797992842974,110)}
for k,(t0,t1,g0) in W.items():
  for role,g in (('Arms',2),('Rog',4)):
    print('==',k,role)
    for t,f,ty,x,y,p in db.execute("select t,feature,type,x,y,payload from event where run_id=3 and guid=? and t between ? and ? and subsystem='Combat' and feature='encounter' and type in('walk','move_ability') order by t",(g0+g,t0,t1)):
        d=json.loads(p); s=(t-t0)/1000
        if ty=='walk':
            if d['walk_s']>1.5: print('%6.1f (cyc %4.1f) walk %.1fyd %.1fs why %s used[%s] unused[%s] end %s noask[%s] max %.1f calls %d'%(s,(s-5)%65,d['walk_yd'],d['walk_s'],d['why'],d['used'],d['unused_why'],d['end'],d['no_ask'],d['max_yd'],d['calls']))
        else: print('%6.1f (cyc %4.1f)   ability %s why %s %.1f -> %s'%(s,(s-5)%65,d['name'],d['why'],d['walk_yd'],d['result']))
