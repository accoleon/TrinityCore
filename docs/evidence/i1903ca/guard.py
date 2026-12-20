import json,sqlite3,sys,collections
db,run,js=sys.argv[1],int(sys.argv[2]),sys.argv[3]
con=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
P=json.load(open(js)); c=collections.Counter(); n=0
for p in P:
    if not p["stand_s"]: continue
    n+=1
    gs=[v["guid"] for k,v in p["players"].items() if k in ("Warrior-Arms","Rogue-Outlaw","Druid-Feral")]
    for w,(a,b) in {"gather(-15..0)":(-15,0),"stand(0..30)":(0,30)}.items():
        lo=p["start"]+(p["stand_s"]+a)*1000; hi=p["start"]+(p["stand_s"]+b)*1000
        k=con.execute(f"select count(*) from event where run_id=? and feature='target' and type='assist' and json_extract(payload,'$.what')='attack' and json_extract(payload,'$.reason') like '%guard order%' and guid in ({','.join(map(str,gs))}) and t between ? and ?",(run,lo,hi)).fetchone()[0]
        c[w]+=k
print(n, {k:round(v/n,1) for k,v in c.items()}, "guard attacks per party")
