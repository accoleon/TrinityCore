"""deathsall.py ARCHIVE: every member death of the whole wave: seconds after the boss came into combat (after the key began when he never did), and the hits over 60000 of its last 2.5 s: seconds, source, spell, health removed and absorbed in thousands, place."""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); u={i:n for i,n in c.execute('select id,name from unit')}
for i,run,inst,st in c.execute("select id,run_id,instance_id,started_ms from keystone_run").fetchall():
  m={g:n for g,n in c.execute("select guid,name from keystone_member where keystone_run=?",(i,))}; G=','.join(map(str,m))
  b=c.execute("select min(begin_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name in ('Sentinel of Winter','Loa Speaker Nanea') and begin_ms>=?",(run,inst,st)).fetchone()[0]
  last=c.execute(f"select max(t) from member_sample where run_id=? and guid in ({G})",(run,)).fetchone()[0]
  if b: print(next(iter(m.values()))[-2:],'boss',round((b-st)/1000),'seen for',round((last-b)/1000))
  for t,g in c.execute(f"select t,guid from event_row where run_id=? and feature='death' and type='died' and t>=? and guid in ({G}) order by t",(run,st)).fetchall():
    x=c.execute("select t,source,spell,health_removed,absorbed,x/100.,y/100. from damage_taken where run_id=? and guid=? and t between ? and ? order by t",(run,g,t-2500,t+100)).fetchall()
    print('   ',m[g],round((t-(b or st))/1000,1),[(round((a-t)/1000,1),u.get(s),sp,h//1000,ab//1000,round(px),round(py)) for a,s,sp,h,ab,px,py in x if (h+ab)>60000][-5:])
