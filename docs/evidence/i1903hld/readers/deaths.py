import sqlite3,sys
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
short=len(sys.argv)>2
for db in sys.argv[1].split(','):
    c=sqlite3.connect(f'file:{J}{db}.sqlite?mode=ro',uri=True)
    runs=c.execute("select instance_id,started_ms,route,ended_ms,id from keystone_run").fetchall()
    order=sorted({r[0] for r in runs})
    names={}
    for inst,st,route,end,kid in runs:
        k='a'+chr(97+order.index(inst))
        mem={g:(n,s,ro) for g,n,s,ro in c.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(kid,))}
        lim=end or st+2400000
        for t,g in c.execute("select t,guid from damage_taken where instance_id=? and killed=1 and t between ? and ? and guid in (%s) order by t"%','.join(map(str,mem)),(inst,st,lim)).fetchall():
            hp=[]
            for d in (10,6,4,2,1):
                r=c.execute("select 100*hp/max_hp from member_sample where guid=? and t<=? order by t desc limit 1",(g,t-d*1000)).fetchone(); hp.append(r and r[0])
            hits=c.execute("select u.name,spell,sum(health_removed),count(*),max(max_hp),sum(absorbed),min(t),max(t) from damage_taken d left join unit u on u.id=d.source where d.guid=? and t between ? and ? group by 1,2 order by 3 desc limit 5",(g,t-10000,t)).fetchall()
            print(db,k,route[4:],f"{(t-st)/1000:.1f}",mem[g], 'hp10/6/4/2/1',hp)
            for h in hits: print('     ',h[0],h[1],f"{100*(h[2] or 0)/h[4]:.0f}% x{h[3]} abs {100*(h[5] or 0)/h[4]:.0f}% {(h[6]-t)/1000:.1f}..{(h[7]-t)/1000:.1f}")
