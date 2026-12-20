import json,sqlite3,sys,statistics
db,run,js=sys.argv[1],int(sys.argv[2]),sys.argv[3]
con=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
P=json.load(open(js)); res=[]
for p in P:
    gs={v["guid"]:k for k,v in p["players"].items()}
    tank=p["players"]["Monk-Brewmaster"]["guid"]
    td=con.execute("select min(t) from event where run_id=? and feature='death' and type='died' and guid=? and t>=?",(run,tank,p["start"])).fetchone()[0]
    st=p["stand_s"]
    res.append((p["suffix"], round(st,1) if st else None, round((td-p["start"])/1000,1) if td else None, round((p["end"]-p["start"])/1000)))
for r in res: print(r)
d=[r[2]-r[1] for r in res if r[1] and r[2]]
print("tank death after stand: median", statistics.median(d) if d else None, "n", len(d), "of stands", sum(1 for r in res if r[1]))
