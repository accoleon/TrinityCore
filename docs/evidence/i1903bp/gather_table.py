#!/usr/bin/env python3
"""Route pull 10 (guide chain 21) per staged party, against the reference Rq8vjW6TXLaMwYPA#1 (route pull 10 tagged at 114.0 s,
the stand at 122.5 s, no melee swing on the tank in 114-122.5 s, The Hoardmonger pulled at 270 s). Times from the keystone
start. gather = chain 21 begin -> collapse_begin (else the chain's end row); legs/draws/defers/skips from the pull.chain rows;
swings = melee swings on the tank in the gather (landed, from behind); the tank's movement abilities in the gather; tank
health at the stand start; tank death after the stand start; party deaths from chain begin to 60 s after the stand; The
Hoardmonger pull (encounter row) and kill. Usage: gather_table.py DB RUN SUFFIX..."""
import json, sqlite3, sys
db, run = sys.argv[1], int(sys.argv[2])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
NAMES = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
J = lambda p: json.loads(p) if p and p.startswith("{") else {}
print("party | chain21 begin s | first draw s | gather s | packs/legs | defers, skips | secure s | swings (landed, behind) | moves | stand: fighting, tank hp | tank after stand | party deaths | Hoardmonger pull s, kill s")
for suf in sys.argv[3:]:
    party = {n + suf for n in NAMES}; tank = "Viadok" + suf
    rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name in (%s) order by e.t" % ",".join("?" * len(party)), (run, *party)).fetchall()
    start = next((t for t, n, f, ty, p in rows if ty == "keystone" and '"running"' in p), None)
    if start is None: print(suf, "| no keystone start"); continue
    S = lambda t: (t - start) / 1000
    c0 = first = stand = end = tdeath = None; fighting = hp = None; legs = ""; defers = skips = 0; sec = 0.0
    sw = [0, 0, 0]; moves = []; deaths = []; hm = kill = None
    for t, n, f, ty, p in rows:
        d = J(p)
        if n == tank and ty == "chain" and d.get("chain") == 21:
            r = d.get("result")
            if r == "begin" and c0 is None: c0 = t
            elif c0 and r == "draw" and first is None: first = t
            elif c0 and r == "defer": defers += 1
            elif c0 and r in ("skip", "no_way_fighting"): skips += 1
            elif c0 and r == "collapse_begin" and stand is None: stand = t; fighting = d.get("fighting"); hp = d.get("tank_hp_pct")
            elif c0 and r in ("gathered", "collapsed", "collapse_bound") and end is None:
                end = t
                if stand is None: stand = t; fighting = d.get("fighting"); hp = d.get("tank_hp_pct")
        if n == tank and ty == "walk_plan" and d.get("result") == "planned" and d.get("chain") == 21: legs = d.get("order", "")
        if c0 and stand is None and n == tank:
            if ty == "secure" and d.get("result") != "begin": sec += d.get("seconds", 0)
            if ty == "move_ability" and d.get("result") == "ok": moves.append(d.get("name"))
            if f == "damage" and ty == "taken" and d.get("spell") == 0:
                sw[0] += 1
                if d.get("outcome") not in ("dodge", "parry", "miss"):
                    sw[1] += 1
                    if not d.get("front", True): sw[2] += 1
        if ty == "died" and c0:
            deaths.append((S(t), n[:-1]))
            if n == tank and stand and tdeath is None and t >= stand: tdeath = t
    inst = next((J(p).get("instance_id") for t, n, f, ty, p in rows if ty == "keystone" and '"running"' in p), None)
    for e in con.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? order by opened_ms", (run, inst)):
        if "Hoardmonger" in (e[0] or "") and hm is None:
            hm = f"{S(e[1]):.0f}, {e[3]} {(e[2]-e[1])/1000:.1f}" if e[2] else f"{S(e[1]):.0f}, open"
    if c0 is None: print(f"{suf} | no chain 21 | deaths {len([1 for t,n,f,ty,p in rows if ty=='died'])}"); continue
    window = [x for x in deaths if stand is None or x[0] <= S(stand) + 60]
    print(f"{suf} | {S(c0):.0f} | {S(first):.1f} ({(first-c0)/1000:.1f})" if first else f"{suf} | {S(c0):.0f} | -", end="")
    print(f" | {(stand - c0)/1000:.1f}" if stand else " | -", end="")
    print(f" | {legs.count(',')+1 if legs else '-'} ({legs}) | {defers}, {skips} | {sec:.1f} | {sw[0]} ({sw[1]}, {sw[2]}) | {','.join(moves) or '-'}"
          f" | {fighting}, {round(hp) if hp is not None else '-'}% | {'dies %.1f s' % ((tdeath - stand)/1000) if tdeath else 'alive'} | {len(window)} {sorted(set(n for _, n in window))} | {hm}")
