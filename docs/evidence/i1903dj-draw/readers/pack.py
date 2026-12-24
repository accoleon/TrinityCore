"""The gather second by second: creatures alive that fight, how many go for each member, the tank's health, and damage/heal rates; ours, and the log's living creatures.

  pack.py DB RUN INSTANCE FROM TO STEP
"""
import sys, importlib.util, sqlite3
from importlib.machinery import SourceFileLoader
from pathlib import Path
from collections import defaultdict, Counter
T = "/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0, T)
l = SourceFileLoader("mc", T + "mplus-compare"); m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
db, run, inst, a, b, st = sys.argv[1], sys.argv[2], int(sys.argv[3]), *map(float, sys.argv[4:7])
q = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
ref = m.resolve_ref(run, m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")))
s, k = q.execute("select started_ms,id from keystone_run where instance_id=?", (inst,)).fetchone()
N = {250: 'Bld', 65: 'Hol', 71: 'Arm', 262: 'Ele', 261: 'Sub', 268: 'Brm', 264: 'Rst', 103: 'Fer', 260: 'Out', 104: 'Gua', 577: 'Hav', 70: 'Ret', 251: 'Fro'}
who = {g: N[x] for g, x in q.execute("select guid,spec from keystone_member where keystone_run=?", (k,))}
tank = next(g for g, r in q.execute("select guid,role from keystone_member where keystone_run=?", (k,)) if r == "tank")
E = {241813, 241808, 241809, 245752, 241814, 245855, 241816}
U = {i: (lo, e, n) for i, lo, e, n in q.execute("select id,low,entry,name from unit")}
low = {lo: g for g in who for lo in [g]}
pl = ref.players(); rt = next(i for i, p in pl.items() if p["role"] == "tank")
hits = m.align.ref_side(ref, 0, b + 60)["hits"]; first, last = {}, {}
for h in hits:
    if h[4] in E: first.setdefault(h[5], h[0]); last[h[5]] = h[0]
rd = ref_d = ref.events("DamageTaken", "Friendlies", a, b)
rh = ref.events("Healing", "Friendlies", a, b)
rows = defaultdict(list)
print("ours: tank hp%, creatures targeting; log: creatures fighting (first hit..last hit), tank hp%, damage before stagger on the tank / heal on the tank, M in the step")
t = a
while t < b:
    lo, hi = s + t * 1000, s + (t + st) * 1000
    tg = {}
    for u, hp, tgt, fl in q.execute("select unit,hp,target,flags from creature_sample where instance_id=? and t between ? and ? order by t", (inst, lo, hi)):
        if U[u][1] in E: tg[u] = (hp, tgt)
    c = Counter(); 
    for u, (hp, tgt) in tg.items():
        if hp > 0 and tgt: c[next((who[g] for g in who if U.get(tgt, (0,))[0] == g), "?")] += 1
    hp = q.execute("select min(100.0*hp/max_hp),avg(100.0*hp/max_hp) from member_sample where instance_id=? and guid=? and t between ? and ?", (inst, tank, lo, hi)).fetchone()
    dt = q.execute("select sum(damage) from damage_taken where instance_id=? and guid=? and t between ? and ? and spell is not 124255", (inst, tank, lo, hi)).fetchone()[0] or 0
    sg = q.execute("select sum(damage) from damage_taken where instance_id=? and guid=? and t between ? and ? and spell=124255", (inst, tank, lo, hi)).fetchone()[0] or 0
    he = q.execute("select sum(effective) from heal_done where instance_id=? and target=(select id from unit where low=? and entry=0) and t between ? and ?", (inst, tank, lo, hi)).fetchone()[0] or 0
    dd = q.execute("select sum(amount) from damage_done where instance_id=? and t between ? and ?", (inst, lo, hi)).fetchone()[0] or 0
    live = sum(1 for x in first if first[x] <= t + st and last[x] >= t)
    lhp = [100 * p[4] / p[5] for p in ref.positions().get(f"{rt}.0", []) if t <= p[0] < t + st and p[5]]
    ld = sum(e.get("amount", 0) + e.get("absorbed", 0) for e in rd if e.get("type") == "damage" and e.get("targetID") == rt and t <= ref.fs(e["timestamp"]) < t + st and e["abilityGameID"] != 124255)
    lsg = sum(e.get("amount", 0) for e in rd if e.get("type") == "damage" and e.get("targetID") == rt and t <= ref.fs(e["timestamp"]) < t + st and e["abilityGameID"] == 124255)
    lh = sum(e.get("amount", 0) for e in rh if e.get("type") == "heal" and e.get("targetID") == rt and t <= ref.fs(e["timestamp"]) < t + st)
    lab = sum(e.get("amount", 0) for e in rh if e.get("type") == "absorbed" and e.get("targetID") == rt and t <= ref.fs(e["timestamp"]) < t + st)
    ldd = sum(h[3] for h in hits if t <= h[0] < t + st)
    print(f"{t:5.0f} OURS live {sum(c.values()):2} {dict(c)} tank min {hp[0] or 0:.0f} avg {hp[1] or 0:.0f} hits {dt/1e6:.1f} stagger {sg/1e6:.1f} heal {he/1e6:.1f} party dmg {dd/1e6:.0f} || LOG live {live:2} tank min {min(lhp, default=0):.0f} avg {sum(lhp)/max(1,len(lhp)):.0f} hits {ld/1e6:.1f} stagger {lsg/1e6:.1f} heal {lh/1e6:.1f} absorbs {lab/1e6:.1f} party dmg {ldd/1e6:.0f}")
    t += st
