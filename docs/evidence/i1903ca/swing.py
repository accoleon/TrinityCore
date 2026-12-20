import json,sqlite3,sys,statistics
db,run,js=sys.argv[1],int(sys.argv[2]),sys.argv[3]
con=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
P=json.load(open(js)); rates=[]; gaps={"main":[],"off":[]}; tot=0; span=0
for p in P:
    if not p["stand_s"]: continue
    g=p["players"]["Rogue-Outlaw"]["guid"]
    lo=p["start"]+p["stand_s"]*1000
    d=con.execute("select min(t) from event where run_id=? and feature='death' and type='died' and guid=? and t>=?",(run,g,lo-60000)).fetchone()[0]
    hi=min(lo+30000,p["end"], d or 1e18)
    if hi-lo<5000: continue
    rows=con.execute("select t,payload from event where guid=? and run_id=? and feature='damage' and type='white' and t between ? and ?",(g,run,lo,hi)).fetchall()
    rates.append(len(rows)/((hi-lo)/1000)); tot+=len(rows); span+=(hi-lo)/1000
    for h in gaps:
        ts=[t for t,x in rows if json.loads(x)["hand"]==h]; gaps[h]+=[b-a for a,b in zip(ts,ts[1:]) if b-a>50]
print(js, "Outlaw swings/s alive at stand: pooled", round(tot/span,2) if span else None, "per party", [round(r,2) for r in sorted(rates)], "median gap main/off ms", statistics.median(gaps["main"]) if gaps["main"] else None, statistics.median(gaps["off"]) if gaps["off"] else None)
