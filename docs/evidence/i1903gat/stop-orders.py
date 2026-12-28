import sqlite3,collections,json
P='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
for db in('zbb','zbc','zbd'):
  c=sqlite3.connect(f'file:{P}{db}.sqlite?mode=ro',uri=True)
  gid=dict(c.execute("select name,guid from bot"))
  tot=collections.Counter();gate=collections.Counter();un=collections.Counter()
  for t,p in c.execute("select t,payload from event_row where type='stop_order'").fetchall():
    d=json.loads(p); g=gid.get(d['bot']); sp=d['spell']; tot[sp]+=1
    done=c.execute("select 1 from event_row where guid=? and type in('cast_verified','cast_unverified') and t between ? and ? and payload like ? limit 1",(g,t-50,t+d['end_in_ms']+300,f'%"spell":{sp}%')).fetchone()
    if done: un[sp]+=1;continue
    for q, in c.execute("select payload from event_row where guid=? and type in('cast','cast_refused') and t between ? and ? and payload like ?",(g,t-50,t+d['end_in_ms']+300,f'%{sp}%')):
      e=json.loads(q)
      gate[(sp,e.get('gate') or e.get('what') or e.get('reason') or e.get('result'),e.get('why'))]+=1;break
    else: gate[(sp,'no line')]+=1
  print(db,'orders',sum(tot.values()),dict(tot),'\n  cast',dict(un),'\n  not',gate.most_common(12))
