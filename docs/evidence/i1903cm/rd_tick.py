#!/usr/bin/env python3
"""Razor Dive 1238439 single-stack tick: the first tick of each application episode (no tick on that victim in the 1.6 s
before) per victim role, median and quartiles, and the episode length in ticks. Usage: rd_tick.py DB RUN"""
import collections, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2])
role = {}
for g, n in db.execute("SELECT guid, name FROM bot"):
    for b, r in (("Viadok", "tank"), ("Kukokarn", "healer"), ("Tretrarre", "Arms"), ("Saedragli", "Outlaw"), ("Tuflashor", "Feral")):
        if n.startswith(b):
            role[g] = r
first, length = collections.defaultdict(list), []
last = {}
for g, t, amt in db.execute("SELECT guid, t, json_extract(payload,'$.original') FROM event WHERE run_id=? AND feature='damage' AND type='taken' AND json_extract(payload,'$.spell')=1238439 ORDER BY guid, t", (run,)):
    p = last.get(g)
    if not p or t - p[0] > 1600:
        if amt > 0:
            first[role.get(g, "?")].append(amt)
        if p:
            length.append(p[1])
        last[g] = (t, 1)
    else:
        last[g] = (t, p[1] + 1)
q = lambda l, f: sorted(l)[int(len(l) * f)] / 1000 if l else 0
for r, l in sorted(first.items()):
    print(f"{r}: {len(l)} episodes, first tick median {q(l, 0.5):.0f}k (quartiles {q(l, 0.25):.0f}-{q(l, 0.75):.0f}k)")
print(f"episode length median {sorted(length)[len(length) // 2] if length else 0} ticks")
