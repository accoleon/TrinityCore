#!/usr/bin/env python3
"""Route pull 10's chained gather (guide chain 21) of one party: begin, first draw or hit, end and why, the draws, the
tank's lowest health, the tank's damage taken and the healer's heals per second, the healer's largest distance to the tank,
and the deaths up to 30 s after the gather. Usage: gather21.py DB RUN_ID SUFFIX"""
import bisect, collections, json, math, sqlite3, sys
db, run_id, suf = sys.argv[1], int(sys.argv[2]), sys.argv[3]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
party = {f"{n}{suf}" for n in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")}
tank, healer = f"Viadok{suf}", f"Kukokarn{suf}"
rows = con.execute("select e.t,b.name,e.feature,e.type,e.x,e.y,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? order by e.t",
                   (run_id,)).fetchall()
start = next(t for t, n, f, ty, x, y, p in rows if n in party and ty == "keystone" and '"running"' in p)
t0 = t1 = None; why = None; draws = []
for t, n, f, ty, x, y, p in rows:
    if n != tank or f != "pull" or ty != "chain":
        continue
    d = json.loads(p); s = (t - start) / 1000
    if d.get("chain") != 21:
        continue
    if d.get("result") == "begin" and t0 is None:
        t0 = s
    elif d.get("result") in ("draw", "draw_failed"):
        draws.append(f"{s:.1f} {d['result']} {d['name']} {d['spawn_id']} leg {d['leg']} at {d['distance']:.1f} yd")
    elif d.get("result") == "leash":
        draws.append(f"{s:.1f} leash wait_yd {d['wait_yd']:.1f} hp {d['tank_hp_pct']:.0f}%")
    elif t0 is not None and t1 is None and d.get("result") in ("gathered", "tank_health", "timeout", "stalled"):
        t1, why = s, d.get("result")
if t0 is None:
    print(f"party {suf}: route pull 10's gather not reached"); sys.exit()
t1 = t1 or t0 + 45
pos = collections.defaultdict(list); taken = collections.Counter(); heal = collections.Counter(); minhp = 100.0; deaths = []
first_hit = None
for t, n, f, ty, x, y, p in rows:
    if n not in party:
        continue
    s = (t - start) / 1000
    if x is not None:
        pos[n].append((s, x, y))
    if f == "death" and ty == "died" and t0 <= s <= t1 + 30:
        deaths.append(f"{s:.1f} {n}")
    if not t0 <= s <= t1 or not p.startswith("{"):
        continue
    d = json.loads(p)
    if f == "damage" and ty == "taken" and n == tank:
        taken["tank"] += d.get("damage", 0) + d.get("absorbed", 0)
        minhp = min(minhp, 100 * d["hp"] / d["max_hp"])
        if first_hit is None and d.get("source_entry"):
            first_hit = s
    elif f == "heal" and ty == "done" and n == healer:
        heal["healer"] += d.get("effective", 0)
def at(n, s):
    L = pos[n]; i = bisect.bisect_left(L, (s,)); c = [L[j] for j in (i - 1, i) if 0 <= j < len(L)]
    return min(c, key=lambda q: abs(q[0] - s)) if c else None
far = 0.0
s = t0
while s <= t1:
    a, b = at(tank, s), at(healer, s)
    if a and b:
        far = max(far, math.hypot(a[1] - b[1], a[2] - b[2]))
    s += 0.5
dur = t1 - t0
fh = f"{first_hit:.1f}" if first_hit else "-"
print(f"party {suf}: gather {t0:.1f}-{t1:.1f} s ({dur:.1f} s, {why}); first enemy hit on the tank {fh} s "
      f"({t1 - first_hit:.1f} s from it to the end)" if first_hit else "")
print(f"  tank lowest health {minhp:.0f}%, tank taken {taken['tank']/dur/1e3:.0f}k/s, healer heals {heal['healer']/dur/1e3:.0f}k/s, healer farthest from tank {far:.0f} yd")
print("  draws/leash:", "; ".join(draws) or "none")
print("  deaths to 30 s after:", "; ".join(deaths) or "none")
