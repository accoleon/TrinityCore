"""beast.py ARCHIVE: the Bonded Beasttamers 245145 of the causeway fight: median distance to the tank while alive, when it dies against the pack, whom it targets, what it casts, moved or not."""
import sqlite3,sys,math,collections as C,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
rn=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(rn,)).fetchall():
    g=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)).fetchall()); tk=next(x for x in g if g[x].startswith('Morvik')); tag=g[tk][-2:]
    f=c.execute("select cc.unit,u.name,cc.begin_ms,cc.end_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and cc.begin_ms between ? and ? and u.entry in(245145,245146,245190,245139,245140,245141,245144)",(rn,i,s+100000,s+200000)).fetchall()
    if not f: continue
    ends=[e for _,n,_,e in f if e and 'Beast' not in n]; b0=min(x[2] for x in f)
    T={t//500:(x,y) for t,x,y in c.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ?',(rn,tk,b0,b0+130000))}
    for u,n,b,e in f:
        if 'Beast' not in n or not e: continue
        S=c.execute('select t,x,y,target,spell,hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by t',(rn,i,u,b+6000,e)).fetchall()
        d=[(math.hypot(x-T[t//500][0],y-T[t//500][1])/100,(t-b0)/1000) for t,x,y,_,_,_,_ in S if t//500 in T]
        if not d: continue
        tg=C.Counter(g.get(z[3],str(z[3]))[:4] for z in S); sp=C.Counter(z[4] for z in S if z[4])
        print(tag,'dies +%d'%((e-b0)/1000),'pack median death +%d'%((st.median(ends)-b0)/1000),'yd med %.0f max %.0f'%(st.median(x[0] for x in d),max(x[0] for x in d)),'over 10 yd %d%%'%(100*sum(x[0]>10 for x in d)/len(d)),'places',len({(z[1]//200,z[2]//200) for z in S}),dict(tg.most_common(3)),dict(sp.most_common(3)))
