import sqlite3,json,re,subprocess
# For each press: the member's lowest health in the 12 s after, and what it would have been with the handed-over share kept.
T='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
d=sqlite3.connect('file:../bots-events.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]; keys=d.execute('select id,instance_id,started_ms,run_id from keystone_run where run_id=?',(rn,)).fetchall()
tank={r[0] for r in d.execute('select guid from keystone_member where spec in(250,268)')}
names=dict(d.execute("select name,guid from bot")) if 'name' in [r[1] for r in d.execute('pragma table_info(bot)')] else {}
dead=0;rows=[]
import collections
for t,i,g,p in d.execute("select t,instance_id,guid,payload from event_row where run_id=(select max(run_id) from keystone_run) and feature='rotation' and type='external_cast' and payload like '%\"spell\":6940,%' order by instance_id,t"):
    j=json.loads(p); k=next((a,s,rn) for a,ii,s,rn in keys if ii==i); m=j['target_guid']
    ho=[(tt,h,mx,r or 0,sp) for tt,h,mx,r,sp in d.execute('select t,hp,max_hp,health_removed,spell from damage_taken where run_id=? and guid=? and t between ? and ? order by t,id',(k[2],m,t,t+12000))]
    ab=d.execute('select sum(absorbed) from damage_taken where run_id=? and guid=? and t between ? and ?',(k[2],m,t,t+12000)).fetchone()[0]
    cum=0;lo=200;lw=200
    for tt,h,mx,r,sp in ho:
        after=h-r   # hp before or after is settled by the check below
        cum+=r*3/7
        lo=min(lo,100*h/mx); lw=min(lw,100*(h-cum)/mx)
    rows.append((k[0],round((t-k[1])/1000,1),j['target'],'tank' if m in tank else '',round(j['target_hp_pct']),round(lo),round(lw)))
for r in sorted(rows): print(*r)
print('would be at or under 0:',sum(r[-1]<=0 for r in rows),'under 20:',sum(r[-1]<20 for r in rows),'of',len(rows))
k=keys[0]; print(d.execute('select t,hp,health_removed,max_hp from damage_taken where run_id=? and instance_id=? order by t limit 400,6',(k[3],k[1])).fetchall())
