"""ours.py SET [detail]: every Hearty Bellow of the set: members, health, taken, casts, orders"""
import sqlite3,sys,json,collections
from bisect import bisect_right
S=sys.argv[1]; det=len(sys.argv)>2
import os
c=sqlite3.connect(S if os.path.exists(S) else f'/tmp/px/{S}/ev.sqlite')
sp=1235125
nm=json.load(open('/tmp/px/r/names.json')) if os.path.exists('/tmp/px/r/names.json') else {}
missing=set()
def N(i):
    if str(i) not in nm: missing.add(i)
    return nm.get(str(i),str(i))
for kid,run,inst,route,t0 in c.execute('select id,run_id,instance_id,route,started_ms from keystone_run order by id').fetchall():
    mem={g:(n,s,r) for g,n,s,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
    enc=c.execute('select opened_ms,ended_ms,result from encounter where instance_id=? and run_id=? and encounter_id=3207',(inst,run)).fetchall()
    for o,z,res in enc:
        T=c.execute('select t,d.guid,spell,kind,damage,absorbed,hp,max_hp,killed,original,absorbs,health_removed,taken_auras,coalesce(u.name,"") from damage_taken d left join unit u on u.id=d.source where run_id=? and d.instance_id=? and t between ? and ? order by t',(run,inst,o,z+3000)).fetchall()
        w=[]
        for x in T:
            if x[2]==sp and x[3]!='periodic' and 'DOT' not in (x[3] or '') and (not w or x[0]-w[-1]>12000): w.append(x[0])
        dead=[((x[0]-t0)/1e3,mem.get(x[1],('?',))[0],mem.get(x[1],(0,0,'?'))[2],x[2],x[13]) for x in T if x[8]]
        print(f'=== {S} key {kid} inst {inst} {route} boss {(o-t0)/1e3:.0f}-{(z-t0)/1e3:.0f} {res} {(z-o)/1e3:.0f}s waves',[round((x-t0)/1e3,1) for x in w],'DEAD',dead)
        for x0 in w:
            print(f'-- {(x0-t0)/1e3:.1f} ({(x0-o)/1e3:.0f} s in)')
            for g,(n,s,r) in sorted(mem.items(),key=lambda q:q[1][2]):
                sam=c.execute('select t,hp*100.0/max_hp from member_sample where guid=? and run_id=? and t between ? and ? order by t',(g,run,x0-3000,x0+11000)).fetchall()
                E=[x for x in T if x[1]==g and x0-200<=x[0]<=x0+11000]
                b=[p for t,p in sam if t<x0-50]; before=b[-1] if b else -1
                low=min([p for t,p in sam if t>=x0]+[100*max(0,(x[6]))/x[7] for x in E if x[7]]+[before]) if sam else -1
                tk=collections.Counter()
                for x in E: tk[N(x[2])[:14]]+=100*((x[4] or 0))/x[7]
                hit=[f"{100*(x[11] or 0)/x[7]:.0f}+{100*(x[5] or 0)/x[7]:.0f}a[{x[10]}|{x[12]}]" for x in E if x[2]==sp and x[3]!='periodic'][:1]
                kl='DEAD ' if any(x[8] for x in E) else ''
                print(f"  {s:4d} {r:6s} hp {before:4.0f} hit {' '.join(hit)[:150]:20s} low {low:3.0f} {kl}taken",{k:round(v) for k,v in tk.most_common(4)})
                if det:
                    C=c.execute("select t,json_extract(payload,'$.spell'),json_extract(payload,'$.target'),type,payload from event_row where guid=? and run_id=? and subsystem='Combat' and feature='rotation' and type='cast' and t between ? and ? order by t",(g,run,x0-6000,x0+11000)).fetchall()
                    print('      ',' '.join(f"{(t-x0)/1e3:.1f}:{N(a)}" for t,a,b_,_,p in C))
json.dump(sorted(missing),open('/tmp/px/r/missing.json','w'))
