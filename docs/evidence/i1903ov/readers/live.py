import sqlite3,json,sys,collections as C,time
d=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903ov/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
print('run',rn); now=d.execute('select max(t) from event_row').fetchone()[0]
for r in d.execute('select id,route,started_ms,result,elapsed_ms,deaths,forces,forces_need from keystone_run where run_id=?',(rn,)): print(r[0],r[1],'at',round((now-r[2])/1000),'s',r[3:])
W=C.defaultdict(list)
for x in d.execute("select payload from event_row where run_id=? and type='defensive_worth'",(rn,)):
    p=json.loads(x[0]); W[p['spell'],p['tank']].append(p)
S=lambda v:sorted(v)[len(v)//2]
for k,v in sorted(W.items(),key=lambda x:-len(x[1])): print(k,len(v),*(f"{q} {S([p[q] for p in v]):.0f}" for q in('worth_pct','loss_pct','bar_pct','ahead_pct','hp_pct','heal_pct_sec','samples')),'deadly',sum(p['deadly'] for p in v))
O=C.Counter((p['kind'],p['state'],p.get('reason'),p['spell'],p.get('driver_spell')==p['spell']) for p in (json.loads(x[0]) for x in d.execute("select payload from event_row where run_id=? and feature='controller' and type='order' and payload like '%\"kind\":\"defensive\"%'",(rn,))))
for k,v in O.most_common(45): print(k,v)
