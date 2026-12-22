"""Raw Nalorakk-window events of the stored Den of Nalorakk runs, one JSON per run (Warcraft Logs, cached by the shared client)."""
import sys, json, glob, os, importlib.machinery, importlib.util
R="/home/accoleon/wowmidnight"; OUT="/home/accoleon/wowmidnight-runtime/scratch/i1903dw/ref"
os.makedirs(OUT,exist_ok=True)
l=importlib.machinery.SourceFileLoader("wclref",R+"/tools/wcl-ref/wcl-ref"); s=importlib.util.spec_from_loader("wclref",l); m=importlib.util.module_from_spec(s); sys.modules["wclref"]=m; l.exec_module(m)
w=m.make_client(None,40,False,False)
IDS="1242860,1242869,1242887,1242953,1242976,1243002,1243011,1243273,1243408,1243569,1255385,1255577,1262253,1297792,1297793,1297794,1297797,1261776,1261781,1243063,1297796"
def q(code,fid,win,typ,host,flt,res=True):
    out=[];st=win[0]
    while st is not None and st<win[1]:
        g='{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], hostilityType: %s, startTime: %d, endTime: %d, includeResources: %s, filterExpression: "%s", limit: 10000) { data nextPageTimestamp } } } }'%(code,typ,fid,host,st,win[1],"true" if res else "false",flt.replace('"','\\"'))
        e=w.query(g)["reportData"]["report"]["events"]; out+=e["data"]; st=e.get("nextPageTimestamp")
    return out
want=sys.argv[1:]
for f in sorted(glob.glob(R+"/docs/reference/wcl/12825-*.json")):
    d=json.load(open(f)); code,fid,key=d["report"],d["fight"],d.get("keystone")
    if want and code not in want: continue
    p=f"{OUT}/{key:02d}-{code}-{fid}.json"
    if os.path.exists(p): continue
    fi=w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers } masterData { actors { id name type subType gameID petOwner } } } } }'%(code,fid))["reportData"]["report"]
    fe=fi["fights"][0]
    base=q(code,fid,(fe["startTime"],fe["endTime"]),"All","Enemies",'source.name = "Nalorakk" and ability.id in (1242860,1243569)',False)
    if not base: print("no boss",key,code); continue
    win=(max(fe["startTime"],base[0]["timestamp"]-12000),fe["endTime"])
    doc={"code":code,"fight":fid,"key":key,"win":win,"players":fe["friendlyPlayers"],"specs":d.get("players"),"actors":[{k:a[k] for k in("id","type","subType","gameID","petOwner")}|({"name":a["name"]} if a["type"]!="Player" else {}) for a in fi["masterData"]["actors"]]}
    doc["boss"]=q(code,fid,win,"All","Enemies",f"ability.id in ({IDS})")
    doc["bossf"]=q(code,fid,win,"All","Friendlies",f"ability.id in ({IDS})")
    doc["taken"]=q(code,fid,win,"DamageTaken","Friendlies","ability.id > 0")
    doc["pcast"]=q(code,fid,win,"Casts","Friendlies","ability.id > 0")
    doc["heal"]=q(code,fid,win,"Healing","Friendlies","ability.id > 0")
    doc["deaths"]=q(code,fid,win,"Deaths","Friendlies","ability.id >= 0")
    json.dump(doc,open(p,"w")); print(key,code,{k:len(v) for k,v in doc.items() if isinstance(v,list)},w.points_line(),flush=True)
