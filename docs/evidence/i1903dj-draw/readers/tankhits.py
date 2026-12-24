"""Raw melee on the tank per step, ours beside the log: swings, hits, amount before absorbs and stagger, the most swings within 0.2 s.

  tankhits.py DB RUN INSTANCE FROM TO STEP
"""
import sys, importlib.util, sqlite3
from importlib.machinery import SourceFileLoader
from pathlib import Path
T = "/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0, T)
l = SourceFileLoader("mc", T + "mplus-compare"); m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
db, run, inst, a, b, st = sys.argv[1], sys.argv[2], int(sys.argv[3]), *map(float, sys.argv[4:7])
q = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
ref = m.resolve_ref(run, m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")))
s, k = q.execute("select started_ms,id from keystone_run where instance_id=?", (inst,)).fetchone()
tank = q.execute("select guid from keystone_member where keystone_run=? and role='tank'", (k,)).fetchone()[0]
ours = [((t - s) / 1000, (d or 0) + (ab or 0)) for t, d, ab in q.execute("select t,damage,absorbed from damage_taken where instance_id=? and guid=? and spell=0", (inst, tank))]
pl = ref.players(); rt = next(i for i, p in pl.items() if p["role"] == "tank")
log = [(ref.fs(e["timestamp"]), e.get("amount", 0) + e.get("absorbed", 0) + e.get("blocked", 0) * 0) for e in ref.events("DamageTaken", "Friendlies", a, b) if e.get("type") == "damage" and e.get("targetID") == rt and e["abilityGameID"] == 1]
def row(x, t):
    w = sorted(v for v in x if t <= v[0] < t + st); hit = [v for v in w if v[1] > 0]
    burst = max((sum(1 for v in w if u[0] <= v[0] < u[0] + .2) for u in w), default=0)
    big = max((sum(v[1] for v in w if u[0] <= v[0] < u[0] + .2) for u in w), default=0)
    return f"swings {len(w):3} hit {len(hit):3} raw {sum(v[1] for v in w)/1e6:5.1f} M avg {sum(v[1] for v in hit)/max(1,len(hit))/1e3:4.0f}k most in 0.2 s {burst:2} = {big/1e6:.1f} M"
t = a
while t < b: print(f"{t:4.0f} OURS {row(ours, t)} || LOG {row(log, t)}"); t += st
