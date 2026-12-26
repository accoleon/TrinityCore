"""verdict.py ARCHIVE: The Hoardmonger key by key: time against the log's of the route, deaths, the lowest health within 11 s of each Hearty Bellow, the lowest tenth of health before a member's first
Spoiled Supplies of a wave, the Mage's Alter Time, and how long an emptied Prismatic Barrier stands"""
import sqlite3,sys,json,collections
LOG={'log-23320902':198.5,'log-24460440':220.0,'log-23351536':228.0}
c=sqlite3.connect(sys.argv[1]); allh=[]; alllow=[]; dk=0; keys=0; tm=0; ravl=[]
q=lambda v,p: sorted(v)[int(p*(len(v)-1))]
for kid,run,inst,route,t0,party in c.execute('select id,run_id,instance_id,route,started_ms,party from keystone_run order by id').fetchall():
    mem={g:(n,s,r) for g,n,s,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
    for o,z,res in c.execute('select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and encounter_id=3207',(run,inst)).fetchall():
        z=z or c.execute('select max(t) from damage_taken where run_id=? and instance_id=?',(run,inst)).fetchone()[0]
        T=c.execute('select t,guid,spell,kind,health_removed,absorbed,hp,max_hp,killed from damage_taken where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,o,z)).fetchall()
        keys+=1; dead=[(round((x[0]-t0)/1e3,1),mem[x[1]][1],x[2]) for x in T if x[8] and x[1] in mem]; dk+=bool(dead)
        for BEL in (1234681,1235125):
         B=[]
         for x in T:
            if x[2]==BEL and (not B or x[0]-B[-1]>15000): B.append(x[0])
         lows=[]
         for b in B:
            for g,(n,s,r) in mem.items():
                v=[x[6]*100/x[7] for x in T if x[1]==g and b<=x[0]<=b+11000 and x[7]]+[h for h, in c.execute('select hp*100.0/max_hp from member_sample where guid=? and run_id=? and t between ? and ?',(g,run,b,b+11000))]
                if v: lows.append((round(max(0,min(v))),s,round((b-t0)/1e3)))
         if BEL==1234681: rav=(len(B),sorted(lows)[:2]); ravl+=lows
        H=[]; last={}
        for x in T:
            if x[2]==1234734 and x[1] in mem and x[7]:
                if x[0]-last.get(x[1],-9e9)>4000: H.append(min(100,(x[6]+x[4])/x[7]*100))
                last[x[1]]=x[0] if x[0]-last.get(x[1],-9e9)>4000 else last[x[1]]
        allh+=H; alllow+=lows; d=(z-o)/1e3; ok=d/LOG.get(route,1e9)
        tm+=ok<=1.25 and res=='kill' or 0
        R=[(round((t-t0)/1e3,1),json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='health_return' and t between ? and ? order by t",(run,inst,o,z))]
        print(f"key {kid} {route} {res} {d:.0f} s = {ok:.2f} of the log | dead {dead} | bellows {len(B)} lowest {sorted(lows)[:3]} | Ravenous {rav} | before supplies p10 {q(H,.1) if H else -1:.0f} n {len(H)} | returns",[(t,p.get('what'),p.get('land_in_ms'),round(p.get('hp_pct',0)),round(p.get('hp_after_pct',0))) for t,p in R])
print(f'keys {keys}, with a death at the boss {dk}; members after a bellow under 20: {sum(l[0]<20 for l in alllow)} of {len(alllow)}; after a Ravenous Bellow {sum(l[0]<20 for l in ravl)} of {len(ravl)}; before supplies p10 {q(allh,.1) if allh else -1:.0f} (n {len(allh)})')
