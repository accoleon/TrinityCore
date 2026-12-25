import sqlite3,json,collections as C
SK=set()
for s in ('mb','nd'):
    d=sqlite3.connect(s+'.db')
    for inst,party,route,st in d.execute("select instance_id,party,route,started_ms from keystone_run where run_id=3 order by route,instance_id").fetchall():
        b=d.execute("select min(c.begin_ms),max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=241812",(inst,)).fetchone()
        if not b[0]: continue
        T=b[0]; r=lambda t:round((t-st)/1000)
        g=[r(t) for t,p in d.execute("select t,payload from event_row where instance_id=? and subsystem='Group' and feature='pull' and type='carry'",(inst,)) if json.loads(p)['result']=='gather']
        uses=[]
        for t,p in d.execute("select t,payload from event_row where instance_id=? and subsystem='Group' and feature='gate' and type='use' order by t",(inst,)):
            j=json.loads(p)
            if j.get('result')=='used': uses.append((r(t),j['use_entry']))
        done=[r(t) for t, in d.execute("select t from event_row where instance_id=? and subsystem='Group' and feature='gate' and type='done'",(inst,))]
        deaths=[r(t) for t, in d.execute("select distinct t from damage_taken where instance_id=? and killed=1 order by t",(inst,)) if t<b[1]+1000]
        print(f"\n{s} {route} i{inst} boss {r(T)}..{r(b[1])} carry-gather {g} gate done {done} spends {[t for t,e in uses if e==245821]} gathers {[t for t,e in uses if e!=245821]} deaths<bossend {deaths}")
        for name,entry,spawnless,be,en,bh,mh,unit in d.execute("select u.name,u.entry,u.low,c.begin_ms,c.end_ms,c.begin_hp,c.max_hp,c.unit from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and c.begin_ms>? and c.begin_ms<? and u.entry!=241812 order by c.begin_ms",(inst,T-170000,T+150000)):
            if en and en<T-60000: continue
            if (mh or 0)<3e6: continue
            q=d.execute("select hp*100.0/max_hp from creature_sample where instance_id=? and unit=? and t between ? and ? order by abs(t-?) limit 1",(inst,unit,T-3000,T+3000,T)).fetchone()
            print(f"   {name[:24]:24s} {entry} mh{(mh or 0)/1e6:.0f}M begin {be/1000-T/1000:+.0f} end {(en/1000-T/1000) if en else 0:+.0f} hpT {q[0] if q else -1:.0f}")
