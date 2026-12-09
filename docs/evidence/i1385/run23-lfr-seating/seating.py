#!/usr/bin/env python3
"""Seating table: each staged bot's stage-file spec against the spec and role it joined the raid finder with
(`Group.finder.queue result=queued`, spec read at the join) and the finder group it ended in.
Usage: seating.py EVENTS.sqlite SUFFIX_RE STAGE..."""
import re, sqlite3, sys
from collections import Counter
db, suffix, stages = sys.argv[1], sys.argv[2], sys.argv[3:]
staged = {}
for f in stages:
    for l in open(f):
        if l.startswith("bot "):
            p = l.split(); staged[p[1]] = p[-1]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
q = """select b.name, json_extract(e.payload,'$.role'), json_extract(e.payload,'$.spec_name'), json_extract(e.payload,'$.in_spec'),
       datetime(e.t/1000,'unixepoch') from event e join bot b on b.guid=e.guid where e.subsystem='Group' and e.feature='finder'
       and e.type='queue' and json_extract(e.payload,'$.result')='queued' order by e.id"""
groups = {}
for n, g in con.execute("""select b.name, json_extract(e.payload,'$.group') from event e join bot b on b.guid=e.guid
        where e.subsystem='Group' and e.feature='finder' and json_extract(e.payload,'$.group')!='' order by e.id"""):
    groups.setdefault(n, [])
    if not groups[n] or groups[n][-1] != g: groups[n].append(g)
print(f"{'bot':12} {'staged':14} {'joined_spec':14} {'role':7} {'in_spec':7} {'joined_utc':20} groups")
mis = 0; comp = Counter(); n_rows = 0
for n, role, spec, ins, t in con.execute(q):
    if not re.search(suffix, n) or n not in staged: continue
    n_rows += 1
    ok = staged[n].lower() == (spec or "").replace(" ", "").lower() and ins == 1
    mis += not ok
    g = groups.get(n, ["-"])
    comp[(g[-1], role)] += 1
    print(f"{n:12} {staged[n]:14} {spec or '-':14} {role:7} {ins!s:7} {t:20} {','.join(x.replace('Party-0-0000000000','P') for x in g)}{'' if ok else '  <-- MISMATCH'}")
print(f"\njoins {n_rows}; joined outside the staged spec: {mis}")
for k in sorted(comp): print(f"  {k[0]} {k[1]}: {comp[k]}")
