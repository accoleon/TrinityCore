"""Per key: seconds between a walk held by its fighting creatures (`fought`) and the next decision; the gathers begun, their packs and seconds; the draws with the taunt or the pull beside a worn proc's creatures."""
import sqlite3,json,sys,collections
for db,run in (('nh/bots-events.sqlite',4),('w/bots-events.sqlite',6)):
    c=sqlite3.connect('file:%s?mode=ro'%db,uri=True); print('##',db)
    for i,s,rt,k in c.execute('select instance_id,started_ms,route,id from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
        n=c.execute('select min(substr(name,-2)) from keystone_member where keystone_run=?',(k,)).fetchone()[0]; first=None; held=0; D=[]; why=collections.Counter()
        for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and type in ('capacity','leftover') and t between ? and ? order by t",(run,i,s,s+260000)).fetchall():
            d=json.loads(p); u=(t-s)/1000
            if ty=='leftover':
                w=str(d.get('why','')); why.update(x.split(':')[-1] for x in w.split(',') if d.get('result')=='refused')
            elif '"decide"' in p: D.append(f"{u:.0f}:{d['route_pulls']}({d['chosen']}+{d['beside']} {d['reason']} {d['proj_death_chance']:.2f} {d.get('refused','')[:0]})")
        print(n,rt[4:],' '.join(D),'| refusals',dict(why.most_common(6)))
