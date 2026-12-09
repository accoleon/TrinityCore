import sys, json, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
for f in ("fights.json","fights_ula.json"):
    fs=json.load(open("./"+f)); tot=[];dur=[];rd=[];act=[]
    for code,fid,s,e,size in fs:
        t=w.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d]) } } }'%(code,fid))["reportData"]["report"]["table"]["data"]
        ents=[x for x in t["entries"] if x.get("type") not in ("Pet","NPC")]
        T=sum(x["total"] for x in ents); sec=t["totalTime"]/1000
        tot.append(T);dur.append(sec);rd.append(T/sec)
        act.append(st.median([x.get("activeTime",0)/t["totalTime"] for x in ents if x.get("activeTime")]))
    print(f, "n",len(fs),"dur med",round(st.median(dur)),"total dmg med M",round(st.median(tot)/1e6),"raid dps med M",round(st.median(rd)/1e6,2),"active med",round(st.median(act),2),"live",w.live)
