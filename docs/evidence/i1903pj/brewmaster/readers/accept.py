import sqlite3,json,sys,statistics as S
for db in sys.argv[1:]:
    d=sqlite3.connect(db+'.sqlite'); alive=oth=n=0; F=[];PB=[];sw=la=se=0;CI=[];BOB=[]
    print('==',db)
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440' order by instance_id").fetchall():
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall()); g=next(x for x in M if M[x]==268); n+=1
        D=[(round((t-st)/1e3,1),M[q]) for q,t in d.execute(f"select guid,min(t) from damage_taken where run_id=? and killed=1 and guid in({','.join(map(str,M))}) and t between ? and ? group by guid order by 2",(ru,st,st+150000))]
        k=next((t for t,s in D if s==268),None); alive+=not(k and k<130); o=[x for x in D if x[1]!=268 and x[0]<130]; oth+=not o
        hp=lambda t:d.execute('select 100.0*hp/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(ru,g,t)).fetchone()[0]
        L=[]
        for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='stagger_cleared' and payload like '%:119582,%' and t between ? and ? order by t",(ru,g,st,st+130000)): h=hp(t); PB.append(h); L.append(f'PB@{(t-st)/1e3:.0f}:{h:.0f}/{100*json.loads(p)["pool_before"]/1.289e6:.0f}')
        # the auras tell the second of the others
        for q,nm,aura in((115203,'FORT',120954),(1241059,'CI',1241059),):
            last=0
            for t, in d.execute('select t from member_aura where run_id=? and guid=? and spell=? and what=0 and t between ? and ? order by t',(ru,g,aura,st,st+130000)):
                if t-last<3000: continue
                last=t; h=hp(t-50); why=d.execute("select payload from event_row where run_id=? and guid=? and type='wall_free' and t between ? and ? order by t desc limit 1",(ru,g,t-3000,t+50)).fetchone() if nm=='FORT' else None
                (F if nm=='FORT' else CI).append(h); L.append(f'{nm}@{(t-st)/1e3:.0f}:{h:.0f}'+(f"[{json.loads(why[0])['why']} {json.loads(why[0])['hp_pct']:.0f} pool {json.loads(why[0])['pool_pct']:.0f}]" if why else ''))
        e=min(k or 130,80)
        if e>70:
            a,b=d.execute("select count(*),sum(original>0) from damage_taken where run_id=? and guid=? and spell=0 and t between ? and ?",(ru,g,st+70000,st+e*1000)).fetchone(); sw+=a;la+=b or 0;se+=e-70
        rel=d.execute("select count(*) from event_row where instance_id=? and run_id=? and type='stand' and payload like '%relief_run%' and t<?",(inst,ru,st+130000)).fetchone()[0]
        print(inst,'tank',k or 'alive','| others',o,'| runs',rel,'|',' '.join(L))
    print(f'keys {n}: tank alive at 130 s {alive}, nobody else dead {oth}; Fortifying Brew health {[round(x) for x in F]}; Purifying Brew n {len(PB)} median {S.median(PB):.0f}; Celestial Infusion n {len(CI)} median {S.median(CI) if CI else 0:.0f}; swings 70-80 s {sw/se:.2f} landed {la/se:.2f} (log 5.2 1.9)')
