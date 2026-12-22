"""unit.py DB RUN PARTY GUIDTAIL FROM TO: every row of the party that names a creature (the low part of its guid, hex), seconds from the first collapse."""
import sys, sqlite3, json, pickle
db, run, s, tail, lo, hi = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4].upper(), float(sys.argv[5]), float(sys.argv[6])
P = next(v for f in sys.argv[7:] or ("a1.pkl", "a2.pkl") for k, v in pickle.load(open(f, "rb")).items() if k == s)
G = {g: m for m, g in P["guid"].items()}; T = P["T"]; low = str(int(tail, 16))
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
for t, g, f, y, x, yy, p in c.execute(f"select t,guid,feature,type,x,y,payload from event where run_id=? and guid in ({','.join(map(str, G))}) and t between ? and ? order by t,id", (run, T + lo * 1000, T + hi * 1000)):
    d = json.loads(p)
    if not any((isinstance(v, str) and v.upper().endswith("0" + tail)) or (k.endswith("guid") and str(v) == low) for k, v in d.items()): continue
    print(f"{(t-T)/1000:7.1f} {G[g]:6} {f}.{y} ({x:.0f},{yy:.0f}) " + " ".join(f"{k}={v}" for k, v in d.items() if v not in ("", None, 0, False) and k in ("what","result","reason","spell","amount","victim","outcome","kind","state","role","source","step","name","health_removed","target","mine","hers","holder")))
