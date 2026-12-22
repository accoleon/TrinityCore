import json,collections as C
for o in json.load(open("win.json")):
    r=o["run"]; t0=r["s"]+o["t"]; ab={a["gameID"]:a["name"] for a in o["m"]["abilities"]}; ac={a["id"]:a for a in o["m"]["actors"]}
    print("\n=====",r["key"],r["code"],r["fight"],o["t"]/1000,"killing",[ab.get(d[2]) for d in r["deaths"] if d[0]==o["t"]])
    hit=C.defaultdict(C.Counter)
    for e in o["ev"]["DamageTaken"]:
        if e["type"]=="damage" and e.get("abilityGameID")==1 and e["targetID"] in ac and str(e["targetID"]) in r["role"]:
            hit[int((e["timestamp"]-t0)//3000)*3][r["spec"][str(e["targetID"])].split("-")[1]]+=1
    print("melee swings per 3 s on:",{k:dict(v) for k,v in sorted(hit.items())})
    rows=C.defaultdict(list)
    for e in o["ev"]["Casts"]:
        if e["type"]=="cast" and str(e.get("sourceID")) in r["role"] and e["timestamp"]>=t0-500:
            rows[e["sourceID"]].append(f'{(e["timestamp"]-t0)/1000:.1f} {ab.get(e["abilityGameID"],e["abilityGameID"])}')
    for s,v in rows.items(): print("  ",r["spec"][str(s)],"; ".join(v))
