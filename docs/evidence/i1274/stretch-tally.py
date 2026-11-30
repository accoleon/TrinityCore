import sqlite3,json,collections
db=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/slice-i1274/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
STR={241869,241872,241874,241876,241911,250478,251189}
OLD={241808,241809,241813,241814,241816}
rows=[(i,t,json.loads(p),y,ty) for i,t,p,y,ty in db.execute("select id,t,payload,y,type from event where subsystem='Group' and feature='pull' and type in ('pull','kill') order by id")]
for g in (1,2,3):
    G=f"Party-0-00000000000{g}"
    R=[r for r in rows if r[2].get('group')==G]
    h=[r for r in R if r[4]=='kill' and r[2]['entry']==241812]
    s=[r for r in R if r[4]=='kill' and r[2]['entry']==244100]
    t0,t1=h[0][1],s[0][1]
    print(f"== party {g}: Hoardmonger kill id {h[0][0]}, Sentinel kill id {s[0][0]}, stretch {(t1-t0)/60000:.1f} min")
    W=[r for r in R if t0<r[1]<=t1]
    pulls=[r for r in W if r[4]=='pull' and r[2].get('result')=='pulling']
    kills=[r for r in W if r[4]=='kill']
    cl=[r for r in W if r[4]=='pull' and r[2].get('result') in('cleared','gave_up')]
    for r in pulls:
        p=r[2]; 
        print(f"  pull id{r[0]} +{(r[1]-t0)/1000:.0f}s entry {p['entry']} {p['name']} y={r[3]:.0f} spawns {p.get('pack_spawns')}")
    print("  kills by spawn:",dict(collections.Counter((r[2]['entry'],r[2]['spawn_id']) for r in kills if r[2]['entry'] in STR|OLD|{244100})))
    print("  cleared/gave_up:",[(r[2]['result'],r[2].get('kills'),r[2].get('deaths'),r[2].get('reason')) for r in cl])
print("---- summary")
for g in (1,2,3):
    G=f"Party-0-00000000000{g}"
    R=[r for r in rows if r[2].get('group')==G]
    t0=[r for r in R if r[4]=='kill' and r[2]['entry']==241812][0][1]; t1=[r for r in R if r[4]=='kill' and r[2]['entry']==244100][0][1]
    k={r[2]['spawn_id'] for r in R if r[4]=='kill' and t0<r[1]<=t1 and 12195000<=r[2]['spawn_id']<=12195092}
    pl=[r for r in R if r[4]=='pull' and r[2].get('result')=='pulling' and t0<r[1]<=t1]
    ent=collections.Counter(r[2]['entry'] for r in pl)
    multi=sum(1 for r in pl if len((r[2].get('pack_spawns') or '').split(','))>1)
    miss=sorted(set(range(12195000,12195093))-k)
    print(f"party {g}: stretch pulls {len(pl)} (multi-member {multi}); new spawns killed {len(k)}/93; missed {miss}; pulls by leader entry {dict(ent)}")
