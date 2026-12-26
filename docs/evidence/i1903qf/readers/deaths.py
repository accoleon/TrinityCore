"""deaths.py DB[:RUN]: per key its result, then each death: second, specialization, killer, hits of its last 6 s, maximum health at death beside its usual one (median over the key), what stood ready and unused, whether the healer lived"""
import sqlite3,sys,json,statistics as st
SP={250:'Blood',65:'Holy Paladin',71:'Arms',262:'Elemental',261:'Subtlety'}
N={48792:'Icebound Fortitude',55233:'Vampiric Blood',49028:'Dancing Rune Weapon',6940:'Sacrifice',1022:'Protection',633:'Lay on Hands',498:'Divine Protection',642:'Divine Shield',118038:'Die by the Sword',108271:'Astral Shift',198103:'Earth Elemental',1966:'Feint',31224:'Cloak',5277:'Evasion'}
for a in sys.argv[1:]:
    p,_,r=a.partition(':'); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); run=int(r or c.execute('select max(run_id) from keystone_run').fetchone()[0]); print('==',a)
    nm=dict(c.execute('select id,name from unit'))
    for k,i,s,res,el,dn,fo,rt,ae in c.execute('select id,instance_id,started_ms,result,elapsed_ms,deaths,forces,route,ended_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
        M={g:(n,SP.get(sp,sp)) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
        print(f'key {next(iter(M.values()))[0][-2:]} i{i} {rt} {res} {(el or 0)/1e3:.0f}s deaths {dn} forces {fo}')
        L={}
        for t,g,src,sp,hp,mx in c.execute('select t,guid,source,spell,hp,max_hp from damage_taken where run_id=? and instance_id=? and killed=1 order by t',(run,i)).fetchall():
            if g not in M or t-L.get(g,-9e9)<15000: continue
            L[g]=t
            us=st.median([x for x, in c.execute('select max_hp from member_sample where run_id=? and guid=? and t between ? and ? and hp>0',(run,g,s,t))] or [0])
            H=c.execute('select t,spell,health_removed,hp,source from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(run,g,t-6000,t)).fetchall()
            pos=c.execute('select x/100,y/100 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,g,t)).fetchone()
            rd=c.execute("select payload from event_row where run_id=? and guid=? and type='defensive_hit' and t between ? and ? order by t limit 1",(run,g,t,t+4000)).fetchone()
            rd=json.loads(rd[0]).get('ready') if rd else None
            print(f'  {(t-s)/1e3:.1f} {M[g][1]} by {nm.get(src)} {sp} max {mx} usual {us:.0f} ({100*mx/(us or 1):.0f}%) at {pos}')
            print('     ',' '.join(f'{(h[0]-t)/1e3:.1f}:{h[1]}-{100*(h[2] or 0)/mx:.0f}' for h in H if h[2])[-420:])
            if rd: print('      ready within 4 s after the hit: own',[N.get(x[0],x[0]) for x in rd['own'] if x[1]<=1500],'externals',[N.get(x[1],x[1]) for x in rd['externals'] if x[2]<=1500])
