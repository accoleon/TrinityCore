#!/usr/bin/env python3
"""The first Starvation Effigy (245567) per party: summon (Spirit of Hunger's 1238760 enemy_cast) in key seconds, the first
melee hit on it (Arms or Feral, `Combat.damage.done`), the tank's distance to that hitter at that moment (the Effigy's
distance proxy: a melee hit lands within ~5 yd of it), its death (Group.pull.kill) and time to die.
Usage: effigy.py DB RUN"""
import json, math, sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("select guid,name from bot")}
start, level = {}, {}
for t, p in c.execute("select t,payload from event where run_id=? and feature='run' and type='keystone' order by id", (run,)):
    d = json.loads(p)
    if d.get("result") == "running" and d["group"] not in start:
        start[d["group"]] = (t, d.get("level"), d.get("holder", "")[-2:])
inst = {}
for p, in c.execute("select payload from event where run_id=? and type='chain' and feature='pull'", (run,)):
    d = json.loads(p)
    inst.setdefault(d["group"], d.get("instance_id"))
rows = {}
for g, (st, lv, sfx) in sorted(start.items(), key=lambda kv: kv[1][2]):
    i = inst.get(g)
    s = c.execute("select min(t) from event where run_id=? and type='enemy_cast' and json_extract(payload,'$.spell')=1238760 and json_extract(payload,'$.instance_id')=?", (run, i)).fetchone()[0]
    if not s:
        continue
    mem = [k for k, n in names.items() if n.endswith(sfx) and n[:-2] in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarrei", "Saedraglia")]
    tank = next((k for k in mem if names[k].startswith("Viadok")), None)
    melee = [k for k in mem if names[k][:-2] in ("Tuflashor", "Tretrarrei")]
    q = ",".join("?" * len(melee))
    hit = c.execute(f"select t,x,y from event where run_id=? and guid in ({q}) and type='done' and json_extract(payload,'$.target_entry')=245567 and t>=? order by t limit 1", (run, *melee, s)).fetchone()
    yd = None
    if hit and tank:
        tp = c.execute("select x,y from event where run_id=? and guid=? and x is not null and abs(t-?)<=1500 order by abs(t-?) limit 1", (run, tank, hit[0], hit[0])).fetchone()
        if tp:
            yd = math.hypot(hit[1] - tp[0], hit[2] - tp[1])
    dead = c.execute("select min(t) from event where run_id=? and type='kill' and feature='pull' and json_extract(payload,'$.group')=? and json_extract(payload,'$.entry')=245567 and t>=?", (run, g, s)).fetchone()[0]
    rows[sfx] = (lv, (s - st) / 1000, (hit[0] - s) / 1000 if hit else None, yd, (dead - s) / 1000 if dead else None)
f = lambda v: "-" if v is None else f"{v:.1f}"
print("| party | key | summon key s | first melee hit after summon s | tank to hitter yd | time to die s |\n|---|---|---|---|---|---|")
for sfx, (lv, s, h, yd, ttd) in sorted(rows.items(), key=lambda kv: (-(kv[1][0] or 0), kv[0])):
    print(f"| {sfx} | {lv} | {s:.0f} | {f(h)} | {f(yd)} | {f(ttd)} |")
for lv in sorted({r[0] for r in rows.values()}, reverse=True):
    v = [r for r in rows.values() if r[0] == lv]
    med = lambda xs: f"{statistics.median(xs):.1f}" if xs else "-"
    print(f"\n+{lv}: {len(v)} parties; median first hit after summon {med([r[2] for r in v if r[2] is not None])} s, tank to hitter "
          f"{med([r[3] for r in v if r[3] is not None])} yd, time to die {med([r[4] for r in v if r[4] is not None])} s (died {sum(1 for r in v if r[4] is not None)})")
print("\nReference Rq8vjW6TXLaMwYPA#1: summoned at stand +4.7 s, 7.8 yd from the tank, dead 12.7 s after its summon (i1903cy ref-effigies).")
