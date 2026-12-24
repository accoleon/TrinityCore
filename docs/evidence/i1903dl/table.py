import sqlite3,sys,json
G2=lambda p:p
def load(path):
    db=sqlite3.connect('file:%s?mode=ro'%path,uri=True); out=[]
    cols=[r[1] for r in db.execute("pragma table_info(damage_done)")]
    for inst,run,route,st in db.execute("select instance_id,run_id,route,started_ms from keystone_run order by route").fetchall():
        rows=[((t-st)/1000,typ,feat,nm,json.loads(pl)) for t,typ,feat,nm,pl in db.execute("select e.t,e.type,e.feature,b.name,e.payload from event_row e left join bot b on b.guid=e.guid where e.instance_id=? and e.run_id=? and e.feature in ('pull','route','way','death') order by e.t",(inst,run))]
        out.append((inst,run,route,st,rows,db))
    return out
for path in sys.argv[1:]:
    print('#',path)
    for inst,run,route,st,rows,db in load(path):
        ch=[(r[0],r[4]) for r in rows if r[1]=='chain' and r[4].get('result')=='begin']
        wipes=[r[0] for r in rows if r[1]=='stand_reason' and r[4].get('reason')=='wipe_regroup']
        deaths=[(round(r[0]),r[3][:4]) for r in rows if r[2]=='death' and r[1]=='died' and r[0]<330]
        # second gather: first begin after 90 s whose pack holds 11000530 or later chain of the route
        g2=[c for c in ch if c[0]>90 and c[1].get('chain',0)<1e6]
        kills=[(r[0],r[4].get('spawn_id')) for r in rows if r[1]=='kill']
        if not g2: print('%-13s no second gather; wipes %s deaths %s'%(route,[round(w) for w in wipes],deaths)); continue
        t0=g2[0][0]; lastkill=max([k[0] for k in kills if k[0]<=t0+0.5] or [0])
        real=g2
        jumps=[(round(r[0],1),r[3][:4]) for r in rows if r[1]=='ledge' and r[4].get('result')=='jump']
        draws=[r[0] for r in rows if r[1]=='chain' and r[4].get('result')=='draw' and r[0]>t0]
        fd=draws[0] if draws else None
        way=[(round(r[0],1),r[4].get('on_way_spawn')) for r in rows if r[1]=='approach' and r[4].get('result')=='way_pull' and r[0]<330]
        eng=[(round(r[0]),r[4].get('spawn_id')) for r in rows if r[1]=='engaged' and t0<r[0]<330 and r[4].get('spawn_id')]
        seen={}
        for t,s in eng: seen.setdefault(s,t)
        mana=[(round(r[0],1),r[4].get('result'),r[4].get('seconds'),(r[4].get('waiting') or '')[:34]) for r in rows if r[1]=='healer_hold' and lastkill-1<r[0]<t0+1]
        print('%-13s inst %d lastkill %.0f begin %s firstdraw %s mana %s\n   jumps %s\n   way_pull %s wipes %s\n   deaths %s\n   engaged(first) %s'%(route,inst,lastkill,[round(c[0]) for c in g2 if c[0]<330],fd and round(fd,1),mana,jumps,way,[round(w) for w in wipes if w<330],deaths,sorted((v,k) for k,v in seen.items())))
