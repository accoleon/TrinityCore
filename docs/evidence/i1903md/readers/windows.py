import sys,json,collections as C; sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib"); import wcl
from pathlib import Path
w=wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=215)
L=json.load(open("logs.json")); out=[]
for r in L:
    for t,tg,_ in r["deaths"]:
        if r["role"][str(tg)]!="tanks": continue
        s=r["s"]+t-4000; e=r["s"]+t+25000
        try:
            m=w.query('{ reportData { report(code: "%s") { masterData { actors { id type subType gameID petOwner } abilities { gameID name } } } } }'%r["code"])["reportData"]["report"]["masterData"]
            evs={}
            for typ,x in (("Casts",""),("DamageTaken",""),("Debuffs",", hostilityType: Enemies")):
                evs[typ]=w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], startTime: %d, endTime: %d, dataType: %s, limit: 10000%s) { data } } } }'%(r["code"],r["fight"],s,e,typ,x))["reportData"]["report"]["events"]["data"]
        except wcl.WclError as x: print(x); continue
        out.append(dict(run=r,t=t,m=m,ev=evs))
json.dump(out,open("win.json","w"))
