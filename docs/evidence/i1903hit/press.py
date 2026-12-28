import sqlite3,json
cases=[('zbc','aa',391,262,108271),('zbb','an',313,264,108271),('zbc','aa',433,65,498),('zaz','aa',401,65,498),('zaz','af',490,264,108271),('zaz','af',524,71,118038),('zbb','an',1560,71,118038),('zba','aa',1467,71,118038),('zbb','ah',1409,71,118038),('zba','an',1226,71,118038),('zbb','aj',1627,71,118038),('zaz','an',1438,71,118038),('zaz','aj',1359,71,118038),('zbc','an',1409,71,118038),('zaz','ag',1430,71,118038),('zaz','ah',1503,71,118038),('zbc','ad',1675,71,118038)]
for db,k,t0,spec,sp in cases:
  c=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True)
  i=ord(k[1])-96
  kr,m=c.execute('select id,started_ms from keystone_run where instance_id=?',(i,)).fetchone()
  g=c.execute('select guid from keystone_member where keystone_run=? and spec=?',(kr,spec)).fetchone()[0]
  a=c.execute('select t from member_aura where guid=? and spell=? and what=0 and t between ? and ? order by abs(t-?) limit 1',(g,sp,m+(t0-6)*1000,m+(t0+6)*1000,m+t0*1000)).fetchone()
  if not a: print('==',db,k,t0,spec,'no press'); continue
  a=a[0]
  why=set()
  for t,ty,p in c.execute("select t,type,payload from event_row where guid=? and t between ? and ? and type in('order','last_answer','defensive_worth','guard_spent','cast_verified','defensive')",(g,a-2500,a+700)):
    j=json.loads(p)
    if j.get('spell')!=sp: continue
    if ty=='order': why.add(f"order {j['kind']} {j['state']} {j.get('reason')} proj {j.get('projected_pct') and round(j['projected_pct'])}")
    elif ty=='cast_verified': why.add('by '+str(j.get('ordered_by'))+' '+j['site'].split('Mgr')[-1])
    elif ty=='defensive_worth': why.add(f"worth {j['worth_pct']:.0f} loss {j['loss_pct']:.0f} bar {j['bar_pct']:.0f} hp {j['hp_pct']:.0f} deadly{int(j['deadly'])} end{int(j['endangered'])}")
    else: why.add(ty+' '+' '.join(f'{q}={v if not isinstance(v,float) else round(v)}' for q,v in j.items() if q in('hp_pct','planned_in_ms','projection_pct','worth_pct','drivers')))
  h=[f'{(t-a)/1000:.0f}:{s}:{100*r/mx:.0f}>{100*hp/mx:.0f}' for t,s,r,mx,hp in c.execute('select t,spell,health_removed,max_hp,hp from damage_taken where guid=? and t between ? and ? and health_removed>0.07*max_hp order by t',(g,a-5000,a+8000))]
  print('==',db,k,f'{(a-m)/1000:.0f}',spec,sp,'|',' ; '.join(sorted(why))[:520],'|',' '.join(h[:14]))
