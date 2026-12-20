#!/usr/bin/env python3
"""One staged Den of Nalorakk party's run against the reference Rq8vjW6TXLaMwYPA#1: times from the keystone start
(run.keystone 'running'): the controller's keystone lust orders (controller.keystone_lust: route pull, victim) and the lust
casts landed (rotation.lust_order and Bloodlust 2825 / Heroism 32182 / Time Warp 80353 / Fury of the Aspects 390386 casts),
against the guide's lines (route pull 7 at 34.3 s, route pull 20 at 679.7 s); the chained gathers (pull.chain begin -> its end
row, collapse rows, tank minimum health while it gathers); deaths; The Hoardmonger's pulls and kill (encounter table, reference
270 s to the pull). Usage: run_summary.py DB RUN_ID SUFFIX"""
import json, sqlite3, sys
db, run_id, suf = sys.argv[1], int(sys.argv[2]), sys.argv[3]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
NAMES = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
party = {n + suf for n in NAMES}
tank = "Viadok" + suf
rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? order by e.t",
                   (run_id,)).fetchall()
J = lambda p: json.loads(p) if p.startswith("{") else {}
start = next((t for t, n, f, ty, p in rows if n in party and ty == "keystone" and '"running"' in p), None)
if start is None:
    sys.exit(f"party {suf}: no keystone start")
S = lambda t: (t - start) / 1000
inst = next((J(p).get("instance_id") for t, n, f, ty, p in rows if n in party and ty == "keystone" and '"running"' in p), None)
LUSTS = {2825, 32182, 80353, 390386, 264667}
print(f"== party {suf} (instance {inst}), keystone start t={start}")
print("-- lust (guide: route pull 7 Spirit of Hunger at 34.3 s, route pull 20 Avatar of Determination at 679.7 s)")
for t, n, f, ty, p in rows:
    if n not in party: continue
    d = J(p)
    if ty == "keystone_lust":
        print(f"   {S(t):7.1f} s order  {n} spell {d.get('spell')} route_pull {d.get('route_pull')} victim {d.get('victim_entry')} spawn {d.get('victim_spawn')} from_pull {d.get('from_pull_ms')} ms")
    elif f == "controller" and ty == "order" and d.get("kind") == "lust" and d.get("state") in ("refused", "landed", "expired", "missed", "cancelled"):
        print(f"   {S(t):7.1f} s order  {n} {d.get('state')} {d.get('reason')} target {d.get('target_entry')} from_pull {d.get('from_pull_ms')} ms")
    elif f == "rotation" and ty == "cast" and d.get("spell") in LUSTS:
        print(f"   {S(t):7.1f} s cast   {n} spell {d.get('spell')}")
print("-- chained gathers")
g0 = None; lowest = 100.0
for t, n, f, ty, p in rows:
    if n == tank and f == "pull" and ty == "chain":
        d = J(p); r = d.get("result")
        if r == "begin":
            g0 = t; lowest = d.get("tank_hp_pct", 100)
            print(f"   {S(t):7.1f} s chain {d.get('chain')} begin living {d.get('living')} pack {d.get('pack')}")
        elif r in ("collapse_begin", "collapsed", "collapse_bound"):
            print(f"   {S(t):7.1f} s chain {d.get('chain')} {r} fighting {d.get('fighting')} near8yd {d.get('near')} far {d.get('far_yd', 0):.0f} yd entry {d.get('far_entry')} stand {d.get('stand_ms', 0)} ms tank {d.get('tank_hp_pct', 0):.0f}%")
        elif r in ("gathered", "timeout", "tank_health"):
            print(f"   {S(t):7.1f} s chain {d.get('chain')} END {r} after {d.get('seconds', 0):.1f} s pack {d.get('pack')} alive {d.get('alive')} skipped {d.get('skipped')} tank {d.get('tank_hp_pct', 0):.0f}% min {min(lowest, d.get('tank_hp_pct', 100)):.0f}%")
            g0 = None
    if g0 is not None and n == tank and f == "damage" and ty == "taken":
        d = J(p)
        if d.get("max_hp"): lowest = min(lowest, 100.0 * d.get("hp", 0) / d["max_hp"])
deaths = [(S(t), n) for t, n, f, ty, p in rows if n in party and f == "death" and ty == "died"]
print(f"-- deaths {len(deaths)}: " + ", ".join(f"{s:.0f} {n}" for s, n in deaths[:30]))
for e in con.execute("select encounter_id,name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? order by opened_ms", (run_id, inst)):
    print(f"-- encounter {e[0]} {e[1]}: pulled {S(e[2]):.1f} s (reference The Hoardmonger 270 s), ended {S(e[3]) if e[3] else 0:.1f} s, {e[4]}, {(e[3]-e[2])/1000 if e[3] else 0:.1f} s")
