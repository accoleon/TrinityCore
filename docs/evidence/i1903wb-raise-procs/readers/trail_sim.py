"""The wait for a trailing creature, asked every 0.5 s of a gather on the archived samples: seconds within the strikes' reach of the patrol 11000565
of each creature that trails the tank by 20 yd, on its run to where the tank stands now (here) and after the tank on its real way (on).
Rules: the most seconds of one creature >= 3 (as built), and the seconds of all of them >= N."""
import sqlite3,sys,math,bisect
W=[(4166.99,-5071.39,5.261),(4162.13,-5090.81,0),(4161.43,-5116.5,0),(4167.58,-5133.18,0),(4194.32,-5151.53,5.274),(4167.58,-5133.18,0),(4161.43,-5116.5,0),(4162.13,-5090.81,0)]
V=sum(math.dist(W[i][:2],W[(i+1)%8][:2]) for i in range(8))/(87-10.535);T0=7.0
def patrol(t):
    t=(t-T0)%87
    for i in range(8):
        if t<W[i][2]: return W[i][:2]
        t-=W[i][2];d=math.dist(W[i][:2],W[(i+1)%8][:2])/V
        if t<d: a,b=W[i],W[(i+1)%8];return (a[0]+(b[0]-a[0])*t/d,a[1]+(b[1]-a[1])*t/d)
        t-=d
    return W[0][:2]
REACH=float(sys.argv[1]);
for db in sys.argv[2:]:
    c=sqlite3.connect(f"file:{db}?mode=ro",uri=True);print(db.split('/')[-2])
    for k,inst,st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
        g,n=c.execute("select guid,name from keystone_member where keystone_run=? and name like 'Morv%'",(k,)).fetchone()
        T=[((t-st)/1000,x/100,y/100) for t,x,y in c.execute("select t,x,y from member_sample where guid=? and t between ? and ? order by t",(g,st+90000,st+180000))]
        tt=[q[0] for q in T]
        def tank(t):
            i=min(max(bisect.bisect_left(tt,t),1),len(T)-1);a,b=T[i-1],T[i];f=min(1,max(0,(t-a[0])/max(.01,b[0]-a[0])));return(a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f)
        C={}
        for t,u,x,y in c.execute("select t,unit,x,y from creature_sample where instance_id=? and t between ? and ? and unit in (select unit from creature_combat cc where cc.instance_id=creature_sample.instance_id and cc.begin_ms<=creature_sample.t and coalesce(cc.end_ms,9e15)>=creature_sample.t) order by t",(inst,st+95000,st+150000)): C.setdefault(int((t-st)/500),{})[u]=(x/100,y/100)
        fire={}
        w=c.execute("select begin_ms from creature_combat cc join unit u on u.id=cc.unit where cc.instance_id=? and u.entry=245855 and begin_x between 4140 and 4200 and begin_y between -5150 and -5060 and begin_ms between ? and ? order by 1 limit 1",(inst,st+100000,st+175000)).fetchone()
        wake=(w[0]-st)/1000 if w else None
        out=[]
        for b in sorted(C):
            t0=b/2
            if wake and t0>=wake: break
            here=on=mx=0;num=0
            for u,p in C[b].items():
                if math.dist(p,tank(t0))<20: continue
                num+=1
                for mode in(0,1):
                    q=p;s=0
                    for i in range(1,31):
                        goal=tank(t0+i*.5) if mode else tank(t0)
                        d=math.dist(q,goal)
                        if d<=3: break
                        f=min(1,4/d);q=(q[0]+(goal[0]-q[0])*f,q[1]+(goal[1]-q[1])*f)
                        if math.dist(q,patrol(t0+i*.5))<=REACH: s+=.5
                    if mode: on+=s;mx=max(mx,s)
                    else: here+=s
            if on: out.append((t0,num,here,on,mx))
        print(n[-2:],'wake',wake,'| t,trailing,here,on,max:',' '.join(f"{a}:{b}/{h}/{o}/{m}" for a,b,h,o,m in out)[:420])
