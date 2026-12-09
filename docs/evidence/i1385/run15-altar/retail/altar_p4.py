import sys, json, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
fights=json.load(open("./fights.json")); D=json.load(open("./targets.json")); P=json.load(open("./phases.json"))
out=[]
for i,(code,fid,s,e,size) in enumerate(fights):
    ph=D["rows"][i]["phases"]; p3=s+int(ph[2][1]*1000); p4=s+int(ph[3][1]*1000)
    row=dict(code=code,fid=fid,size=size,p3dmg=P[i]["per"][2]["zul"],int_s=(p4-p3)/1000,p4_s=(e-p4)/1000)
    for gid,tag in ((257911,"z"),(259854,"m")):
        ev=w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: DamageTaken, hostilityType: Enemies, includeResources: true, startTime: %d, endTime: %d, limit: 1, filterExpression: "target.id = %d") { data } } } }'%(code,fid,p4,p4+6000,gid))["reportData"]["report"]["events"]["data"]
        x=ev[0] if ev else {}
        row[tag+"hp"]=x.get("hitPoints"); row[tag+"max"]=x.get("maxHitPoints"); row[tag+"xy"]=(x.get("x"),x.get("y"))
    # Stage One max of Zul'jan and Stage Two max of Malacrass
    for gid,tag,t0 in ((257911,"z1",s),(259854,"m2",s+int(ph[1][1]*1000))):
        ev=w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: DamageTaken, hostilityType: Enemies, includeResources: true, startTime: %d, endTime: %d, limit: 1, filterExpression: "target.id = %d") { data } } } }'%(code,fid,t0,t0+20000,gid))["reportData"]["report"]["events"]["data"]
        x=ev[0] if ev else {}
        row[tag+"max"]=x.get("maxHitPoints"); row[tag+"xy"]=(x.get("x"),x.get("y"))
    out.append(row)
json.dump(out,open("./p4.json","w"))
print("live",w.live)
for r in out:
    zp=r["zhp"]/r["zmax"]*100 if r["zhp"] is not None else -1; mp=r["mhp"]/r["mmax"]*100 if r["mhp"] is not None else -1
    import math
    d=math.dist(r["zxy"],r["mxy"])/100 if None not in r["zxy"]+r["mxy"] else -1
    print(r["code"],r["fid"],r["size"],f'intDmg {r["p3dmg"]/1e6:.0f}M int {r["int_s"]:.1f}s P4 {r["p4_s"]:.0f}s | Z1max {r["z1max"]/1e6 if r["z1max"] else 0:.0f}M Z4 {zp:.1f}% of {r["zmax"]/1e6 if r["zmax"] else 0:.0f}M = {(r["zhp"] or 0)/1e6:.0f}M | M2max {r["m2max"]/1e6 if r["m2max"] else 0:.0f}M M4 {mp:.1f}% = {(r["mhp"] or 0)/1e6:.0f}M | dist {d:.1f}yd S1 Z{r["z1xy"]} S2 M{r["m2xy"]} S4 Z{r["zxy"]} M{r["mxy"]}')
