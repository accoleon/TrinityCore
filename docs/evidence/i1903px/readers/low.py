"""low.py SET..: per Spoiled Supplies wave the members under 90 percent before their first hit (hsize rule), role/spec, what took health in the 12 s before, the healer's casts then"""
import sqlite3,sys,collections
SP=1234734
for S in sys.argv[1:]:
    c=sqlite3.connect(S if '/' in S else f'/tmp/px/{S}/ev.sqlite'); allb=[]; lows=[]
    for kid,run,inst,route,t0 in c.execute('select id,run_id,instance_id,route,started_ms from keystone_run').fetchall():
        mem={g:(s,r) for g,s,r in c.execute('select guid,spec,role from keystone_member where keystone_run=?',(kid,))}
        for o,z in c.execute('select opened_ms,ended_ms from encounter where instance_id=? and run_id=? and encounter_id=3207',(inst,run)).fetchall():
            T=c.execute('select t,guid,spell,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,o-15000,z)).fetchall()
            last={}
            for x in T:
                if x[2]==SP and x[0]-last.get(x[1],-9e9)>4000 and x[0]>=o:
                    last[x[1]]=x[0]; h=min(100,(x[5]+x[3])/x[6]*100); allb.append(h)
                    if h<90:
                        pre=collections.Counter()
                        for y in T:
                            if y[1]==x[1] and x[0]-12000<=y[0]<x[0]-5: pre[y[2]]+=100*(y[3] or 0)/y[6]
                        lows.append((kid,route,round((x[0]-t0)/1e3,1),mem.get(x[1]),round(h),{k:round(v) for k,v in pre.most_common(4)}))
    allb.sort(); print(S,'n',len(allb),'p10',round(allb[int(.1*(len(allb)-1))]),'share<90',round(len(lows)/len(allb),2))
    a=collections.Counter(); 
    for l in lows: 
        a[max(l[5],key=l[5].get) if l[5] else 0]+=1
    print(' biggest loss before',a.most_common()); print(' by spec',collections.Counter(l[3] for l in lows).most_common())
    if len(sys.argv)==2:
        for l in lows: print(l)
