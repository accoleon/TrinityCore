"""tender.py DB: per key when the far caster of the first gather is first interrupted and first stands within 12 yd of the tank, beside the summoner's death, its channels and the outcome."""
import sqlite3,json,math,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]; un=dict(d.execute('select id,name from unit')); R=[]
for k,i,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
    near=None
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='stand_pack' and t between ? and ? order by t",(rn,i,st+38000,st+110000)):
        j=json.loads(p)
        for u in (j.get('units') or '').split(';'):
            a=u.split(':')
            if a[0]=='241814' and near is None and math.hypot(float(a[1])-j['tank_x'],float(a[2])-j['tank_y'])<12: near=round((t-st)/1000,1)
    kick=next(((round((t-st)/1000,1)) for t,p in d.execute("select t,payload from event_row where run_id=? and feature='controller' and type='order' and t>? and payload like '%241814%' and payload like '%\"state\":\"landed\"%' and payload like '%\"kind\":\"kick\"%' order by t",(rn,st+30000)) if d.execute('select 1 from keystone_member where keystone_run=? and name=?',(k,json.loads(p)['bot'])).fetchone()),None)
    sp=[(b,e) for u,b,e in d.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?',(rn,i,st+60000)) if un.get(u)=='Spirit of Hunger'][0]
    ch=[];
    for t, in d.execute('select distinct t from damage_taken where run_id=? and instance_id=? and spell=1238725 and t<? order by t',(rn,i,st+150000)):
        if not ch or t-ch[-1][-1]>2600: ch.append([t])
        else: ch[-1].append(t)
    dead=d.execute("select count(*) from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t<?",(rn,i,st+150000)).fetchone()[0]
    R.append((near or 999,k,kick,round(((sp[1] or 0)-sp[0])/1000,1) if sp[1] else None,len(ch),dead))
for r in sorted(R): print('at the stack',r[0],'| key',r[1],'| first interrupt',r[2],'| Spirit of Hunger lived',r[3],'s | Feast of Misery channels',r[4],'| deaths by second 150',r[5])
