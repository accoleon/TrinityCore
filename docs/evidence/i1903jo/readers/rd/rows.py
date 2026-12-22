"""rows.py DB RUN PARTY MEMBER FROM TO [SKIP,...]: every event row of one member between two seconds of the first gather's collapse, one line each."""
import sys, sqlite3, json
db, run, sfx, m, lo, hi = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4], float(sys.argv[5]), float(sys.argv[6])
import pickle, os
G = {k: v["guid"] for f in ("a1.pkl", "a2.pkl") if os.path.exists(f) for k, v in pickle.load(open(f, "rb")).items()} if "ip.sqlite" in db else {}
skip = set(sys.argv[7].split(",")) if len(sys.argv) > 7 else set()
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); N = {n: g for g, n in c.execute("select guid,name from bot")}
PRE = {"tank": "Viadok", "healer": "Kukokarn", "Feral": "Tuflashor", "Arms": "Tretrarrei", "Outlaw": "Saedraglia"}
if sfx in G: N.update({PRE[a] + sfx: g for a, g in G[sfx].items()})
T = [t for (t, p) in c.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, N["Viadok" + sfx])) for d in [json.loads(p)] if d["chain"] == 12 and d["result"] == "collapse_begin"][0]
for t, f, y, x, yy, p in c.execute("select t,feature,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? order by t,id", (run, N[PRE[m] + sfx], T + lo * 1000, T + hi * 1000)):
    if f in skip or f"{f}.{y}" in skip: continue
    print(f"{(t-T)/1000:7.1f} {f}.{y} ({x:.0f},{yy:.0f}) " + " ".join(f"{k}={v}" for k, v in json.loads(p).items() if v not in ("", None, 0, False))[:330] if x is not None else f"{(t-T)/1000:7.1f} {f}.{y} {p[:330]}")
