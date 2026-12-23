"""Per boss and log: each ability's hits per member and the damage before mitigation as a rate, by role; ours (run 3) beside it."""
from logs import *
import sqlite3, json, statistics as st, sys
from collections import defaultdict
DB="/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite"
B={"The Hoardmonger":(3207,{241812}),"Sentinel of Winter":(3208,{244100,244759,244696}),"Nalorakk":(3209,{246404,247301})}
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True)
TANK={250,268,104,66,73,581}; HEAL={264,65,270,105,256,257,1468}
spec={}
for g,p in c.execute("select guid,payload from event where feature='spec' and type='spec_set' and run_id=3"): spec[g]=json.loads(p)["to"]
def role(s): return "tank" if s in TANK else "heal" if s in HEAL else "dps"
for boss,(enc,ents) in B.items():
    L=defaultdict(lambda:defaultdict(dict)); names=[]
    for r,k,f in runs():
        ac,ab=f.master(); pl=f.players()
        for p in pulls(f,boss):
            lo,hi=p["fight_start_s"],p["fight_end_s"]; lab=f"+{k}/{r%1000}"; names.append(lab)
            n=defaultdict(int); d=defaultdict(int)
            for e in f.events("DamageTaken","Friendlies",lo,hi):
                g=ac.get(e.get("sourceID"),{}).get("gameID")
                s=e["abilityGameID"]
                if e["type"]!="damage" or e["targetID"] not in pl or not(g in ents or s in(1255577,1242887,1243408,1262253,1252825,1297749)): continue
                ro=pl[e["targetID"]]["role"]; ro={"healer":"heal"}.get(ro,ro)
                n[s,ro]+=1; d[s,ro]+=e.get("amount",0)+e.get("absorbed",0)
            for q in n: L[q[0]][q[1]][lab]=(n[q]/(hi-lo)*60/(3 if q[1]=="dps" else 1), d[q]/n[q]/1e3)
    O=defaultdict(lambda:defaultdict(dict)); on=[]
    for i,inst,lo,hi in c.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=3 and encounter_id=? and result='kill'",(enc,)).fetchall():
        lab=f"i{inst}"; on.append(lab); n=defaultdict(int); d=defaultdict(int)
        ps=[g for g,in c.execute("select guid from encounter_player where encounter=?",(i,))]
        for g,p in c.execute(f"select guid,payload from event where run_id=3 and feature='damage' and type='taken' and t between ? and ? and guid in ({','.join(map(str,ps))})",(lo,hi)):
            q=json.loads(p)
            if q["source_entry"] not in ents: continue
            z=(q["spell"] or 1,role(spec.get(g))); n[z]+=1; d[z]+=q["original"]
        for q in n: O[q[0]][q[1]][lab]=(n[q]/(hi-lo)*60000/(3 if q[1]=="dps" else 1), d[q]/n[q]/1e3)
    print(f"## {boss}: hits a member-minute (damage a hit, k)\n   logs {names}\n   ours {on}")
    for s in sorted(set(L)|set(O)):
        nm=next((f.master()[1].get(s) for f in [cachef] if 0),None) if 0 else ab.get(s,"")
        for ro in("tank","heal","dps"):
            a=L[s].get(ro,{}); b=O[s].get(ro,{})
            if not a and not b: continue
            print(f"{s} {nm[:22]:22} {ro}: "+" ".join(f"{a[x][0]:.1f}({a[x][1]:.0f})" if x in a else "-" for x in names)+" || "+" ".join(f"{b[x][0]:.1f}({b[x][1]:.0f})" if x in b else "-" for x in on))
