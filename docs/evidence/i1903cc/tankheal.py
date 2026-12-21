#!/usr/bin/env python3
"""The first gather (chain 12) of each +24 party, from its `begin` row for WINDOW seconds: the Brewmaster's damage taken, the
healing it receives by caster spec and the top healing spells, the creature damage on it by source and spell, the healer's median distance to it (the healer's own event
rows with a position) and the share of that time the healer stands over 40 yd from it.

Usage: tankheal.py DB RUN [WINDOW]   (WINDOW default 20 s)"""
import json, sqlite3, statistics, sys
from collections import defaultdict

db, run, win = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]) if len(sys.argv) > 3 else 20.0
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
q = con.execute
SPEC = {10: "Brewmaster", 7: "Restoration", 1: "Arms", 11: "Feral", 4: "Outlaw"}
rows = []
src, hits = defaultdict(int), defaultdict(int)
for tank, name, t0 in q("""select e.guid, b.name, min(e.t) from event e join bot b on b.guid=e.guid where e.run_id=? and e.feature='chain'
        and e.type='chain' or (e.run_id=? and e.feature='pull' and e.type='chain' and json_extract(e.payload,'$.chain')=12
        and json_extract(e.payload,'$.result')='begin' and b.class=10) group by e.guid""", (run, run)):
    if not name.startswith("Viadok"):
        continue
    sfx = name[len("Viadok"):]
    members = {g: (n, SPEC.get(c, "?")) for g, n, c in q("select guid,name,class from bot where name in (?,?,?,?,?)",
        tuple(b + sfx for b in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarrei", "Saedraglia")))}
    t1 = t0 + win * 1000
    taken = 0
    for (p,) in q("""select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ?""",
            (run, tank, t0, t1)):
        d = json.loads(p)
        taken += d.get("damage", 0)
        if d.get("source_entry"):
            src[(d.get("source"), d.get("spell") or "melee")] += d.get("damage", 0)
            hits[(d.get("source"), d.get("spell") or "melee")] += 1 if d.get("damage", 0) > 0 else 0
    by_spec, by_spell = defaultdict(int), defaultdict(int)
    for g, (n, spec) in members.items():
        for (p,) in q("""select payload from event where run_id=? and guid=? and feature='heal' and type='done' and t between ? and ?
                and json_extract(payload,'$.target')=?""", (run, g, t0, t1, name)):
            d = json.loads(p)
            by_spec[spec] += d.get("effective", 0) + d.get("absorbed", 0)
            by_spell[(spec, d.get("spell"))] += d.get("effective", 0) + d.get("absorbed", 0)
    healer = next((g for g, (n, s) in members.items() if s == "Restoration"), None)
    tpos = [(t, x, y) for t, x, y in q("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t",
        (run, tank, t0, t1))]
    hpos = [(t, x, y) for t, x, y in q("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t",
        (run, healer, t0, t1))] if healer else []
    dist = []
    for t, x, y in hpos:
        near = min(tpos, key=lambda r: abs(r[0] - t), default=None)
        if near and abs(near[0] - t) < 1500:
            dist.append(((x - near[1]) ** 2 + (y - near[2]) ** 2) ** 0.5)
    rows.append((sfx, taken, dict(by_spec), sorted(by_spell.items(), key=lambda kv: -kv[1])[:4], dist))
print(f"run {run}: first gather, {win:.0f} s from its begin")
for sfx, taken, spec, top, dist in sorted(rows):
    md = statistics.median(dist) if dist else float('nan')
    far = sum(1 for d in dist if d > 40) / len(dist) if dist else float('nan')
    print(f"  {sfx}: taken {taken/1e6:.2f}M, healed {sum(spec.values())/1e6:.2f}M "
          f"({', '.join(f'{k} {v/1e6:.2f}M' for k, v in sorted(spec.items(), key=lambda kv: -kv[1]))}); healer-tank median {md:.0f} yd, "
          f">40 yd {far:.0%}; top {', '.join(f'{s}:{sp} {v/1e3:.0f}k' for (s, sp), v in top)}")
if rows:
    print(f"  median: taken {statistics.median(r[1] for r in rows)/1e6:.2f}M, healed {statistics.median(sum(r[2].values()) for r in rows)/1e6:.2f}M, "
          f"healer {statistics.median(sum(r[2].get('Restoration', 0) for _ in [0]) for r in rows)/1e6:.2f}M, "
          f"self {statistics.median(r[2].get('Brewmaster', 0) for r in rows)/1e6:.2f}M, "
          f"healer-tank distance median {statistics.median(statistics.median(r[4]) for r in rows if r[4]):.0f} yd")
if rows:
    print(f"  creature damage on the tank per party (mean over {len(rows)}):")
    for k, v in sorted(src.items(), key=lambda kv: -kv[1])[:10]:
        print(f"    {k[0]} {k[1]}: {v/len(rows)/1e3:.0f}k, {hits[k]/len(rows):.1f} hits")
