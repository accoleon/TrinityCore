import sys,re,sqlite3,math,collections,statistics
# per Frostspike pair: boss place, core places, boss place at storm begin / each core death
name=sys.argv[1]; d=sqlite3.connect(name+'.sqlite'); RUN=int(sys.argv[2])
K={i:(r,s) for i,r,s in d.execute('select instance_id,route,started_ms from keystone_run where run_id=?',(RUN,))}
G=collections.defaultdict(list)
for i,(r,s) in sorted(K.items(),key=lambda x:x[1]):
    cs=d.execute("select u.id,begin_ms,begin_x,begin_y,end_ms,end_by,end_x,end_y,reason from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244759 order by begin_ms",(RUN,i)).fetchall()
    st=[t for t, in d.execute("select t from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 and spell=1235656 order by t",(RUN,i))]
    sb=[t for k,t in enumerate(st) if k==0 or t-st[k-1]>20000]
    bp=lambda t:d.execute("select c.x/100.0,c.y/100.0 from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 and t between ? and ? order by abs(t-?) limit 1",(RUN,i,t-4000,t+4000,t)).fetchone()
    for u,b,x,y,e,by,ex,ey,rs in cs:
        nb=next((t for t in sb if t>b),None); p0=bp(b); p1=bp(nb) if nb and nb-b<60000 else None; pe=bp(e) if e else None
        D=lambda p,q:round(math.hypot(p[0]-q[0],p[1]-q[1]),1) if p and q else None
        G[r].append((D(p0,(x,y)),D(p1,(x,y))))
        print(r,i,'core at %.0f %.0f'%(x,y),'boss then',p0 and tuple(round(v) for v in p0),'yd',D(p0,(x,y)),'| storm in',nb and round((nb-b)/1000,1),'boss',p1 and tuple(round(v) for v in p1),'yd',D(p1,(x,y)),'| lived',e and round((e-b)/1000,1),'storm%+.1f'%((e-nb)/1000) if nb and e else '','yd at death',D(pe,(x,y)),by)
for r,v in G.items(): print(r,'at storm: ',sorted(b for a,b in v if b is not None))
