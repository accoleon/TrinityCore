# usage: amz.py <db>... : every Anti-Magic Zone cast of the keys: fight, order or own, the damage by school on the members in the 8 s after
import sqlite3,json,sys,collections
tot=collections.Counter()
for db in sys.argv[1:]:
  c=sqlite3.connect('file:%s?mode=ro'%db,uri=True); nm=dict(c.execute('select guid,name from bot'))
  enc=c.execute('select e.name,e.opened_ms,e.ended_ms,p.guid from encounter e join encounter_player p on p.encounter=e.id').fetchall()
  for g,t,p in c.execute("select guid,t,payload from event where feature='timeline' and type='group_cooldown' and payload like '%\"spell\":51052,%' order by t").fetchall():
    d=json.loads(p); e=next((n for n,o,x,q in enc if q==g and o<=t<=x),'trash')
    suffix=nm[g][6:]
    party=[k for k,n in nm.items() if n in [b+suffix for b in('Kedrel','Braev','Gelvein','Gouglor','Tethou')]]
    o=c.execute("select payload from event where guid=? and feature='controller' and type='order' and t between ? and ? and payload like '%\"spell\":51052%' order by t desc limit 1",(g,t-3000,t+50)).fetchone()
    how=json.loads(o[0]).get('reason') if o else '?'; w=json.loads(o[0]).get('window_id') if o else 0
    S=collections.Counter(); by=collections.Counter()
    for k in party:
      for q, in c.execute("select payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken'",(k,t,t+8000)):
        h=json.loads(q); S['phys' if h['school']==1 else 'magic']+=h['original']; by[(h['source'],h['spell'],h['school'])]+=h['original']
    m=S['magic']/max(1,sum(S.values())); tot[(e,'own' if how=='own' else 'order','magic<25%' if m<.25 else 'magic')]+=1
    print(db[-9:-7],'%-20s %-10s %-10s magic %3d%% of %5dk  %s'%(e,nm[g],how if how=='own' else 'order',100*m,sum(S.values())/1000,[(a[0][:22],a[1],v//1000) for a,v in by.most_common(3)]))
for k,v in sorted(tot.items()): print(k,v)
