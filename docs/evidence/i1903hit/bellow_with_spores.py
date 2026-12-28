# every Bellow landing: each member's health before the first strike, whether Toxic Spores was on it, and the outcome
import sqlite3,json,collections
S=collections.Counter()
rows=[]
for db in('zaz','zba','zbb','zbc'):
  c=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True)
  for kr,i,m in c.execute('select id,instance_id,started_ms from keystone_run').fetchall():
    for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kr,)).fetchall():
      if sp in(104,268,250): continue
      hits=c.execute('select t,health_removed,max_hp,hp,absorbed,killed from damage_taken where guid=? and instance_id=? and spell in(1235125,1234681) order by t',(g,i)).fetchall()
      last=0
      for t,r,mx,hp,ab,k in hits:
        if t-last>9000:
          tox=c.execute('select max(t),sum(health_removed) from damage_taken where guid=? and spell=1234846 and t between ? and ?',(g,t-2100,t+2100)).fetchone()
          dead=c.execute('select min(t) from damage_taken where guid=? and killed=1 and t between ? and ?',(g,t,t+4000)).fetchone()[0]
          before=(hp+(r or 0))/mx if hp+r<=mx else 1
          rows.append((bool(tox[0]),before,r/mx,bool(dead)))
        last=t
def show(n,q):
  q=list(q)
  if q: print(n,len(q),'dead',sum(x[3] for x in q),'mean before %.2f'%(sum(x[1] for x in q)/len(q)),'mean blow %.2f'%(sum(x[2] for x in q)/len(q)),'blow>.65:',sum(x[2]>.65 for x in q),'dead of these',sum(x[3] for x in q if x[2]>.65))
show('with spores',(r for r in rows if r[0])); show('without',(r for r in rows if not r[0]))
