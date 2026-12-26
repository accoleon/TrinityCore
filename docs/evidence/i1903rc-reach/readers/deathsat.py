"""deathsat.py DB RUN: every death to second 620: member, killer, the healer's distance and health a second before, the last rows of what stood ready"""
import sqlite3,json,math,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); rn=int(sys.argv[2]); HE=(257,256,264,65,105,270,1468)
for k,i,rt,st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
    M={g:(n,s) for g,n,s in d.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; h=next(g for g in M if M[g][1] in HE)
    for t,g,src,sp,z in d.execute('select t,guid,source,spell,health_removed from damage_taken where run_id=? and instance_id=? and killed>0 and t<?',(rn,i,st+620000)).fetchall():
        if g not in M: continue
        a=lambda q:d.execute('select x,y,hp,max_hp from member_sample where run_id=? and guid=? and t<? order by t desc limit 1',(rn,q,t-900)).fetchone()
        p,q=a(g),a(h); un=d.execute('select name from unit where id=?',(src,)).fetchone()
        rd=[(round((x-t)/1000,1),json.loads(y)) for x,y in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='defensive_hit' and t between ? and ? and payload like ? order by t",(rn,i,t-20000,t+3000,'%"member":"'+M[g][0]+'"%'))]
        print(f'key {k} i{i} {rt} {(t-st)/1000:.0f} s {M[g]} by {un and un[0]} {sp} hit {z}; healer {math.dist(p[:2],q[:2])/100:.0f} yd at {100*q[2]/q[3]:.0f}%, member 1 s before {100*p[2]/p[3]:.0f}%')
        for x,j in rd[-2:]: print('     ',x,'orders',j['orders'],j['order_state'],j['spell'],'defensive_hit ready',j['ready'])
