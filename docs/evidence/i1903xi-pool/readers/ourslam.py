"""ourslam.py ARCHIVE...: our slams beside slamlog.py: the boss's facing, who stands in the cone as the cast begins and as it lands, who is struck; SHOW=1 prints every struck healer's 9 s before"""
import sqlite3,sys,json,math,collections,os,statistics as S
dif=lambda a,b:abs((a-b+math.pi)%(2*math.pi)-math.pi)
q=lambda v:(len(v),*[round(x,2) for x in (S.median(v),*S.quantiles(v,n=10)[::8],min(v),max(v))]) if len(v)>2 else v
for path in sys.argv[1:]:
    c=sqlite3.connect(f'file:{path}?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    out=collections.defaultdict(list); aim=collections.Counter(); hits=collections.Counter(); N=0
    for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
        mem={g:(n,'tank' if s in(250,104,66,73,268,581) else 'healer' if s in(65,264,105,270,256,257,1468) else 'dps') for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(kid,))}
        u=[x for x, in c.execute('select id from unit where entry=241812')]
        B=c.execute(f"select t,x,y,o,spell,target from creature_sample where run_id=? and instance_id=? and unit in ({','.join(map(str,u))}) order by t",(run,inst)).fetchall()
        T={g:c.execute('select t,x,y,o,hp,max_hp,spell,flags from member_sample where run_id=? and guid=? and t>? order by t',(run,g,st)).fetchall() for g in mem}
        wins=[]
        for b in B:
            if b[4] in(1234021,1235129):
                if wins and b[0]-wins[-1][-1][0]<1500: wins[-1].append(b)
                else: wins.append([b])
        for w in wins:
            t0,t1=w[0][0],w[0][0]+4000; N+=1
            face=w[-1][3]/1000
            def at(g,t):
                s=[x for x in T[g] if abs(x[0]-t)<700]
                return min(s,key=lambda x:abs(x[0]-t)) if s else None
            a=[]
            for g,(n,ro) in mem.items():
                for nm,t in(('begin',t0),('landing',t1)):
                    s=at(g,t)
                    if not s or not s[4]: continue
                    dx,dy=(s[1]-w[0][1])/100,(s[2]-w[0][2])/100; out[ro,nm].append((math.hypot(dx,dy),dif(math.atan2(dy,dx),face)))
                    if nm=='begin': a.append((out[ro,nm][-1][1],ro))
                h=c.execute('select t,health_removed,absorbed,x,y from damage_taken where run_id=? and guid=? and spell in(1234021,1235129) and t between ? and ?',(run,g,t0+2500,t1+1500)).fetchall()
                if h:
                    hits[ro]+=1
                    if ro=='healer' and os.environ.get('SHOW'):
                        print(n,'slam begins',round((t0-st)/1000,1),'struck',h,'facing',round(face,2),'boss',w[0][1:3])
                        for s in T[g]:
                            if t0-9000<s[0]<t1+800: 
                                dx,dy=(s[1]-w[0][1])/100,(s[2]-w[0][2])/100
                                tk=at([x for x in mem if mem[x][1]=='tank'][0],s[0]); print('  ',round((s[0]-t0)/1000,1),'yd',round(math.hypot(dx,dy),1),'ang',round(dif(math.atan2(dy,dx),face),2),'hp%',round(100*s[4]/max(1,s[5])),'spell',s[6],'fl',s[7],'to tank',tk and round(math.dist(tk[1:3],s[1:3])/100,1))
                        for e in c.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? order by t",(run,g,t0-1500,t1+300)): print('   E',round((e[0]-t0)/1000,1),e[1],e[2],e[3][:330])
            a.sort(); 
            if a and a[0][0]<.12: aim[a[0][1]]+=1
    print(path.split('/')[-2],'slams',N,'aimed at (nearest within 0.12 rad)',dict(aim),'struck',dict(hits))
    for (ro,nm),v in sorted(out.items()): print('  ',ro,nm,'yd',q([x[0] for x in v]),'angle',q([x[1] for x in v]),'in the cone',sum(x[1]<=math.pi/3 for x in v),'of',len(v))
