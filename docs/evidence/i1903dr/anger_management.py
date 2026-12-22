#!/usr/bin/env python3
"""Colossus Smash 167105 recovery predicted from the archive's casts, with Anger Management 152278 per enemy hit and per cast.

Usage: ./anger_management.py ARCHIVE.sqlite [RUN]. Rage per cast is the base cost in SpellPower; an Execute is counted at its
minimum and a Sudden Death Execute cannot be told apart, so the prediction is a bound on the cut, not an exact cooldown."""
import bisect, collections, sqlite3, statistics, sys

COST = {845: 20, 12294: 30, 281000: 20, 163201: 20, 1464: 20, 1269383: 20, 202168: 10}
COOLDOWN = 45.0
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2]) if len(sys.argv) > 2 else 3
casts, hits = collections.defaultdict(list), collections.defaultdict(list)
for guid, t, spell in db.execute(
        "select e.guid, t, json_extract(payload,'$.spell') from event e join bot b using(guid) where run_id=? and name like 'Tret%' "
        "and feature='rotation' and type='cast_verified' order by t", (run,)):
    casts[guid].append((t / 1000, spell))
for guid, t in db.execute(
        "select e.guid, t from event e join bot b using(guid) where run_id=? and name like 'Tret%' and feature='damage' "
        "and type='done' and json_extract(payload,'$.spell')=845 order by t", (run,)):
    hits[guid].append(t / 1000)


def recovery(seq, start, per_hit, cleave_hits):
    left, last = COOLDOWN, start
    for t, spell in seq:
        if t <= start:
            continue
        left -= t - last
        last = t
        if left <= 0:
            break
        n = 1
        if per_hit and spell == 845:
            n = bisect.bisect(cleave_hits, t + 0.2) - bisect.bisect(cleave_hits, t - 1.0)
        left -= COST.get(spell, 0) / 20 * n
        if left <= 0:
            break
    return last - start if left <= 0 else None


seen, hit_model, cast_model = [], [], []
for guid, seq in casts.items():
    smashes = [t for t, s in seq if s == 167105]
    for a, b in zip(smashes, smashes[1:]):
        if b - a > 45:
            continue
        x, y = recovery(seq, a, True, hits[guid]), recovery(seq, a, False, hits[guid])
        if x and y:
            seen.append(b - a); hit_model.append(x); cast_model.append(y)
print(f"{len(seen)} Colossus Smash intervals up to 45 s, median seconds:")
print(f"  observed interval           {statistics.median(seen):.1f}")
print(f"  ready again, per enemy hit  {statistics.median(hit_model):.1f}")
print(f"  ready again, once per cast  {statistics.median(cast_model):.1f}")
early = sum(o < c - 1.5 for o, c in zip(seen, cast_model))
print(f"  recast before the once-per-cast cooldown would be ready: {early} of {len(seen)}")
