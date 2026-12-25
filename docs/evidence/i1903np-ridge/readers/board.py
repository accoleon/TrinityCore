# kick, stop, purge and dispel orders by spell and end state; Rumbling Ward 1296519 and Pulverize hits. usage: board.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); T=C.defaultdict(dict)
for i,p in d.execute("select instance_id,payload from event_row where run_id=? and type='order' and (payload like '%\"kind\":\"kick\"%' or payload like '%\"kind\":\"stop\"%' or payload like '%\"kind\":\"purge\"%' or payload like '%\"kind\":\"dispel\"%')",(run,)):
    j=json.loads(p); T[(j['kind'],j.get('spell_name') if j['kind']!='dispel' else j.get('aura'))][(i,j['order_id'])]=(j['state'],j['reason'])
for k,v in sorted(T.items(),key=lambda x:-len(x[1])): print(k,len(v),C.Counter(' '.join(x).strip() for x in v.values()).most_common(6))
print('interrupt outcomes',d.execute("select json_extract(payload,'$.spell'),json_extract(payload,'$.result'),count(*) from event_row where run_id=? and type='interrupt_outcome' group by 1,2 order by 3 desc limit 14",(run,)).fetchall())
for s in(1296519,1239871,1240280,1241464): print(s,d.execute("select count(*),count(distinct instance_id||'/'||guid),round(sum(damage)/1e6,1),sum(killed) from damage_taken where run_id=? and spell=?",(run,s)).fetchone())
