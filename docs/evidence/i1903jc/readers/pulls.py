"""pulls.py DB...: the first Nalorakk pull of every party in each wave's archive: keystone level, result, seconds, deaths, first death (second, role, last blow)."""
import sys,sqlite3,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from ours import load,role
for db in sys.argv[1:]:
    c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]; seen={}
    for p in load(db,run,"Nalorakk",()):
        if p["tag"] not in seen and p["result"]: seen[p["tag"]]=p
    for key in (20,24):
        P=[p for t,p in seen.items() if (t[0] in "jk")==(key==24)]; K=[p for p in P if p["result"]=="kill"]
        print(f"== {os.path.basename(os.path.dirname(os.path.abspath(db)))} run {run} +{key}: {len(K)} kills of {len(P)} first pulls, {sum(not p['deaths'] for p in K)} without a death; kill s {sorted(round(p['len']) for p in K)}; wipe s {sorted(round(p['len']) for p in P if p['result']!='kill')}")
        print("   "+"; ".join("%s %s %.0f s, %d dead%s"%(p["tag"],p["result"],p["len"],len(p["deaths"]),", first %.0f s %s by %s %s"%(p["deaths"][0][1],role(p,p["deaths"][0][0]),p["deaths"][0][3],p["deaths"][0][2] or "melee") if p["deaths"] else "") for p in P))
