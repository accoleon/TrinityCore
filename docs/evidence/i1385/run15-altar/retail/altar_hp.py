import sys, json
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
fights=json.load(open("./fights.json")); D=json.load(open("./targets.json"))
pick=[int(x) for x in sys.argv[1].split(",")]
for i in pick:
    code,fid,s,e,size=fights[i]; ph=D["rows"][i]["phases"]
    p3=s+int(ph[2][1]*1000); p4=s+int(ph[3][1]*1000)
    print("==",code,fid,"P3 at",ph[2][1],"P4 at",ph[3][1],"end",(e-s)/1000)
    for t in list(range(p3-2000,e,4000)):
        for gid in (257911,259854):
            ev=w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: DamageTaken, hostilityType: Enemies, includeResources: true, startTime: %d, endTime: %d, limit: 1, filterExpression: "target.id = %d") { data } } } }'%(code,fid,t,t+4000,gid))["reportData"]["report"]["events"]["data"]
            for x in ev:
                hp=x.get("hitPoints"); mx=x.get("maxHitPoints")
                print(f'  t={(x["timestamp"]-s)/1000:6.1f} {gid} hp={hp}/{mx} ({(100*hp/mx if hp is not None and mx else -1):.1f}%) x={x.get("x")} y={x.get("y")} abs={x.get("absorbed",0)}')
    h=w.query('{ reportData { report(code: "%s") { table(dataType: Healing, hostilityType: Enemies, fightIDs: [%d], startTime: %d, endTime: %d) } } }'%(code,fid,p3,e))["reportData"]["report"]["table"]["data"]
    for en in h["entries"]:
        print("  heal by",en.get("name"),en.get("guid"),en["total"],[(a["name"],a["guid"],a["total"]) for a in en.get("abilities",[])][:6])
print("live",w.live)
