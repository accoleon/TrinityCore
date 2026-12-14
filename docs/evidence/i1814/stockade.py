#!/usr/bin/env python3
"""Per Stormwind Stockade party (one bot-name suffix each): the run's pull order (picker, head name, pack size), its
encounter kills and the run's end. Usage: stockade.py <bots-events.sqlite> <set>=<suffix,...> ... (bots Stk*<suffix>)"""
import json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for arg in sys.argv[2:]:
    name, sufs = arg.split("=")
    print(f"== {name}")
    for s in sufs.split(","):
        ns = [f"Stk{r}{s}" for r in ("tank", "heal", "mage", "rogue", "hunt")]
        q = ",".join("?" * len(ns))
        guids = [g for (g,) in db.execute(f"select guid from bot where lower(name) in ({q})", [n.lower() for n in ns])]
        gq = ",".join("?" * len(guids))
        rows = db.execute(f"select t, type, payload from event where guid in ({gq}) and subsystem='Group' and "
                          f"((feature='pull' and type='pull') or (feature='run' and type in ('enter','end'))) order by t", guids).fetchall()
        start = None
        order, end, pickers = [], None, {}
        for t, ty, p in rows:
            p = json.loads(p)
            if ty == "enter" and p.get("what") == "entrance" and start is None:
                start = t
            if ty == "pull" and p.get("result") == "pulling":
                order.append(f"{p.get('picker')}:{p.get('name')}({p.get('pack')})")
                pickers[p.get("picker")] = pickers.get(p.get("picker"), 0) + 1
            if ty == "end":
                end = (t, p)
        encs = db.execute(f"select name, result, opened_ms, ended_ms from encounter where id in (select encounter from encounter_player "
                          f"where lower(name) in ({q})) order by opened_ms", [n.lower() for n in ns]).fetchall()
        dur = f"{(end[0] - start) / 1000:.0f} s" if end and start else "-"
        print(f"party {s}: run {dur}, end {(end[1].get('ended_by'), 'deaths', end[1].get('deaths'), 'wipes', end[1].get('wipes'), 'killed', end[1].get('killed')) if end else 'none'}, pulls {len(order)} {pickers}")
        print("   bosses: " + ", ".join(f"{n} {r}" for n, r, o, e in encs))
        print("   order: " + " > ".join(order))
