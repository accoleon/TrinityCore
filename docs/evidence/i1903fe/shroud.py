import sys,glob,json
sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib")
import wcl
W=wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs",reserve=300)
for f in sorted(glob.glob("/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json"),key=lambda f:json.load(open(f))["mythic_level"]):
    d=json.load(open(f)); w=d["wcl"]
    if d["mythic_level"]<21: continue
    q='{ reportData { report(code: "%s") { fights(fightIDs:[%d]) { startTime endTime } events(dataType: Casts, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, filterExpression: "ability.id in (114018,36554,1856,371124,414664,82691,1784,5215,783,371024,431416,66,110959,307096,1459,408,371172) or ability.name in (\'Shroud of Concealment\',\'Invisibility Potion\',\'Potion of Shrouding\',\'Potion of the Hushed Zephyr\',\'Potion of Invisibility\',\'Vanish\',\'Shadowmeld\',\'Prowl\',\'Stealth\')") { data } } } }'%(w["report"],w["fight"],w["fight"],w["fight_start_ms"]-w["report_start_ms"],w["fight_end_ms"]-w["report_start_ms"])
    r=W.query(q)["reportData"]["report"]; t0=w["fight_start_ms"]-w["report_start_ms"]
    print("+%d"%d["mythic_level"],[(round((e["timestamp"]-t0)/1000),e["abilityGameID"],e["type"][:4]) for e in r["events"]["data"] if (e["timestamp"]-t0)/1000>850],[ (p["boss"],round(p["fight_start_s"]),round(p["fight_end_s"])) for p in d["pulls"]])
print(W.points_line())
