"""Deaths before 260 s, wipes, packs of no route pull that fight, the gathers' seconds: python3 cmp.py <archive> <run>"""
import sqlite3,sys,collections
f,run=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); lim=260
OFF={0xbb:'Spirit of Hunger 11000565',0xc9:'Thornclaw Gatherer 11000594',0xcd:'Earthwhisper Tender 11000600',0xce:'Earthwhisper Tender 11000601',0xd0:'Thornclaw Gatherer 11000603'}
tot=0; by=collections.defaultdict(list)
for k,inst,st,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
    n=c.execute('select min(substr(name,-2)) from keystone_member where keystone_run=?',(k,)).fetchone()[0]
    d=[round((t-st)/1000) for t, in c.execute("select t from event_row where run_id=? and feature='death' and type='died' and instance_id=? and t between ? and ? order by t",(run,inst,st,st+lim*1000))]
    w=any(sum(a<=x<=a+30 for x in d)>=4 for a in d); off=[]
    for low,name in OFF.items():
        q=c.execute('select min(q.begin_ms) from creature_combat q join unit u on u.id=q.unit where q.instance_id=? and q.run_id=? and u.low=? and u.entry in (245855,241813,241814)',(inst,run,low)).fetchone()[0]
        if q and q-st<lim*1000: off.append(f"{name.split()[-1]}@{(q-st)/1000:.0f}")
    tot+=len(d); by[rt].append(len(d)); print(rt,n,'deaths',len(d),d,'WIPE' if w else '','| off route:',' '.join(off))
print('total',tot,dict(by))
