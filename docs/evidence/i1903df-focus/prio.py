#!/usr/bin/env python3
"""The priority enemy, the stand's ranking, the dealers' focus orders and the burst's window of each party: prio.py ARCHIVE LO HI [SUFFIX,..] (s round the Spirit's first hit)."""
import json
import sqlite3
import sys

db, lo, hi = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
only = sys.argv[4].split(",") if len(sys.argv) > 4 else None
con = sqlite3.connect(f"file:{db}?mode=ro&immutable=1", uri=True)
SPEC = {71: "Arms", 261: "Sub", 260: "Outlaw", 251: "Frost", 103: "Feral", 577: "Havoc", 70: "Ret", 262: "Ele", 104: "Guard", 268: "Brew", 250: "Blood", 264: "Rsham", 65: "Hpal"}
for run, inst, start, kid in con.execute("select run_id, instance_id, started_ms, id from keystone_run").fetchall():
    who = dict(con.execute("select guid, spec from keystone_member where keystone_run=?", (kid,)))
    name = con.execute("select name from keystone_member where keystone_run=?", (kid,)).fetchone()[0]
    if only and not any(name.lower().endswith(s) for s in only):
        continue
    zero = con.execute("select min(t) from damage_done d join unit u on u.id=d.target where d.run_id=? and d.instance_id=? and u.entry=245855 and t>=?", (run, inst, start)).fetchone()[0]
    if not zero:
        continue
    print(f"## party ..{name[-2:]}: Spirit first hit at {(zero - start) / 1000:.1f} s of the key")
    q = "select t, guid, type, payload from event_row where run_id=? and t between ? and ? and type in ('priority_enemy','burst_window','stand_focus','order','chain') order by t"
    for t, g, ty, p in con.execute(q, (run, zero + int(lo * 1000), zero + int(hi * 1000))):
        d = json.loads(p)
        if g not in who and d.get("instance_id") != inst:
            continue
        line = None
        if ty == "order" and d.get("kind") == "target" and d.get("state") in ("issued", "landed", "missed", "refused"):
            line = f"{SPEC.get(who.get(g))} {d['state']} {d.get('role')} {d.get('target')}.{d.get('target_guid')} {d.get('reason') or ''} dmg={d.get('damage')}"
        elif ty == "priority_enemy":
            line = f"PRIORITY {d.get('entry')}.{d.get('guid')} hp={d.get('health_pct'):.0f} stack={d.get('stack')}"
        elif ty == "stand_focus":
            line = "ranking " + " ".join(f"{k}={d.get(k)}" for k in ("at_stand", "summoners", "kill_first_near", "kill_first_away"))
        elif ty == "burst_window":
            line = f"WINDOW {d.get('result')} {d.get('window')}"
        elif ty == "chain" and d.get("result") in ("stand", "gathered", "stand_moved", "collapsed"):
            line = f"CHAIN {d.get('result')} near={d.get('near')} pack={d.get('pack')}"
        if line:
            print(f"  {(t - zero) / 1000:+6.1f} {line}")
