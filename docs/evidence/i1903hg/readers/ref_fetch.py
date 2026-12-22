"""Events of the window from The Hoardmonger's death to Sentinel of Winter's pull of the stored references at the levels given.
usage (repo root): ref_fetch.py OUT LEVELS"""
import glob,json,sys
sys.path.insert(0,"tools/lib")
import wcl
W=wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs",reserve=300)
lv={int(x) for x in sys.argv[2].split(",")}
for f in sorted(glob.glob("docs/reference/mplus/den-of-nalorakk/*.json")):
    d=json.load(open(f)); w=d["wcl"]
    if d["mythic_level"] not in lv: continue
    base=w["fight_start_ms"]-w["report_start_ms"]
    p={x.get("wow_encounter_id"):x for x in d["pulls"]}
    print(d["mythic_level"],w["report"],w["fight"],{k:(round(v["fight_start_s"]),round(v["fight_end_s"])) for k,v in p.items() if k})
    if 3207 not in p or 3208 not in p: continue
    a,b=p[3207]["fight_end_s"],p[3208]["fight_start_s"]
    lo,hi=int(base+a*1000)-2000,int(base+b*1000)+15000
    out={"level":d["mythic_level"],"report":w["report"],"t0":int(base+a*1000),"len":b-a,"events":[]}
    m=W.query('{ reportData { report(code: "%s") { masterData { actors { id gameID name type subType petOwner } abilities { gameID name } } } } }'%w["report"])["reportData"]["report"]["masterData"]
    out["actors"]=m["actors"]; out["abilities"]=m["abilities"]
    for dt,h in (("DamageDone","Friendlies"),("DamageTaken","Friendlies"),("Casts","Friendlies"),("Casts","Enemies"),("Interrupts","Friendlies"),("Dispels","Friendlies"),("Deaths","Friendlies"),("Deaths","Enemies"),("Debuffs","Friendlies"),("Debuffs","Enemies")):
        s=lo
        while s:
            q='{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }'%(w["report"],dt,h,w["fight"],s,hi)
            r=W.query(q)["reportData"]["report"]["events"]
            for e in r["data"]: e["dt"]=dt+h[0]
            out["events"]+=r["data"]; s=r["nextPageTimestamp"]
    json.dump(out,open("%s/ref_%02d.json"%(sys.argv[1],d["mythic_level"]),"w"))
    print("  events",len(out["events"]),"len %.0f s"%(b-a),W.points_line(),flush=True)
