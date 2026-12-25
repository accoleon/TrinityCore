# healer dispel orders by spell and outcome, the rows that cast them, and how long the aura stood on its bearer (1239860). usage: disp.py DB RUN
import sys,sqlite3,json,collections as C,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); last={}
for i,p in d.execute("select instance_id,payload from event_row where run_id=? and type='order' and json_extract(payload,'$.kind')='dispel' order by t",(run,)):
    j=json.loads(p); last[i,j['order_id']]=j
print(C.Counter((j.get('spell_name') or j.get('spell'),j['state'],j.get('reason')) for j in last.values()).most_common(20))
print('cast by row',C.Counter(json.loads(p).get('row') for p, in d.execute("select payload from event_row where run_id=? and type='dispel_cast'",(run,))))
q=[]
for g,t in d.execute("select guid,t from event_row where run_id=? and type='applied' and payload like '%1239860%'",(run,)):
    e=d.execute("select min(t) from event_row where run_id=? and guid=? and type='ended' and t>=? and payload like '%1239860%'",(run,g,t)).fetchone()[0]
    if e: q.append((e-t)/1000)
if q: q.sort(); print('Cryo Surge on a member: n',len(q),'median',S.median(q),'p75',q[len(q)*3//4],'p90',q[len(q)*9//10],'mean',round(S.mean(q),2))
print('1239871 hits',d.execute("select count(*),sum(health_removed)/1000000 from damage_taken where run_id=? and spell=1239871",(run,)).fetchone())
