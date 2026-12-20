#!/usr/bin/env python3
"""Route pull 10 (guide chain 21) stand window of one staged party: from the chain begin to the tank's death (or 60 s after
the stand), per-second tank health, damage taken (swings, dodges, health removed, staggered, absorbed), healing received
by spell (k/s over the stand), the tank's and healer's casts by spell, cooldown/controller defensive rows.
Usage: stand_table.py DB RUN_ID SUFFIX [--from collapse|begin]"""
import collections, json, sqlite3, sys
db, run_id, suf = sys.argv[1], int(sys.argv[2]), sys.argv[3]
mode = sys.argv[5] if len(sys.argv) > 5 and sys.argv[4] == "--from" else "collapse"
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
ROLE = {"Viadok": "Brew", "Tuflashor": "Feral", "Kukokarn": "Resto", "Tretrarreis": "Arms", "Saedragliax": "Outlaw"}
party = {f"{n}{suf}": r for n, r in ROLE.items()}
tank, healer = f"Viadok{suf}", f"Kukokarn{suf}"
rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name in (%s) order by e.t"
                   % ",".join("?" * len(party)), (run_id, *party)).fetchall()
J = lambda p: json.loads(p) if p.startswith("{") else {}
start = next((t for t, n, f, ty, p in rows if ty == "keystone" and '"running"' in p), rows[0][0])
c0 = coll = death = None
for t, n, f, ty, p in rows:
    if n == tank and f == "pull" and ty == "chain":
        d = J(p)
        if d.get("chain") == 21 and d.get("result") == "begin" and c0 is None: c0 = t
        if d.get("chain") == 21 and d.get("result", "").startswith("collapse_begin") and coll is None: coll = t
    if c0 and n == tank and f == "death" and ty == "died" and death is None and t > c0: death = t
if c0 is None: sys.exit(f"{suf}: no chain 21")
a = (coll if mode == "collapse" and coll else c0) - (10000 if mode == "collapse" and coll else 0)
b = death or (a + 70000)
S = lambda t: (t - start) / 1000
print(f"== party {suf}: chain21 begin {S(c0):.1f} s, collapse {S(coll) if coll else '-'} s, tank death {S(death) if death else '-'} s; window {S(a):.1f}-{S(b):.1f}")
sec = collections.defaultdict(lambda: collections.Counter())
src = collections.defaultdict(collections.Counter); heal = collections.Counter(); casts = collections.defaultdict(collections.Counter)
other = []; absb = collections.Counter(); landed = collections.Counter(); steps = 0
for t, n, f, ty, p in rows:
    if not a <= t <= b: continue
    d = J(p); s = int((t - a) / 1000)
    if n == tank and f == "damage" and ty == "taken":
        k = "Stagger" if d.get("spell") == 124255 else (d.get("source", "?")[:18] + (":melee" if d.get("spell") == 0 else f":{d.get('spell')}"))
        c = src[k]; c["n"] += 1; c["removed"] += d.get("health_removed", 0); c["orig"] += d.get("original", 0)
        c["stag"] += d.get("staggered", 0); c["abs"] += d.get("absorbed", 0)
        if d.get("outcome") in ("dodge", "parry", "miss"): c["avoid"] += 1
        for part in filter(None, d.get("absorbs", "").split(",")):
            aid, amt = part.split(":"); absb[aid] += int(float(amt))
        sec[s]["orig"] += d.get("original", 0); sec[s]["stag"] += d.get("staggered", 0)
        sec[s]["taken"] += d.get("health_removed", 0); sec[s]["hp"] = d.get("hp", 0); sec[s]["max"] = d.get("max_hp", 1)
        if d.get("spell") == 0:
            sec[s]["swings"] += 1; sec[s]["avoid"] += d.get("outcome") in ("dodge", "parry", "miss")
            landed["all"] += d.get("outcome") not in ("dodge", "parry", "miss")
            landed["at100"] += d.get("outcome") not in ("dodge", "parry", "miss") and d.get("dodge_pct", 0) >= 100
    elif f == "heal" and ty == "done" and d.get("target") == tank:
        heal[(party[n], d.get("spell"))] += d.get("effective", 0); sec[s]["healed"] += d.get("effective", 0)
    elif n == tank and f == "spacing" and ty == "step_back" and d.get("what") == "step":
        steps += 1
    elif f == "rotation" and ty == "cast_verified" and n in (tank, healer):
        casts[party[n]][d.get("spell")] += 1
    elif f in ("cooldown", "controller", "consumable", "trinket") or (f == "damage" and ty == "stagger_cleared") or f == "death":
        if n == tank or f in ("controller", "death") or n == healer:
            other.append(f"{S(t):7.1f} {party[n]:6} {f}.{ty} {p[:160]}")
span = max((b - a) / 1000, 0.1)
print("sec  hp%  orig_k stag_k taken_k healed_k swings avoided")
for s in sorted(sec):
    c = sec[s]; print(f"{s:3d} {100*c['hp']/max(c['max'],1):5.0f} {c['orig']/1e3:7.0f} {c['stag']/1e3:6.0f} {c['taken']/1e3:8.0f} {c['healed']/1e3:8.0f} {c['swings']:6d} {c['avoid']:6d}")
print("-- taken by source (k/s over the window, n, avoided, staggered k/s, absorbed k/s)")
for k, c in sorted(src.items(), key=lambda x: -x[1]["removed"])[:14]:
    print(f"   {k:32} {c['removed']/span/1e3:7.0f} n {c['n']:3d} avoid {c['avoid']:3d} orig {c['orig']/span/1e3:6.0f} stag {c['stag']/span/1e3:6.0f} abs {c['abs']/span/1e3:6.0f}")
print(f"-- landed melee hits {landed['all']}, at a dodge chance of 100% or more (from behind) {landed['at100']}; tank step-backs {steps}")
print("-- healing received (k/s)")
for k, v in heal.most_common(16): print(f"   {k[0]:6} {k[1]:8} {v/span/1e3:7.1f}")
print("-- absorbed by aura (k/s): " + ", ".join(f"{k} {v/span/1e3:.0f}" for k, v in absb.most_common(10)))
for r, c in casts.items(): print(f"-- {r} casts: " + ", ".join(f"{k}x{v}" for k, v in c.most_common(25)))
print("-- rows"); print("\n".join(other[:60]))
