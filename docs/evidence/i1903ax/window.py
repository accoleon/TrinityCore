#!/usr/bin/env python3
"""Per member in a window of one party: damage taken (amount + absorbed) by source and spell, lowest health, heals and
damage per second, cooldown casts. Usage: window.py DB RUN_ID SUFFIX T0 T1 (seconds from the keystone start)."""
import json, sqlite3, sys, collections
db, run, suf, t0s, t1s = sys.argv[1], int(sys.argv[2]), sys.argv[3], float(sys.argv[4]), float(sys.argv[5])
con = sqlite3.connect(db)
party = {f"{n}{suf}" for n in ("Viadok","Kukokarn","Tuflashor","Tretrarreis","Saedragliax")}
rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? order by e.t",(run,)).fetchall()
start = next(t for t,n,f,ty,p in rows if n in party and ty=="keystone" and '"running"' in p)
tk = collections.defaultdict(lambda: collections.Counter()); hits=collections.Counter(); tot=collections.Counter()
heal=collections.Counter(); dmg=collections.Counter(); cds=collections.defaultdict(list); minhp={}
for t,n,f,ty,p in rows:
    if n not in party: continue
    s=(t-start)/1000
    if s<t0s or s>t1s: continue
    d=json.loads(p) if p.startswith("{") else {}
    if f=="damage" and ty=="taken":
        key=(d.get("source"),d.get("spell"),d.get("kind"))
        amt=d.get("damage",0)+d.get("absorbed",0)
        tk[n][key]+=amt; tot[n]+=amt
        hp=d.get("hp",0)-d.get("damage",0); mx=d.get("max_hp",1)
        minhp[n]=min(minhp.get(n,1e9), 100*hp/mx)
    elif f=="heal" and ty=="done": heal[n]+=d.get("effective",0)
    elif f=="damage" and ty in("done","white"): dmg[n]+=d.get("amount",d.get("damage",0))
    elif f in("cooldown","rotation") and ty in("cast",) and f=="cooldown": cds[n].append(f"{s:.0f}:{d.get('spell')}")
dur=t1s-t0s
for n in sorted(party):
    print(f"{n:14s} taken {tot[n]/1e3:9.0f}k ({tot[n]/dur/1e3:6.1f}k/s) minhp {minhp.get(n,100):5.1f}% heal {heal[n]/dur/1e3:6.1f}k/s dmg {dmg[n]/dur/1e3:7.1f}k/s cds {' '.join(cds[n])}")
    for k,v in tk[n].most_common(6): print(f"      {v/1e3:8.0f}k  {k}")
