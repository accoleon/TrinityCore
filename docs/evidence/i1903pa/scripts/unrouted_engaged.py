import sqlite3,json,collections
exec(open("/tmp/k20.py").read().split('H={')[0])
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
W=collections.defaultdict(set); K=collections.defaultdict(set); inst=set()
for ty,p in db.execute("select type,payload from event where run_id=3 and feature='pull' and type in ('engaged','kill')"):
    try: j=json.loads(p)
    except ValueError: continue
    inst.add(j.get("instance_id")); s=str(j.get("spawn_id") or "")
    if s in SP: (W if ty=="engaged" else K)[s].add(j["instance_id"])
print("instances",sorted(inst)); print("creature | engaged in | killed in | route wide | (none is on route blood)")
for s in sorted(set(W)|set(K)):
    if s not in BL and SP[s]["id"] in {"241869","241814","241872","241874","241876","245146","241816","245752","245190","245143","245855","245139","241911","241808","250478","241813","245145"}: print(SP[s]["id"],s,"|",len(W[s]),"|",len(K[s]),"|",next((f"pull {k}" for k,v in R.items() if s in v),"left out"))
