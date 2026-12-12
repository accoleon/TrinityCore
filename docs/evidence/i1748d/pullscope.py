#!/usr/bin/env python3
"""Pull scope, every interruptible spell, filtered to the pull's own party (parallel parties share the clock):
cast bars begun (Combat.timeline.entry added cast_bar interruptible, payload party = the pull's group counter),
interrupted / kicks by the pull's five players, and the order rows of those players by state.
usage: pullscope.py SQLITE RUN_ID"""
import collections, json, sqlite3, sys

con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
tot = collections.Counter(); spells = collections.defaultdict(collections.Counter)
for eid, inst, opened, ended in con.execute("select id, instance_id, opened_ms, ended_ms from encounter where encounter_id=3208 and run_id=? order by id", (run,)).fetchall():
    players = [r[0] for r in con.execute("select guid from encounter_player where encounter=?", (eid,))]
    enter = con.execute("select payload from event where run_id=? and type='enter' and feature='run' and json_extract(payload,'$.instance_id')=? limit 1", (run, inst)).fetchone()
    party = int(json.loads(enter[0])["group"].rsplit("-", 1)[1], 16)
    for (spell,) in con.execute("select json_extract(payload,'$.spell') from event where run_id=? and t between ? and ? and type='entry' and json_extract(payload,'$.state')='added' "
                                "and json_extract(payload,'$.source')='cast_bar' and json_extract(payload,'$.interruptible') and json_extract(payload,'$.party')=?", (run, opened, ended, party)):
        spells[spell]["begun"] += 1
    ph = ",".join("?" * len(players))
    states = collections.Counter()
    for typ, payload in con.execute(f"select type, payload from event where run_id=? and t between ? and ? and guid in ({ph}) and type in ('interrupt','interrupt_outcome','order')", (run, opened, ended + 1000, *players)):
        p = json.loads(payload)
        if typ == "interrupt" and p.get("what") == "kick":
            spells[p.get("spell")]["kicks"] += 1
        elif typ == "interrupt_outcome" and p.get("result") == "interrupted":
            spells[p.get("spell")]["interrupted"] += 1
        elif typ == "order":
            states[f"{p['state']} {p['reason']}".strip()] += 1
            tot[f"{p['state']} {p['reason']}".strip()] += 1
    print(f"enc {eid} party {party} orders {dict(states)}")
print("spell    begun interrupted kicks")
s = collections.Counter()
for spell, c in sorted(spells.items(), key=lambda kv: -kv[1]["begun"]):
    print(f"{spell:<8} {c['begun']:>5} {c['interrupted']:>11} {c['kicks']:>5}")
    s.update(c)
print(f"all      {s['begun']:>5} {s['interrupted']:>11} {s['kicks']:>5}  fraction {s['interrupted'] / s['begun'] if s['begun'] else 0:.2f}")
print("orders in pulls:", dict(tot))
