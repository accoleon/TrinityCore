#!/usr/bin/env python3
"""Keen-Eyed Striker 241816/245752 Razor Dive 1238440 on the party, per striker: its fight span (first to last damage it
dealt the party, melee included), Razor Dive hits (the 1238439 'spell' rows: one per cast that reached a member), the
interval between them and the Razor Dive damage (before absorbs, hit and bleed) per second of the span.

Usage: razor_dive.py DB RUN   (reference Rq8vjW6TXLaMwYPA#1: one cast per 20.6-23.9 s per striker)
"""
import collections, json, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
span = collections.defaultdict(lambda: [None, None]); hits = collections.defaultdict(list); dmg = collections.Counter()
for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND feature='damage' AND type='taken' AND payload LIKE '%Keen-Eyed Striker%'", (run,)):
    d = json.loads(p)
    if d.get("source_entry") not in (241816, 245752):
        continue
    g = d["source_guid"]
    s = span[g]; s[0] = t if s[0] is None else min(s[0], t); s[1] = t if s[1] is None else max(s[1], t)
    if d.get("spell") == 1238439:
        dmg[g] += d.get("original") or 0
        if d.get("kind") == "spell":
            hits[g].append(t)
intervals, total_s, total_hits, total_dmg = [], 0.0, 0, 0
for g, (a, b) in sorted(span.items(), key=lambda x: x[1][0]):
    sec = max(1.0, (b - a) / 1000)
    h = sorted(set(hits[g]))
    iv = [(y - x) / 1000 for x, y in zip(h, h[1:])]
    intervals += iv; total_s += sec; total_hits += len(h); total_dmg += dmg[g]
print(f"strikers {len(span)} | fight seconds {total_s:.0f} | Razor Dive hits {total_hits} | per minute per striker {60 * total_hits / max(1, total_s):.2f}"
      f" | interval median {statistics.median(intervals) if intervals else 0:.1f} s (n {len(intervals)}) | damage per striker-second {total_dmg / max(1, total_s) / 1000:.0f}k")
