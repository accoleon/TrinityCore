"""order_moments.py DB BOSS WINDOW: by party, each damage cooldown of that burst window: seconds from the boss's first blow at which it was issued, was to fire, and fired or was refused, with what held it."""
import sqlite3,json,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); boss,win=int(sys.argv[2]),int(sys.argv[3])
print('party spell issued due outcome second held')
for k,i in d.execute('select id,instance_id from keystone_run').fetchall():
    n=d.execute('select name from keystone_member where keystone_run=?',(k,)).fetchone()[0][-2:]
    b=d.execute('select min(begin_ms) from creature_combat c join unit u on u.id=c.unit where entry=? and instance_id=?',(boss,i)).fetchone()[0]
    if not b: continue
    o={}
    for t,p in d.execute("select t,payload from event_row where instance_id=? and type='order' and payload like '%\"burst\"%' and t between ? and ? order by t",(i,b-2000,b+40000)):
        q=json.loads(p)
        if q.get('window')!=win or q['spell'] not in(121471,114050,191634,107574,167105,227847,49028): continue
        x=o.setdefault(q['spell'],[q['spell_name'],'-','-','-','-','-'])
        if q['state']=='issued': x[1]=round((t-b)/1e3,1); x[2]=round((t-b+q['offset_ms']-q['from_window_ms'])/1e3,1)
        if q['state'] in('fired','expired','refused','failed'): x[3],x[4],x[5]=q['state'],round((t-b)/1e3,1),q.get('held') or '-'
    for v in o.values(): print(n,*v,sep=' | ')
