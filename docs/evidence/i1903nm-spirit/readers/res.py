# per key: seconds from the third gather's first blow to the boss's pull and death, damage to others in his first 150 s, deaths from the first
# blow to his death, creatures of the gather at his pull. usage: res.py DB RUN(0: newest)
import sqlite3,sys,json,statistics as S,collections as C
LOG={'log-23320902':(223,155,204),'log-23351536':(275,595,232),'log-24460440':(265,484,226),'log-24953478':(221,295,200),'blood':(304,808,259)}
GA={'log-24953478':{11000551,11000557,11000567,11000545},'log-23351536':{11000562,11000564,11000592,11000551,11000557,11000567},'log-24460440':{11000553,11000558,11000566,11000551,11000557,11000567},'log-23320902':{11000551,11000557,11000567},'blood':{11000505,11000525,11000529,11000530,11000535}}
def run(path,rid=0):
    d=sqlite3.connect(f"file:{path}?mode=ro",uri=True); rid=rid or d.execute("select max(run_id) from keystone_run").fetchone()[0]
    out=[]
    now=d.execute("select max(t) from event_row where run_id=?",(rid,)).fetchone()[0]
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(rid,)).fetchall():
        if route not in GA: continue
        fb=None
        for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and subsystem='Group' and feature='pull' and type='engaged' order by t",(rid,inst)):
            j=json.loads(p)
            if j.get('spawn_id') in GA[route]: fb=t; break
        r=d.execute("select min(c.begin_ms),max(c.end_ms),max(c.killed) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241812",(rid,inst)).fetchone() if K else d.execute("select min(c.begin_ms),max(c.end_ms),1 from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241812",(rid,inst)).fetchone()
        T,E,k=r
        end=E or now
        dead=[(t,g) for t,g in d.execute("select distinct t,guid from damage_taken where run_id=? and instance_id=? and killed=1 order by t",(rid,inst)) if fb and fb<=t<=end] if T or fb else []
        oth=None
        if T: oth=(d.execute("select sum(d.amount) from damage_done d join unit u on u.id=d.target where d.run_id=? and d.instance_id=? and u.entry!=241812 and d.t between ? and ?",(rid,inst,T,T+150000)).fetchone()[0] or 0)/150e3
        s=lambda t:None if t is None else round((t-st)/1000)
        n=lambda a,b:None if a is None or b is None else round((b-a)/1000)
        out.append(dict(route=route,inst=inst,clock=s(now),first=s(fb),pull=s(T),end=s(E),to_pull=n(fb,T),fight=n(T,E),window=n(fb,E),others=oth and round(oth),deaths=len({g for _,g in dead}) and len(dead)))
    return out
K=False
if __name__=='__main__':
    o=run(sys.argv[1],int(sys.argv[2]) if len(sys.argv)>2 else 0); by=C.defaultdict(list)
    for x in o: by[x['route']].append(x); print(' '.join(f"{k} {v}" for k,v in x.items()))
    print()
    for r,v in by.items():
        w=[x['window'] for x in v if x['window']]; h=[x['others'] for x in v if x['others'] is not None]; L=LOG[r]
        if w: print(f"{r}: window median {S.median(w)} (log {L[0]}, {S.median(w)/L[0]:.2f}) worst {max(w)}; others median {S.median(h) if h else None} (log {L[1]}, {S.median(h)/L[1]:.2f}); deaths {sum(x['deaths'] for x in v)}; keys {len(v)}")
