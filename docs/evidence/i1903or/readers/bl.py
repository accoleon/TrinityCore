import sqlite3,json,statistics as S,collections as C
d=sqlite3.connect('file:../oq.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
R=[];sp=C.Counter()
for t,p in d.execute("select t,payload from event_row where run_id=? and type='order' and payload like '%\"kind\":\"blow\"%accepted%'",(run,)):
    j=json.loads(p)
    if j['state']!='accepted': continue
    g=j['target_guid']; L=j['land_in_ms']; pred=(j['health']-j['before'])+j['damage']   # net of heals under way
    q=d.execute('select sum(health_removed),sum(absorbed),max(killed) from damage_taken where run_id=? and guid=? and t>? and t<=?',(run,g,t,t+L+50)).fetchone()
    per=d.execute("select sum(health_removed+absorbed) from damage_taken where run_id=? and guid=? and t>? and t<=? and kind like '%period%'",(run,g,t,t+L+50)).fetchone()[0] or 0
    role=d.execute('select spec from keystone_member where guid=? limit 1',(g,)).fetchone()[0]
    for s, in d.execute("select distinct spell from damage_taken where run_id=? and guid=? and t>? and t<=? and kind like '%period%'",(run,g,t,t+L+50)): sp[s]+=1
    R.append((L,role,pred,(q[0] or 0)+(q[1] or 0),per,q[2],j['health']/j['max']))
print(len(R),C.Counter(x[1] for x in R)); print('periodic spells',sp.most_common(12))
for lo,hi in((0,2000),(2000,4000),(4000,7000),(7000,12500)):
    q=[x for x in R if lo<=x[0]<hi]
    if q: print(lo,hi,len(q),'taken all/pred',round(S.median(x[3]/x[2] for x in q),2),'periodic/pred',round(S.median(x[4]/x[2] for x in q),2),'health now',round(S.median(x[6] for x in q),2),'share taking >=0.8 pred',round(sum(x[3]>=.8*x[2] for x in q)/len(q),2),'killed',sum(x[5] or 0 for x in q))
print(d.execute("select distinct kind from damage_taken").fetchall())
