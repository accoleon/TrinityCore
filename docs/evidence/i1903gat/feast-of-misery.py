import sqlite3
P='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
import sys
for db in sys.argv[1:]:
  c=sqlite3.connect(f'file:{P}{db}.sqlite?mode=ro',uri=True)
  for i,s,r in c.execute("select instance_id,started_ms,route from keystone_run order by route,instance_id").fetchall():
    rows=c.execute("select t,guid,source from damage_taken where instance_id=? and spell=1238725 and t<? order by t",(i,s+300000)).fetchall()
    w={}
    for t,g,src in rows:
      for key in w:
        if key[0]==src and t-key[1]<6000: break
      else:
        key=(src,t);w[key]=[]
      w[key].append(g)
    life=c.execute("select begin_ms,end_ms from creature_combat where instance_id=? and unit in(select id from unit where entry=245855) order by begin_ms",(i,)).fetchall()
    print(db,'a'+chr(96+i),(r or '')[-8:],'spirits',[((b-s)//1000,round(((e or b)-b)/1000)) for b,e in life],[f"{(k[1]-s)//1000}:{len(v)}/{len(set(v))}" for k,v in w.items()])
