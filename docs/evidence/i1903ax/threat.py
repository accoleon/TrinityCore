#!/usr/bin/env python3
"""Per creature engaged in a window: who hit it first (member@seconds after it engaged) and whose melee it landed on.
Usage: threat.py DB RUN_ID SUFFIX T0 T1 (seconds from the keystone start)."""
import json, sqlite3, sys, collections
db, run, suf, t0s, t1s = sys.argv[1], int(sys.argv[2]), sys.argv[3], float(sys.argv[4]), float(sys.argv[5])
con = sqlite3.connect(db)
party = {f"{n}{suf}" for n in ("Viadok","Kukokarn","Tuflashor","Tretrarreis","Saedragliax")}
rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? order by e.t",(run,)).fetchall()
start = next(t for t,n,f,ty,p in rows if n in party and ty=="keystone" and '"running"' in p)
mobs = {}
for t,n,f,ty,p in rows:
    if n not in party: continue
    s=(t-start)/1000
    if s<t0s or s>t1s: continue
    d=json.loads(p) if p.startswith("{") else {}
    if f=="pull" and ty=="engaged":
        g=d["guid"][-4:]; mobs.setdefault(g,{"name":d["name"],"eng":s,"victim":d.get("victim"),"first_dmg":[], "hits_on":collections.Counter()})
    elif f=="damage" and ty in ("done","white"):
        g=d.get("target_guid","")[-4:]
        m=mobs.get(g)
        if m is not None and len(m["first_dmg"])<4: m["first_dmg"].append(f"{n[:5]}@{s-m['eng']:.1f}")
    elif f=="damage" and ty=="taken" and d.get("kind")=="melee":
        g=d.get("source_guid","")[-4:]
        m=mobs.get(g)
        if m is not None:
            if n.startswith("Viadok"): m["hits_on"]["tank"]+=1
            else:
                m["hits_on"][n[:5]]+=1
                m.setdefault("first_off", s-m["eng"])
for g,m in sorted(mobs.items(), key=lambda x:x[1]["eng"]):
    print(f"{m['eng']:6.1f} {g} {m['name'][:20]:20s} eng_by {m['victim'][:6]:6s} first_dmg {','.join(m['first_dmg']):40s} off_tank@{m.get('first_off',-1):5.1f} {dict(m['hits_on'])}")
