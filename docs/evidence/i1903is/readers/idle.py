"""idle.py PICKLE DB RUN [FROM TO]: per party and member the seconds without a cast (gaps over 1.6 s between casts that take the global cooldown), split into dead, held by the threat ceiling, and the rest with the last rows' reason; the reference first."""
import sys, pickle, sqlite3, json
from common import *
O = pickle.load(open(sys.argv[1], "rb")); R = pickle.load(open("ref.pkl", "rb"))
c = sqlite3.connect(f"file:{sys.argv[2]}?mode=ro", uri=True); run = int(sys.argv[3])
LO, HI = (float(sys.argv[4]), float(sys.argv[5])) if len(sys.argv) > 5 else (0, 31)
def gaps(P, m, dead):
    ts = [LO] + sorted(x[0] for x in P["casts"] if x[1] == m and LO <= x[0] < HI) + [HI]
    return [(a, b) for a, b in zip(ts, ts[1:]) if b - a > 1.6]
def over(iv, a, b): return sum(max(0, min(y, b) - max(x, a)) for x, y in iv)
for m in ("tank", "Feral", "Arms", "Outlaw"):
    g = gaps(R, m, []); print(f"{m:7} ref  idle {sum(b-a-1 for a,b in g):5.1f}")
    for s, P in O.items():
        T = P["T"]; gid = P["guid"][m]; held = []; dead = []; a = None
        for t, f, y, p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and (type in ('threat_hold','died','revived')) order by t", (run, gid)):
            t = (t - T) / 1000; d = json.loads(p)
            if y == "threat_hold":
                if d["what"].startswith("hold") and a is None: a = t
                elif not d["what"].startswith("hold") and a is not None: held.append((a, t)); a = None
            elif y == "died": dead.append([t, 999])
            elif dead: dead[-1][1] = min(dead[-1][1], t)
        # a hold ends with the last hold row plus 3 s when no resume row follows (a dropped target clears it)
        if a is not None: held.append((a, HI))
        g = gaps(P, m, dead); I = sum(b - a - 1 for a, b in g); D = sum(over(dead, a, b) for a, b in g); H = sum(over(held, a + .5, b) for a, b in g if not over(dead, a, b))
        print(f"{m:7} {s:4} idle {I:5.1f}  dead {D:5.1f}  held {H:5.1f}  gaps " + " ".join(f"{a:.0f}-{b:.0f}" for a, b in g))
