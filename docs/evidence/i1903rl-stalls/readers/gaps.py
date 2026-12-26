"""gaps.py DB RUN [MIN_S]: per key the stretches of the clock with no creature in a fight, longest first."""
import sqlite3,sys,json,collections as C,math
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); mn=float(sys.argv[3]) if len(sys.argv)>3 else 25
cut=2100e3
def flags(t0,t1,inst): pass
rows=[]
for k,i,r,s,e,res in d.execute('select id,instance_id,route,started_ms,ended_ms,result from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
    end=min(e or 9e18,s+cut)
    M={g:(n,ro) for g,n,ro in d.execute('select guid,name,role from keystone_member where keystone_run=?',(k,))}
    tank=[g for g in M if M[g][1]=='tank'][0]
    iv=sorted((max(b,s),min(f or end,end)) for b,f in d.execute('select begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?',(run,i,end)) if (f or end)>s)
    gaps=[];last=s
    for b,f in iv:
        if b>last: gaps.append((last,b))
        last=max(last,f)
    if last<end: gaps.append((last,end))
    tot=sum(b-a for a,b in gaps)
    deaths=[(t,g) for t,g in d.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t between ? and ?",(run,i,s,end)) if g in M]
    print(f'{list(M.values())[0][0][-2:]} i{i} {r} {res} end {(end-s)/1e3:.0f} out {tot/1e3:.0f} combat {(end-s-tot)/1e3:.0f} gaps {len(gaps)} deaths {len(deaths)}')
    for a,b in gaps:
        if b-a<mn*1000: continue
        P=d.execute('select t,x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tank,a,b)).fetchall()
        mv=sum(math.dist(p[1:3],q[1:3]) for p,q in zip(P,P[1:]))
        # longest stand of tank within 3yd
        bs=0;j=0
        for x in range(len(P)):
            if math.dist(P[x][1:3],P[j][1:3])>5: j=x
            bs=max(bs,P[x][0]-P[j][0])
        dd=sum(1 for t,g in deaths if a-60000<t<b)
        rows.append((b-a,list(M.values())[0][0][-2:],i,r,(a-s)/1e3,(b-s)/1e3,mv,bs/1e3,dd,P[0][1:3] if P else None,P[-1][1:3] if P else None))
rows.sort(key=lambda x:-x[0])
for x in rows[:45]: print('%5.0f s %s i%d %s %6.0f-%6.0f tank walked %4.0f yd stood %3.0f s deaths60 %d from %s to %s'%(x[0]/1e3,*x[1:]))
