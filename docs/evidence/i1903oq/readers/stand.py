# the dealers at the stand: yards to the tank, party damage in the 10 s after, dealers' deaths, creatures woken by a dealer, deaths before 130 s
import sqlite3,json,math,bisect,sys,collections as C,statistics as S
db,name=sys.argv[1:3]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
SP={65:'Holy',268:'Brew',62:'Mage',261:'Rogue',266:'Warlock'}; names=dict((l,(e,n)) for l,e,n in d.execute('select id,entry,name from unit'))
print('#',name)
for route in [r for r, in d.execute('select distinct route from keystone_run where run_id=? order by 1',(run,))]:
    Y=C.defaultdict(list); D=[]; ST=[]; FK=[]; OPEN=[]
    print('==',route)
    for ki,inst,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route=? order by 2',(run,route)).fetchall():
        M=d.execute('select guid,spec,role from keystone_member where keystone_run=?',(ki,)).fetchall(); tank=next(g for g,s,r in M if s in(268,250,66,73,104,581,1480) or 'ank' in str(r)); G=','.join(str(g) for g,_,_ in M)
        P={g:d.execute('select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,st,st+135000)).fetchall() for g,_,_ in M}
        def pos(g,t):
            v=P[g]; i=min(len(v)-1,bisect.bisect_left([z[0] for z in v],t)); return v[i][1:]
        w=[(t,json.loads(p)) for t,p in d.execute(f"select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t between ? and ? order by t",(run,inst,st,st+130000))]
        stood=next((t for t,j in w if j['result']=='stood' and j.get('anchor')=='stand'),None); op=next((t for t,j in w if j['result']=='opened' and stood and t>=stood),None)
        dead=[((t-st)/1000,g,k) for t,g,k in d.execute(f'select t,guid,source from damage_taken where run_id=? and killed=1 and guid in({G}) and t between ? and ? order by t',(run,st,st+130000))]
        sp=dict((g,SP.get(s,str(s))) for g,s,_ in M); fk=d.execute("select min(end_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? and end_hp=0",(run,inst,st)).fetchone()[0]
        if fk: FK.append((fk-st)/1000)
        wake=[]
        for t,p,g in d.execute(f"select t,payload,guid from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' and t between ? and ?",(run,inst,st,(stood or st+60000))):
            j=json.loads(p)
            if not j.get('in_pack'): wake.append((round((t-st)/1000,1),j.get('name'),j.get('victim')))
        if not stood: print(' key',inst,'no stand',dead); continue
        ST.append((stood-st)/1000); OPEN.append((op-stood)/1000 if op else None)
        ds={sp[g]:round(math.dist(pos(g,stood),pos(tank,stood))) for g,_,_ in M if g!=tank}
        for s,v in ds.items(): Y[s].append(v)
        dm=d.execute(f'select sum(amount+coalesce(absorbed,0)) from damage_done where run_id=? and guid in({G}) and t between ? and ?',(run,stood,stood+10000)).fetchone()[0] or 0; D.append(dm/1e6)
        dl=d.execute(f'select sum(amount+coalesce(absorbed,0)) from damage_done where run_id=? and guid in({G}) and t between ? and ?',(run,st+40000,st+50000)).fetchone()[0] or 0
        print(f' key {inst}: stand {(stood-st)/1000:.1f}, window +{(op-stood)/1000 if op else -1:.1f}, first kill {(fk-st)/1000 if fk else -1:.1f}, yd {ds}, 10 s {dm/1e6:.1f}M (40-50 s {dl/1e6:.1f}M), deaths',[(round(t),sp[g],names.get(k,('',''))[1]) for t,g,k in dead],'not in the pack',wake[:6])
    if ST: print(' median: stand %.1f, 10 s %.1fM, first kill %.1f, window +%s, yd'%(S.median(ST),S.median(D),S.median(FK) if FK else -1,S.median([o for o in OPEN if o is not None]) if any(o is not None for o in OPEN) else None),{s:S.median(v) for s,v in Y.items()})
