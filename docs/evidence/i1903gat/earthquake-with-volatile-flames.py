import sqlite3,collections
P='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
# Earthquake 1247366 landings with Volatile Flames within 1.5 s before or after, by health before and outcome
R=collections.Counter()
for db in('zba','zbb','zbc','zbd'):
  c=sqlite3.connect(f'file:{P}{db}.sqlite?mode=ro',uri=True)
  spec=dict(c.execute("select guid,spec from keystone_member"))
  for g,i,t,hr,mh,hp,k in c.execute("select guid,instance_id,t,health_removed,max_hp,hp,killed from damage_taken where spell=1247366").fetchall():
    if spec.get(g) in(104,268,250): continue
    vf=c.execute("select count(*),sum(health_removed) from damage_taken where guid=? and spell=1309931 and t between ? and ?",(g,t-1500,t+1500)).fetchone()
    dead=c.execute("select 1 from damage_taken where guid=? and killed=1 and t between ? and ?",(g,t-50,t+2500)).fetchone()
    before=min(1,(hp+hr)/mh); b='hurt<85' if before<.85 else 'full'
    R[(b,min(vf[0],4),'dead' if dead else 'alive')]+=1
for k,v in sorted(R.items()): print(k,v)
