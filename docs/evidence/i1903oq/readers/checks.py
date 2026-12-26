# The run's checks on one or more bots-events archives, cut at 130 s of key time:
# python3 checks.py NAME=archive.sqlite [NAME=archive.sqlite ...]
import sqlite3,json,math,bisect,sys,collections as C,statistics as S
STUN={119381:3,30283:3,46968:2,179057:2,192058:3}; TANK=(268,250,104,66,73,581)
def conc(T): return max((sum(u<=t<u+.3 for t in T) for u in T),default=0)
def at(P,T,t):
    i=bisect.bisect(T,t)
    if not i or i>=len(P) or P[i][0]-P[i-1][0]>1.5: return None
    a,b=P[i-1],P[i]; f=(t-a[0])/max(1e-6,b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
for arg in sys.argv[1:]:
    name,db=arg.split('=',1); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    print('#####',name); prof=[]; hist=C.Counter(); near=[]; same=[]; rate=[]; landed=[0,0]; keys=[]; other=[]; plan=C.Counter(); ci=[]; relief=C.Counter(); stuns=C.Counter(); moved=C.Counter()
    for ki,inst,st,route in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))); tk=next(g for g,s in M.items() if s in TANK); G=','.join(map(str,M)); end=st+130000
        dead=[((t-st)/1000,M[g]) for t,g in d.execute(f'select t,guid from damage_taken where run_id=? and killed=1 and guid in({G}) and t between ? and ? order by t',(run,st,end))]
        X=[((t-st)/1000,s,(a or 0)+(b or 0)>0) for t,s,a,b in d.execute('select t,source,health_removed,staggered from damage_taken where run_id=? and guid=? and (spell is null or spell=0) and t between ? and ? order by t',(run,tk,st,end))]
        by=C.defaultdict(list)
        for t,s,_ in X: by[s].append(t)
        for v in by.values():
            for a,b in zip(v,v[1:]):
                if 1.5<b-a<4.6: hist[round((b-a)*10)/10]+=1
        tankdead=next((t for t,s in dead if s in TANK),None)
        if route=='log-24460440':
            keys.append((inst,tankdead,len(dead))); w=[x for x in X if 40<=x[0]<=(tankdead or 115)]
            if len(w)>20: rate.append(len(w)/(w[-1][0]-w[0][0])); landed[0]+=sum(x[2] for x in w); landed[1]+=len(w)
        else: other+=[(route,inst,round(t),s) for t,s in dead]
        for t,g,ty,p in d.execute(f'select t,guid,type,payload from event_row where run_id=? and instance_id=? and t between ? and ?',(run,inst,st,end)):
            if '1241059' in (p or '') and 'guard_plan' in p: plan[route]+=1
            if ty=='tank_relief': relief[json.loads(p).get('answer')]+=1
            if ty in('cast_verified','cast_unverified') and g in M:
                sp=json.loads(p).get('spell')
                if sp==1241059 and route=='log-24460440': ci.append(inst)
                if sp in STUN: stuns[sp]+=1
        K=sorted(((t-st)/1000+(2 if s==192058 else 0),STUN[s]) for g in M for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and t between ? and ? and type in('cast_verified','cast_unverified')",(run,g,st,end)) for s in [json.loads(p).get('spell')] if s in STUN)
        for i,(t,dur) in enumerate(K):
            who={x[1] for x in X if t-2.5<=x[0]<t}
            if len(who)<6: continue
            Y=[x[0] for x in X if x[1] in who and t+1<=x[0]<t+dur+3]
            if not Y or sum(t+.5<x[0]<t+dur-.7 for x in X if x[1] in who)>2: continue
            e=Y[0]-.01; nx=min([k[0] for k in K[i+1:] if k[0]>e]+[tankdead or 130,130]); o=[]
            for a in range(0,16,2):
                T=[x[0] for x in X if x[1] in who and e+a<=x[0]<e+a+2] if e+a+2<=nx else []; o.append(conc(T)/len(T) if len(T)>=5 else None)
            if o[0] is not None and o[0]>=.9: prof.append(o)
        # how the creatures stand round a tank that is struck by six or more
        P=[((t-st)/1000,x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tk,st,end))]; cp=C.defaultdict(list)
        for t,u,x,y in d.execute('select t,unit,x,y from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,st,end)): cp[u].append(((t-st)/1000,x/100,y/100))
        cT={u:[z[0] for z in v] for u,v in cp.items()}
        for t in range(20,int(tankdead or 130),3):
            W={x[1] for x in X if t-1.1<=x[0]<t+1.1}
            if len(W)<6: continue
            Q=[b for b in (at(cp[s],cT[s],t) for s in W if s in cp) if b]
            for i,b in enumerate(Q):
                if len(Q)>5: n=min(math.dist(b,c) for j,c in enumerate(Q) if j!=i); near.append(n); same.append(n<.5)
    print('24460440, tank alive at 130 s:',sum(k[1] is None for k in keys),'of',len(keys),'| instance, tank dead at, party deaths',keys)
    print('deaths on the other routes:',len(other),other)
    print('full-unison stuns',len(prof),'median share in 0.3 s after',{2*i:(round(S.median(c),2),len(c)) for i in range(8) for c in [[p[i] for p in prof if p[i] is not None]] if c})
    n=sum(hist.values()); print('swing intervals %:',{k:round(100*v/n,1) for k,v in sorted(hist.items()) if v/n>=.004},'n',n)
    print('swings/s on the tank 40 s to 115 s or its death: median %.2f'%S.median(rate),[round(r,1) for r in rate],'landed %.0f%% of %d'%(100*landed[0]/landed[1],landed[1]))
    print('yards to the nearest other: median %.2f, within 0.5 yd %.2f (n %d)'%(S.median(near),S.mean(same),len(near)))
    print('Celestial Infusion refused by the plan:',dict(plan),'| casts in the ten keys',len(ci),dict(C.Counter(ci)))
    print('tank relief answers',dict(relief),'| area stuns cast',dict(stuns))
