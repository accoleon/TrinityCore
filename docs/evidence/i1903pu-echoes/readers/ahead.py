"""What a healer cast between accepting the dispel order of an aura that takes all its bearer's health and carrying it out, on every key.
Then the Cryo Surge 1239871 ticks on members that do not carry the aura 1239860, by the time since it came. ahead.py DB:RUN [ROUTE]"""
import json,sqlite3,sys
from collections import Counter,defaultdict as D
p,run=sys.argv[1].rsplit(':',1); run=int(run); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); n=Counter(); ahead=Counter(); nb=Counter(); auras=0; keys=0; only=sys.argv[2] if len(sys.argv)>2 else ''
for k,i,s,rt in c.execute("select id,instance_id,started_ms,route from keystone_run where run_id=?",(run,)).fetchall():
    if only and rt!=only: continue
    if c.execute("select count(*) from event_row where run_id=? and instance_id=? and type='applied' and payload like '%1239860%'",(run,i)).fetchone()[0]==0: continue
    keys+=1
    heal=[g for g, in c.execute("select guid from keystone_member where keystone_run=? and role='healer'",(k,))]; open_={}; app={}
    for t,g,ty,pl in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and type in ('order','blow_heal','applied','ended') order by id",(run,i)):
        d=json.loads(pl)
        if ty=='order' and d.get('kind')=='dispel' and g in heal and (d.get('loss_pct') or 0)>=100:
            if d['state']=='accepted': n['accepted']+=1; open_[g]=d['order_id']
            elif open_.get(g)==d['order_id'] and d['state']!='issued': open_.pop(g); n[d['state']+(' '+d['reason'] if d['state']=='refused' else '')]+=1
        elif ty=='blow_heal' and g in open_ and d['what'] in('tank_first','cast'): ahead[d['what']]+=1
        elif ty=='applied' and d.get('aura')==1239860: app[d['app']]=[t,None,d['target_guid']]; auras+=1
        elif ty=='ended' and d.get('app') in app: app[d['app']][1]=t
    for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1239871',(run,i)):
        live=[a for a in app.values() if a[0]-300<=t<=(a[1] or a[0]+10000)+300]
        if any(a[2]==g for a in live) or not live: continue
        age=t-min(a[0] for a in live); nb['up to 0.6 s' if age<=600 else 'to 1.5 s' if age<=1500 else 'later']+=1
print(p,'keys',keys,'deadly dispel orders of healers',dict(n),'| timed heals cast ahead of one',dict(ahead),'| auras',auras,'ticks on neighbours',dict(nb))
