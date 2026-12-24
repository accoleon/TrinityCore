import sqlite3
S='/home/accoleon/wowmidnight-runtime/evidence/i1903dj/scratch/'
one=lambda q,s,a:q.execute(s,a).fetchone()
for i in range(1,8):
    for w in ('lq34','w1','w2','w3'):
        q=sqlite3.connect(f'file:{S}{w}.sqlite?mode=ro',uri=True)
        z,k=one(q,"select started_ms,id from keystone_run where instance_id=?",(i,))
        g=one(q,"select guid from keystone_member where keystone_run=? and role='tank'",(k,))[0]
        d=[one(q,"select coalesce(sum(amount),0)/1e6 from damage_done where instance_id=? and t between ? and ?",(i,z+a*1000,z+b*1000))[0] for a,b in((10,30),(30,60),(60,90))]
        sw=[one(q,"select count(*) from damage_taken where instance_id=? and guid=? and spell=0 and t between ? and ?",(i,g,z+a*1000,z+b*1000))[0] for a,b in((30,60),(60,90))]
        al=[one(q,"select count(distinct source) from damage_taken where instance_id=? and guid=? and spell=0 and t between ? and ?",(i,g,z+(a-6)*1000,z+a*1000))[0] for a in(40,60,75,90)]
        h=one(q,"select coalesce(sum(effective),0)/1e6 from heal_done where instance_id=? and t between ? and ?",(i,z+30000,z+90000))[0]
        sec=q.execute("select count(*),coalesce(sum(json_extract(payload,'$.seconds')),0) from event_row where instance_id=? and feature='pull' and type='secure' and json_extract(payload,'$.result')!='begin' and t between ? and ?",(i,z,z+60000)).fetchone()
        print(i,w.ljust(5),'party dmg M 10-30/30-60/60-90 '+' '.join(f'{x:6.0f}' for x in d),'| tank swings',sw,'| attackers at 40/60/75/90',al,f'| heal {h:.0f} M | secure {sec[0]} {sec[1]:.1f}s')
    print()
