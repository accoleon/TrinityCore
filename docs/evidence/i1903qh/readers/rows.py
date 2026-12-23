# usage: rows.py <db> <encounter> : the cooldown_plan rows of a fight, one line a plan
import sqlite3,json,sys
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); eid=int(sys.argv[2])
i,o,e=c.execute('select instance_id,opened_ms,ended_ms from encounter where id=?',(eid,)).fetchone()
last=None
for t,p in c.execute("select t,payload from event where subsystem='Group' and feature='controller' and type='cooldown_plan' and t between ? and ? order by id",(o-3000,e)):
  d=json.loads(p)
  if d['instance']!=i: continue
  s=(t-o)/1000; w={1242860:'Maul',1297792:'Onsl'}.get(d['driver'],d['driver'])
  k=(round(s,1),d['what'] if d['what']!='expected' else 'plan')
  if k!=last: print('\n%6.1f %s %s'%(s,d['what'],d.get('reason','')),end=':'); last=k
  print(' %s@%.0f%s w%dk p%dk c%.2f'%(w,s+d['eta_ms']/1000,'*' if d['what']=='expected' else '',d['weight']/1000,d['projected']/1000,d.get('cover',0)),{31821:'AM',97462:'RC',51052:'AMZ'}.get(d.get('spell'),''),d.get('status','') if d['what'] in('outcome','issued') else '',end=';')
print()
