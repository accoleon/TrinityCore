"""joins.py DB [UNTIL_S] [keys]: per key every creature that enters combat and is on no log's list (the Strikers 11000579/580/585, the Spirits but 11000625, creatures on no pull so far),
the second, the nearest member (or pet) with its distance, its last movement orders, and the deaths."""
import sqlite3, sys, math, json
from collections import defaultdict
c=sqlite3.connect(sys.argv[1]); until=float(sys.argv[2]) if len(sys.argv)>2 else 330
sp={}
for l in open(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'spawns.tsv')).read().splitlines()[1:]:
    g,i,x,y,z=l.split('\t'); sp[int(g)]=(int(i),float(x),float(y))
PLAN=set(int(s) for s in "11000473,11000485,11000520,11000500,11000542,11000543,12197020,11000514,11000533,11000564,11000562,11000592,11000566,11000558,11000553,11000619,11000618,11000611,11000608,11000613,11000625,11000622,11000620,11000594,11000505,11000535,11000529,11000525,11000530".split(','))
allk=list(c.execute("select id,instance_id,party,started_ms,route,run_id from keystone_run order by id"))
for k,inst,party,s,route,run in allk:
    mem={g:(n,r) for g,n,r in c.execute("select guid,name,role from keystone_member where keystone_run=?",(k,))}
    print(f"== key {k} {party[-2:]} {route}")
    for t,g in c.execute(f"select t,guid from damage_taken where killed=1 and instance_id=? and t between ? and ? and run_id=? and guid in ({','.join(map(str,mem))}) order by t",(inst,s,s+until*1000,run)):
        print(f"   death {(t-s)/1000:6.1f} {mem[g][0]} {mem[g][1]}")
    seen=set()
    for uid,entry,name,b,bx,by,e,why,ebx,eby in c.execute("select cc.unit,u.entry,u.name,begin_ms,begin_x,begin_y,end_ms,reason,end_x,end_y from creature_combat cc join unit u on u.id=cc.unit where cc.instance_id=? and begin_ms between ? and ? and cc.run_id=? order by begin_ms",(inst,s,s+until*1000,run)):
        cand=[(math.hypot(bx-v[1],by-v[2]),g) for g,v in sp.items() if v[0]==entry]
        if not cand: continue
        d,g=min(cand)
        if entry==245855 and d>6: g=11000565 if bx<4240 else g
        if g in PLAN or name in ('Snake','Timid Treehopper','Toad','Rat'): continue
        if entry in (241812,): print(f"   boss {(b-s)/1000:6.1f} {name}"); continue
        near=[]
        for m,(n,r) in mem.items():
            row=c.execute("select x/100.0,y/100.0,target,spell,t from member_sample where guid=? and t between ? and ? and run_id=? order by abs(t-?) limit 1",(m,b-1500,b+1500,run,b)).fetchone()
            if row: near.append((math.hypot(row[0]-bx,row[1]-by),n,r,m))
        near.sort()
        tgt=c.execute("select u2.name,u2.entry from creature_sample cs left join unit u2 on u2.id=cs.target where cs.unit=? and cs.t between ? and ? and cs.target is not null order by cs.t limit 1",(uid,b-300,b+2500)).fetchone()
        print(f"   join {(b-s)/1000:6.1f} {name} {g} at ({bx:.0f},{by:.0f}) home-d {d:.0f}; near "+", ".join(f"{n}/{r} {dd:.0f}" for dd,n,r,m in near[:2])+f"; target {tgt}; end {((e or 0)-s)/1000:.0f} {why}")
        if near and (g,) not in seen and near[0][0]<40:
            m=near[0][3]
            rows=[]
            for t,sub,f,ty,p in c.execute("select t,subsystem,feature,type,payload from event_row where guid=? and t between ? and ? and run_id=? order by t desc limit 200",(m,b-6000,b+100,run)):
                j=json.loads(p)
                if sub in('Movement','Travel') or (sub=='Group' and ty in('round','order','chain')) :
                    a=j.get('caller') or j.get('result') or ''
                    if ty=='order': a=f"{j.get('kind')} {j.get('need','')} {j.get('state')} travel {j.get('travel')}"
                    rows.append(f"{(t-b)/1000:.1f}:{f}.{ty}[{a}{'/'+str(j.get('asker')) if j.get('asker') else ''}]")
            print("        "+" ".join(rows[:7]))
