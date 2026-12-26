"""Where The Hoardmonger's Hearty Bellow (1235125) throws the members: yards from the boss as it ends, the farthest place in the 3 s after, the lowest floor
reached, the creatures that join; and the boss's fight. throw.py DB RUN"""
import json,math,sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
    M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; suf=next(iter(M.values()))[0][-2:]
    b=c.execute("select min(begin_ms),max(end_ms),min(end_hp) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.name='The Hoardmonger'",(run,i)).fetchone()
    if not b[0]: print(suf,rt,'no fight'); continue
    end=b[1] or c.execute('select max(t) from member_sample where run_id=? and instance_id=?',(run,i)).fetchone()[0]; out=[]
    for T, in c.execute("select t from event_row where run_id=? and type='enemy_cast' and payload like '%\"spell\":1235125,%' and json_extract(payload,'$.instance_id')=? order by t",(run,i)).fetchall():
        for g in M:
            q=c.execute('select x/100.0,y/100.0,z/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,T-1000,T+3000)).fetchall()
            if len(q)>2:
                far=max(q,key=lambda v:math.dist(v[:2],q[0][:2])); low=min(v[2] for v in q)-q[0][2]
                if low<-6: out.append((round((T-s)/1000),M[g][1],'thrown yd',round(math.dist(far[:2],q[0][:2])),'down',round(-low)))
    st=c.execute("select count(*) from event_row where run_id=? and instance_id=? and payload like '%\"thrown_to_resting\":true%'",(run,i)).fetchone()[0]
    late=[(round((t-s)/1000),n) for t,n in c.execute("select begin_ms,u.name from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and begin_ms between ? and ? and u.name in ('Spirit of Hunger','Thornclaw Gatherer','Earthwhisper Tender','Territorial Matriarch','Keen-Eyed Striker')",(run,i,b[0]+5000,end-1000))]
    print(suf,rt,'fight',round((b[0]-s)/1000),'-',round((end-s)/1000),'s | off the ledge',out,'| walks for the rule',st,'| joined',late)
