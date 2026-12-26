# after.py NAME=archive ...: swings a second outside stuns, the healer's casts dropped for a blow on another member while the tank is low,
# the last seconds of each tank that died, and deaths against a creature woken outside the pack, for route log-24460440
import sqlite3,json,sys,collections as C,statistics as S
STUN={119381:3,30283:3,46968:2,179057:2,192058:5}
for arg in sys.argv[1:]:
    n,db=arg.split('=',1); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; print('#####',n); R=[]; R2=[]; drops=C.Counter()
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
        M={s:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}; tk,h=M[268],M[65]; G=','.join(map(str,M.values()))
        ex=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(run,tk,st,st+130000)).fetchone()[0]; end=min(ex or st+115000,st+115000)
        X=[t for t, in d.execute('select t from damage_taken where run_id=? and guid=? and (spell is null or spell=0) and t between ? and ? order by t',(run,tk,st+40000,end))]
        W=[(t,t+1000*STUN[s]) for t,p in d.execute(f"select t,payload from event_row where run_id=? and guid in({G}) and t between ? and ? and type in('cast_verified','cast_unverified')",(run,st+37000,end)) for s in [json.loads(p).get('spell')] if s in STUN]
        free=[t for t in range(st+40000,end,100) if not any(a<=t<b+500 for a,b in W)]; F=set(range(0)); 
        fs=sum(not any(a<=t<b+500 for a,b in W) for t in X); R.append(1000*len(X)/(end-st-40000)); R2.append(fs/(len(free)/10))
        for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ?",(run,h,st,end)):
            if 'blow' in ty or 'blow' in p: drops[ty+':'+str(json.loads(p).get('what') or json.loads(p).get('why') or json.loads(p).get('result'))]+=1
        if ex:
            hp=[(round((t-ex)/1000,1),round(100*a/b)) for t,a,b in d.execute('select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tk,ex-8000,ex))]
            hh=d.execute('select hp,max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,h,ex-1500)).fetchone()
            last=[(round((t-ex)/1000,1),sp or 'swing',round(100*(a or 0)/hpmax) if hpmax else a) for t,sp,a,hpmax in d.execute('select t,spell,health_removed,max_hp from damage_taken where run_id=? and guid=? and t between ? and ? and health_removed>0 order by t',(run,tk,ex-3000,ex))]
            hc=[(round((t-ex)/1000,1),json.loads(p).get('spell')) for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ? order by t",(run,h,ex-6000,ex))]
            tc=[(round((t-ex)/1000,1),json.loads(p).get('spell')) for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ? order by t",(run,tk,ex-12000,ex))]
            print(' key',inst,'tank dead',round((ex-st)/1000,1),'hp %',hp[::2],'| healer hp',hh and round(100*hh[0]/hh[1]),'casts',hc,'\n    tank casts',tc,'\n    last 3 s, % of health',last)
    print(' swings/s all %.2f, outside stuns %.2f'%(S.median(R),S.median(R2)),'| healer rows naming a blow',dict(drops))
