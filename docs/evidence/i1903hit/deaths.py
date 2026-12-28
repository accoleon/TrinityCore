import sqlite3
AU={118038:'DbtS',97463:'Rally',23920:'SpellRefl',386208:'DefStance',202168:'IV',5277:'Evas',31224:'Cloak',1966:'Feint',185311:'CVial',198589:'Blur',196718:'Dark',108271:'Astral',47585:'Disp',19236:'DespPr',586:'Fade',22812:'Bark',61336:'SI',642:'DS',498:'DP',98007:'SLT',325174:'SLT',114052:'Asc',108416:'x',120954:'FB',115176:'Zen',122278:'DH',122783:'DM',1022:'BoP',6940:'BoS',116849:'LC'}
for db in('zaz','zba','zbb','zbc'):
  c=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True)
  U=dict(c.execute('select id,name from unit'))
  for kr,inst,m in c.execute('select id,instance_id,started_ms from keystone_run').fetchall():
    mem={g:sp for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kr,))}
    ks=c.execute('select t,guid,source,spell from damage_taken where instance_id=? and killed=1 order by t',(inst,)).fetchall()
    ks=[k for k in ks if k[1] in mem]
    for i,(t,g,src,sp) in enumerate(ks):
      if sum(1 for k in ks if abs(k[0]-t)<20000)>2: continue   # wipe
      hits=c.execute('select t,spell,source,health_removed,max_hp,hp from damage_taken where guid=? and t between ? and ? and health_removed>max_hp*0.05 order by t',(g,t-8000,t)).fetchall()
      au=[]
      for s,n in AU.items():
        r=c.execute('select max(t) from member_aura where guid=? and spell=? and what=0 and t between ? and ?',(g,s,t-150000,t)).fetchone()[0]
        if r: au.append(f'{n}-{(t-r)/1000:.0f}s')
      print(db,'a'+chr(96+inst),f'{(t-m)/1000:.0f}',mem[g],U.get(src),sp,'|',' '.join(f'{(q[0]-t)/1000:.1f}:{q[1]}:{100*q[3]/q[4]:.0f}>{100*q[5]/q[4]:.0f}' for q in hits[-9:]),'|',' '.join(au))
