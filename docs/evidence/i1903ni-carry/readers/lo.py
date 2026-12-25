import sqlite3,json
# compact leftover/capacity timeline from carry gather (or first blow) to boss pull
for s in('mb','nd'):
    d=sqlite3.connect(s+'.db')
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=3 order by route,instance_id").fetchall():
        T=d.execute("select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=241812",(inst,)).fetchone()[0]
        if not T: continue
        g=[t for t,p in d.execute("select t,payload from event_row where instance_id=? and type='carry' and feature='pull' and t<?",(inst,T)) if json.loads(p)['result']=='gather']
        a=(g[-1] if g else T-120000)
        print(f'\n## {s} {route} i{inst} gather {(a-T)/1000:.0f} (key {(a-st)/1000:.0f}) boss key {(T-st)/1000:.0f}')
        n=0
        for t,p in d.execute("select t,payload from event_row where instance_id=? and type='leftover' and feature='pull' and t between ? and ? order by t",(inst,a,T+500)):
            j=json.loads(p)
            print(f"  {(t-T)/1000:+.1f}", {k:(round(v,2) if isinstance(v,float) else v) for k,v in j.items() if k not in('group','instance_id','key_level','boss','pull_n')} ); n+=1
            if n>22: break
