#!/usr/bin/env python3
"""Whole run: interrupt_outcome rows that are not `interrupted`, split into a kick's trailing effect (the same bot had an
`interrupted` row on the same victim, or fired a kick at it, within the 1000 ms before) and the rest (wasted); and the
Group.controller.order final states over the run (missed / expired by reason).
usage: wasted.py SQLITE RUN_ID"""
import collections, json, sqlite3, sys
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
names = dict(con.execute("select guid, name from bot"))
rows = [(t, g, typ, json.loads(p)) for t, g, typ, p in con.execute(
    "select t, guid, type, payload from event where run_id=? and feature='rotation' and type in ('interrupt','interrupt_outcome') order by t, id", (run,))]
last = {}
trail = collections.Counter(); wasted = []
for t, g, typ, p in rows:
    v = p.get("victim_guid")
    if typ == "interrupt_outcome" and p.get("result") == "interrupted":
        last[(g, v)] = t
    elif typ == "interrupt" and p.get("what") == "kick":
        last.setdefault((g, v), 0)
        last[(g, v)] = max(last[(g, v)], t) if p.get("what") == "kick" else last[(g, v)]
    elif typ == "interrupt_outcome":
        if (g, v) in last and t - last[(g, v)] <= 1000:
            trail[p.get("result")] += 1
        else:
            wasted.append((t, names.get(g, g), p))
print(f"outcome rows not interrupted: {sum(trail.values()) + len(wasted)}; a kick's trailing effect (<=1000 ms after its kick or "
      f"landed interrupt, same bot and victim): {dict(trail)}; wasted: {len(wasted)}")
for t, n, p in wasted:
    print(f"  wasted {t} {n} {json.dumps(p)}")
st = collections.Counter()
final = {}
for (payload,) in con.execute("select payload from event where run_id=? and feature='controller' and type='order' order by t, id", (run,)):
    p = json.loads(payload)
    final[p["order_id"], p["bot"]] = p
    if p["state"] in ("missed", "expired", "refused"):
        st[f"{p['state']} {p.get('reason')}"] += 1
    else:
        st[p["state"]] += 1
print("orders (whole run, every state change):", dict(st))
