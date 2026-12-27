"""readers_harandar.py : the four Harandar bots at guide step 43, per round and build: deaths, when step 43 is done, objective counts, retreats, rotation casts, and the first death rows."""
import sqlite3,json,collections,sys
for r in ('r0','r1','r2'):
    for s in ('base','cand'):
        c=sqlite3.connect(f'file:{r}/{s}/logs/bots-events.sqlite?mode=ro',uri=True); run=c.execute('select max(run_id) from run').fetchone()[0]
        T=collections.Counter()
        for g,n in c.execute("select guid,name from bot where name like 'Highgorab%' order by name"):
            L=c.execute(f"select min(t) from event_row where run_id={run} and guid={g} and subsystem='Pool' and type='entered'").fetchone()[0]
            d=c.execute(f"select t from event_row where run_id={run} and guid={g} and subsystem='Guide' and feature='step' and type='open' and json_extract(payload,'$.step')>43 order by t limit 1").fetchone()
            end=d[0] if d else L+620000
            w=f"run_id={run} and guid={g} and t between {L} and {end}"
            k={f'{a}.{b}':v for a,b,v in c.execute(f"select feature,type,count(*) from event_row where {w} group by 1,2")}
            sec=(end-L)/1000
            row=dict(step43_s=round(sec) if d else 'not done',deaths=k.get('death.died',0),obj=k.get('quest.objective',0),retreat=k.get('retreat.start',0),lines=k.get('retreat.line',0),casts=k.get('rotation.cast',0),refused=k.get('rotation.cast_refused',0),ability=k.get('encounter.move_ability',0))
            print(r,s,n,row); T.update({x:y for x,y in row.items() if isinstance(y,int) and x!='step43_s'}); T['s']+=round(sec)
        print(r,s,'TOTAL',dict(T), 'deaths per 100 s at step 43', round(100*T['deaths']/T['s'],2))
c=sqlite3.connect('file:r2/cand/logs/bots-events.sqlite?mode=ro',uri=True)
for x in c.execute("select payload from event_row where feature='death' and type='died' and guid=(select guid from bot where name='Highgorabi') and run_id=(select max(run_id) from run) limit 3"): print(x[0][:900])
