"""Ours: hits per cast at the first stand, cone/line facing rows and swings from behind.
Usage: ours_hits.py DB RUN WINDOW_S SUFFIX...  (the tank Viadok+SUFFIX's first chain 'stand' row starts the window;
it ends WINDOW_S later or at the tank's death; a party whose first stand follows a wipe is skipped). Each bot's damage events of one spell within 250 ms of the first form one cast."""
import json, sqlite3, sys
from collections import defaultdict
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); win = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
ROLES = {"Viadok": "Brewmaster", "Tretrarreis": "Arms", "Saedragliax": "Outlaw", "Tuflashor": "Feral", "Kukokarn": "Restoration"}
SPELLS = {115181: "Breath of Fire", 121253: "Keg Smash", 452333: "Overwhelming Force", 1271011: "Harmonic Surge",
          100780: "Tiger Palm", 205523: "Blackout Kick", 387621: "Dragonfire Brew", 1301418: "Aflame", 148135: "Chi Burst",
          845: "Cleave", 50622: "Bladestorm", 1300660: "Concussive Slam", 446005: "Reap the Storm", 167105: "Colossus Smash",
          106785: "Swipe", 1263908: "Unseen Swipe", 285381: "Primal Wrath", 441591: "Ravage", 1244079: "Frantic Frenzy",
          22482: "Blade Flurry", 271881: "Blade Rush"}
casts = defaultdict(list); cone = defaultdict(list); swings = [0, 0]; seconds = 0.0; parties = 0
for suf in sys.argv[4:]:
    tank = inv.get("Viadok"[:12 - len(suf)] + suf)
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tank)).fetchone()
    if not st:
        continue
    t0 = st[0]
    grp = db.execute("SELECT json_extract(payload,'$.group') FROM event WHERE run_id=? AND guid=? AND feature='pull' AND json_extract(payload,'$.group') IS NOT NULL LIMIT 1", (run, tank)).fetchone()
    if grp and db.execute("SELECT 1 FROM event WHERE run_id=? AND feature='wipe' AND type='wipe' AND json_extract(payload,'$.group')=? AND t<?", (run, grp[0], t0)).fetchone():
        print(f"{suf}: first stand after a wipe, skipped")
        continue
    td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, tank, t0)).fetchone()[0]
    t1 = min(t0 + win, td) if td else t0 + win
    parties += 1; seconds += (t1 - t0) / 1000
    for base, role in ROLES.items():
        g = inv.get(base[:12 - len(suf)] + suf)
        open_ = {}
        for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND subsystem='Combat' AND feature='damage' AND type='done' AND t BETWEEN ? AND ? ORDER BY t", (run, g, t0, t1)):
            d = json.loads(p); s = d.get("spell")
            if s not in SPELLS or d.get("periodic"):
                continue
            c = casts[(role, s)]
            if s in open_ and t - open_[s][0] <= 250:
                open_[s][1].add(d.get("target_guid"))
            else:
                open_[s] = [t, {d.get("target_guid")}]; c.append(open_[s])
        for p, in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='facing' AND type='cone' AND t BETWEEN ? AND ?", (run, g, t0, t1)):
            d = json.loads(p); cone[(role, d["spell"], d["shape"])].append((d["enemies"], d["before"], d["after"], d["turned"], d.get("free_best", -1)))
    for p, in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND t BETWEEN ? AND ?", (run, tank, t0, t1)):
        d = json.loads(p)
        if d.get("kind") == "melee":
            swings[0] += 1; swings[1] += 0 if d.get("front") else 1
print(f"parties {parties}, tank-alive seconds {seconds:.0f}")
print("hits per cast (distinct targets within 250 ms):")
for (role, s), c in sorted(casts.items()):
    h = sorted(len(x[1]) for x in c)
    print(f"  {role:11} {s:8} {SPELLS[s]:20} casts {len(h):4} hits/cast {sum(h)/len(h):5.1f} median {h[len(h)//2]:3} max {h[-1]}")
tp = len(casts.get(("Brewmaster", 100780), [])); hs = sum(len(x[1]) for x in casts.get(("Brewmaster", 1271011), []))
print(f"  Harmonic Surge targets per Tiger Palm: {hs}/{tp} = {hs/max(tp,1):.1f}")
print("facing.cone rows (enemies in the shape's radius, in the shape at the facing before, after the turn):")
for (role, s, shape), r in sorted(cone.items()):
    n = len(r)
    print(f"  {role:11} {s:8} {shape:5} rows {n:4} enemies {sum(x[0] for x in r)/n:5.1f} before {sum(x[1] for x in r)/n:5.1f} after {sum(x[2] for x in r)/n:5.1f} turned {sum(1 for x in r if x[3])}" + (f" best_any_facing {sum(x[4] for x in r)/n:5.1f}" if all(x[4] >= 0 for x in r) else ""))
print(f"tank swings taken {swings[0]}, from behind {swings[1]} ({100*swings[1]/max(swings[0],1):.0f}%)")
