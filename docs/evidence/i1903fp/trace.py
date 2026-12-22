"""trace.py KEY N SPEC [LO HI]: one dealer's rows round our N-th stand of an archive."""
import math
import sqlite3, sys
from latency import *
key, n, spec = sys.argv[1], int(sys.argv[2]), next(s for s in SPECS if sys.argv[3].lower() in s.lower()); lo, hi = (float(x) for x in (sys.argv[4:6] or (-6, 9)))
q = [q for q in G["ours"] if q.key == key][n]; path, run, start, group = q.db; con = sqlite3.connect(f"file:{path}?mode=ro&immutable=1", uri=True); t0 = start + int(q.S * 1000)
g = next(g for g, m in next(s for s in L.ours(key) if s.start == start and s.group == group).guids.items() if m["spec"] == spec); w = q.row["stand"][1]
print(q.label, spec, "stand kind", w["kind"], "wait", round(w["wait_x"]), round(w["wait_y"]), "tank", round(w["x"]), round(w["y"]), "fighting", w["fighting"])
for t, x, y, ty, p in con.execute("select t,x,y,type,payload from event where guid=? and t between ? and ? and type not in ('done','aura','projection','leg','taken','white','entry','deadly') order by t,id", (g, t0 + lo * 1000, t0 + hi * 1000)):
    d = json.loads(p); print(f"{(t - t0) / 1000:6.2f} {math.dist((x, y), (w['wait_x'], w['wait_y'])) if x else -1:5.1f} yd {ty:16s}", " ".join(f"{k}={str(v)[:44]}" for k, v in d.items() if k in ("what", "spell", "target", "reason", "outcome", "distance_start", "owner", "source", "activity", "why", "result", "share_pct", "power_before", "detail", "moved_yd", "victim", "by", "kind"))[:200])
