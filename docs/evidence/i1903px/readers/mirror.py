"""mirror.py SET..: how often the row `self_hp_pct <= 70 or ((boss_fight or enemies_within(40) >= 5) and ready 20 s)` for Mirror Image (120 s, stands 15 s) would press for each Arcane Mage, walked over its samples and hits,
and how many of The Hoardmonger's Hearty Bellows it would stand over. A pack of five counts as five creatures that dealt or took damage of the party within 3 s."""
import sqlite3,sys,bisect,collections
for S in sys.argv[1:]:
    c=sqlite3.connect(S if '/' in S else f'/tmp/px/{S}/ev.sqlite'); tot=collections.Counter()
    for kid,run,inst,route,t0,t1 in c.execute('select id,run_id,instance_id,route,started_ms,ended_ms from keystone_run').fetchall():
        for g, in c.execute("select guid from keystone_member where keystone_run=? and spec=62",(kid,)).fetchall():
            sm=c.execute('select t,hp*100.0/max_hp,flags from member_sample where run_id=? and guid=? and t>=? order by t',(run,g,t0)).fetchall()
            hits=c.execute('select t,hp*100.0/max_hp from damage_taken where run_id=? and guid=? and t>=? and max_hp>0 order by t',(run,g,t0)).fetchall()
            boss=c.execute('select opened_ms,ended_ms from encounter where run_id=? and instance_id=?',(run,inst)).fetchall()
            dd=c.execute('select t,target from damage_done where run_id=? and instance_id=? and t>=? order by t',(run,inst,t0)).fetchall(); dt=[x[0] for x in dd]
            ev=sorted([(t,h) for t,h,f in sm]+hits); ready=t0; press=[]; since=None
            for t,h in ev:
                i,j=bisect.bisect_left(dt,t-3000),bisect.bisect_right(dt,t); n=len({x[1] for x in dd[i:j]})
                if not n: continue
                if t<ready or h<=0: continue
                big=any(a<=t<=b for a,b in boss) or n>=5
                why='health' if h<=70 else 'clock' if big and t-ready>=20000 else None
                if why: press.append((t,why)); ready=t+120000
            end=(ev[-1][0]-t0)/6e4
            bel=[]
            for a,b in c.execute('select opened_ms,ended_ms from encounter where run_id=? and instance_id=? and encounter_id=3207',(run,inst)).fetchall():
                for t, in c.execute("select min(t) from damage_taken where run_id=? and instance_id=? and spell=1235125 and t between ? and ? group by t/20000",(run,inst,a,b)):
                    if not bel or t-bel[-1]>20000: bel.append(t)
            cov=sum(any(p<=t<=p+15000 for p,_ in press) for t in bel); rd=sum(not any(p<t<p+120000 for p,_ in press) for t in bel)
            tot.update(keys=1,press=len(press),health=sum(w=='health' for _,w in press),min10=round(end*10),bel=len(bel),cov=cov,ready=rd)
            print(S,kid,route,f'{len(press)} presses in {end:.1f} min',[(round((t-t0)/1e3),w) for t,w in press],f'bellows {len(bel)} standing over {cov}, ready but not up {rd}')
    print(S,dict(tot))
