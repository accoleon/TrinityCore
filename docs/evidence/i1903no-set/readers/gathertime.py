"""Seconds of the first and second gather, ours beside the log each key plays: from the first strike at a creature of the gather to the death of its last.
The log's gather is its creatures (summons left out) up to the pause before the next pull; ours is as many creatures of the route in the order they join the fight.
python3 gathertime.py <archive> <run> [...]"""
import sqlite3,sys,statistics as st
# route: creatures of the first gather, its seconds; of the second, its seconds; the second its last creature dies (read from the logs' damage events)
LOG={'log-24953478':(15,14,81,11,89,170),'log-24460440':(15,17,116,9,129,191),'log-23320902':(16,14,108,11,119,190),'log-23351536':(18,15,92,12,97,175),'log-27677950':(8,15,98,11,73,144)}
OFF={0xbb,0xc9,0xcd,0xce,0xd0}; SUMMON={245567,254923,254924}   # Starvation Effigy, critters
PATROL={'log-23320902':{0x3d}}   # the Spirit of Hunger the log's route walks past
for f,run in zip(sys.argv[1::2],sys.argv[2::2]):
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); print('##',f); R={}
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(int(run),)).fetchall():
        if rt not in LOG: continue
        n1,a1,b1,n2,a2,b2=LOG[rt]; U={}
        for u,low,e,b,en,hp in c.execute('select q.unit,u.low,u.entry,q.begin_ms,q.end_ms,q.end_hp from creature_combat q join unit u on u.id=q.unit where q.run_id=? and q.instance_id=? and q.begin_ms>=? order by q.begin_ms',(int(run),i,s-5000)):
            if e in SUMMON or low in OFF or low in PATROL.get(rt,()): continue
            x=U.setdefault(u,[(b-s)/1000,None]); x[1]=(en-s)/1000 if en and not hp else None
        L=sorted(U.values(),key=lambda x:x[0]); n=c.execute('select min(substr(name,-2)) from keystone_member where keystone_run=?',(k,)).fetchone()[0]
        out=[]
        for lo,hi in ((0,n1),(n1,n1+n2)):
            g=L[lo:hi]
            if len(g)<hi-lo: out.append(None); continue
            ends=[x[1] for x in g]; out.append((g[0][0],None if None in ends else max(ends)))
        R.setdefault(rt,[]).append((n,out))
    for rt,v in R.items():
        n1,a1,b1,n2,a2,b2=LOG[rt]; print(rt,'log %d-%d = %d s, %d-%d = %d s'%(a1,b1,b1-a1,a2,b2,b2-a2))
        for j,l in ((0,b1-a1),(1,b2-a2)):
            T=[(o[j][1]-o[j][0]) if o[j] and o[j][1] else 999 for _,o in v]; m=st.median(T)
            print('   gather',j+1,' '.join(f"{n} {'-' if not o[j] else '%.0f-%s'%(o[j][0],'?' if not o[j][1] else '%.0f'%o[j][1])}" for n,o in v),'| median %s s, %s of the log'%('?' if m==999 else '%.0f'%m,'?' if m==999 else '%.2f'%(m/l)))
