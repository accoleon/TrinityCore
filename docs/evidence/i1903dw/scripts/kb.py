from echo import *
s0=open("fetch.py").read().split("want=")[0]; exec(s0)
rows=[]
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    for e in ev:
        if e.get("abilityGameID")==1255577 and e["type"]=="applydebuff":
            E=echoes.get((e["sourceID"],e.get("sourceInstance",1)))
            if E and E["pos"]: rows.append((d["key"],[round(math.dist(at(e["targetID"],e["timestamp"]+t),E["pos"]),1) if at(e["targetID"],e["timestamp"]+t) else None for t in(-250,0,250,500,750,1000,1250,1500,2000,2500,3000)]))
print(*rows,sep="\n")
for c,fid in(("Rq8vjW6TXLaMwYPA",1),("g1yVTahJpmx7ndZk",33),("YPxmLq9wt4nN1T3J",2),("2G3CADVbzPkTR1YM",22)):
    g='{ reportData { report(code: "%s") { events(dataType: DamageDone, fightIDs: [%d], startTime: 0, endTime: 99999999, filterExpression: "target.name = \\"Echo of Nalorakk\\"", limit: 100) { data } } } }'%(c,fid)
    print(c,"player damage events on Echoes:",len(w.query(g)["reportData"]["report"]["events"]["data"]))
# nearest non-bearer / bearer distance to every Echo when its own Maul lands: does the area hit at the distance?
