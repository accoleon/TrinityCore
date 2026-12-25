"""Route 27677950, first gather whole: what the party deals and the healer heals from second 20 to 75, beside the projection's kill."""
import sqlite3,json
for db,run in (('nh/bots-events.sqlite',4),('w/bots-events.sqlite',6),('/tmp/nh/ne.sqlite',2),('/tmp/nh/nd.sqlite',3)):
    c=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
    for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route like '%27677950'",(run,)).fetchall():
        d=next((json.loads(p) for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='capacity' and payload like '%decide%' order by t limit 1",(run,i))),{})
        hp=c.execute('select sum(h),count(*) from (select max(c.max_hp) h from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.begin_ms<? and u.entry not in (254924,254923) group by c.unit)',(run,i,s+75000)).fetchone()
        r=[c.execute('select sum(amount) from damage_done where run_id=? and instance_id=? and t between ? and ? and guid in (select guid from keystone_member where keystone_run=?)',(run,i,s+a*1000,s+(a+15)*1000,k)).fetchone()[0] or 0 for a in (15,30,45,60,75)]
        dead=[round((t-s)/1000) for t, in c.execute("select t from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t<? order by t",(run,i,s+140000))]
        print(db[:14],i,'chosen',d.get('chosen'),'kill',d.get('proj_kill_s'),'whole deaths',round(d.get('whole_deaths',0),2),'party_heal',round(d.get('party_heal',0)/1e3),'creatures',hp[1],'health M',round((hp[0] or 0)/1e6),'dealt k/s by 15 s from 15',[round(x/15e3) for x in r],'deaths',dead)
