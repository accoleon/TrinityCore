"""Every overlap of a set: what was projected as the party left, what came of it, what it drew, the chance the decision gave it, the deaths of the next 90 s.
Also the deaths of each key before 260 s. python3 overlaps.py <archive> <run> [until s]"""
import sqlite3,json,sys,math,statistics as st
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); until=int(sys.argv[3]) if len(sys.argv)>3 else 260
E=[]; ok=tot=0; fail=[]; deaths={}
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
    n=c.execute('select min(substr(name,-2)) from keystone_member where keystone_run=?',(k,)).fetchone()[0]
    d=[(t-s)/1000 for t, in c.execute("select t from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t>=? order by t",(run,i,s))]
    deaths.setdefault(rt,[]).append((n,[round(x) for x in d if x<until]))
    for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='leftover' and t between ? and ? order by t",(run,i,s,s+until*1000)).fetchall():
        p=json.loads(p)
        if p.get('result')!='overlap': continue
        U=c.execute('select unit,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>?)',(run,i,t,t)).fetchall()
        L=sorted((e-t)/1000 if e else 999 for _,e in U)
        if not L: continue
        q=lambda a: next((json.loads(x) for x, in c.execute(a)),{})
        dec=[x for x in (json.loads(y) for y, in c.execute("select payload from event_row where run_id=? and instance_id=? and type='capacity' and t between ? and ?",(run,i,t,t+2500))) if x.get('result')=='decide']
        b=[x for x, in c.execute('select begin_ms from creature_combat where run_id=? and instance_id=? and begin_ms>? order by begin_ms limit 1',(run,i,t))]
        real=L[math.ceil(.75*len(L))-1]; arr=(b[0]-t)/1000 if b else 999
        walk=p.get('arrive_s') or p['beside_yd']/7; big=len(L)>=3
        hp=[]
        for u,_ in U:
            h=c.execute('select hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1',(run,i,u,t)).fetchone()
            if h and h[1]: hp.append(100*h[0]/h[1])
        good=real-arr<=10
        if big:
            tot+=1; ok+=good
            if (p.get('fought_s') or -1)>0 and real<900: E.append((p['fought_s']-real,rt))
            if not good: fail.append((n,round((t-s)/1000)))
        dd=[round(x-(t-s)/1000) for x in d if 0<=x-(t-s)/1000<=90]
        print(f"{rt[4:]:9s} {n} {(t-s)/1000:4.0f}s living {len(L):2d} mean hp {st.mean(hp) if hp else 0:3.0f}% yd {p['beside_yd']:4.0f} | 75% dead projected {p.get('fought_s') or -1:5.1f} real {real:5.1f} | arrival projected {walk:4.1f} real {arr:4.1f} | after arrival {real-arr:5.1f} {'' if not big else 'ok' if good else 'LATE'} | asked {p.get('beside')} drew {dec[0]['chosen'] if dec else '-'} chance {p.get('chance',0):.2f}/{dec[0]['proj_death_chance'] if dec else 0:.2f} {dec[0]['reason'] if dec else ''} | deaths +{dd}")
r=[abs(e) for e,_ in E]
print(f'beside 3 or more: {tot}, dead within 10 s of the arrival {ok}, late {fail}', '| projected against real: median error %.1f s, worst %.1f s'%(st.median(r),max(r)) if r else '')
print('deaths before',until,'s:')
a=0
for rt,v in deaths.items():
    for n,d in v:
        wipe=any(sum(x<=y<=x+25 for y in d)>=5 for x in d); print('  ',rt,n,len(d),d,'WIPE' if wipe else ''); a+=len(d) if rt.startswith('log') else 0
print('logged routes:',a)
