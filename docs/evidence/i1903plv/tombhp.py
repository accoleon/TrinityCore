"""tombhp.py DB KEYLETTER WAVE_SECOND: per half second each tomb's damage dealt so far in percent, and per member what it struck (tombs/other, thousands)."""
import sqlite3, sys, collections
db, key, w = sys.argv[1], sys.argv[2], float(sys.argv[3])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
inst = [r[0] for r in c.execute("select distinct instance_id from keystone_run order by 1")][ord(key) - 97]
run, m = c.execute("select id, started_ms from keystone_run where instance_id=? order by id desc limit 1", (inst,)).fetchone()
mem = {g: n[:6] + "/" + str(s) for g, n, s in c.execute("select guid,name,spec from keystone_member where keystone_run=?", (run,))}
unit = {i: (low, e, n) for i, low, e, n in c.execute("select id,low,entry,name from unit")}
tombs = {unit[u][0]: (b, e, hp) for u, b, e, hp in c.execute("select unit,begin_ms,end_ms,max_hp from creature_combat where instance_id=? and begin_ms between ? and ?", (inst, m + w * 1000 - 1500, m + w * 1000 + 1500)) if unit[u][1] == 246591}
t0 = min(b for b, _, _ in tombs.values()); done = collections.Counter(); bins = collections.defaultdict(collections.Counter)
for q in ("select t,guid,target,amount from damage_done", "select t,guid,target,original from damage_white", "select t,guid,target,original from damage_pet_white"):
    for t, g, tg, n in c.execute(q + " where instance_id=? and t between ? and ?", (inst, t0 - 100, t0 + 9000)):
        bins[(t - t0) // 500][(g, unit.get(tg, (0, 0))[0] if unit.get(tg, (0, 0))[1] == 246591 else 0)] += n or 0
print("tombs", {l: f"end +{((e or 0)-b)/1000:.1f} hp {hp//1000}k" for l, (b, e, hp) in tombs.items()})
for k in sorted(bins):
    for (g, l), n in bins[k].items(): done[l] += n
    print(f"+{k/2:.1f} " + " ".join(f"{l}:{100*done[l]/tombs[l][2]:.0f}%" for l in sorted(tombs)) + " | " + "; ".join(f"{mem.get(g,g)} " + "+".join(f"{l or 'x'}:{n//1000}" for (gg, l), n in sorted(bins[k].items(), key=lambda q: -q[1]) if gg == g and n > 4000) for g in mem))
