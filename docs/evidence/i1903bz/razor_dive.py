#!/usr/bin/env python3
"""Keen-Eyed Striker 241816/245752 Razor Dive 1238440 on the party, per striker (party and creature guid: creature guids repeat across instances): its life in the fight
(the first damage between it and the party to its death, or its last such event), the Razor Dive hits on members (the
1238439 'spell' rows, one per cast that reached a member, dodges included), casts per minute of life and the Razor Dive
damage (before absorbs, hit and bleed) per second of life.

Usage: razor_dive.py DB RUN [RUN ...]   (reference Rq8vjW6TXLaMwYPA#1: one cast per 20.6-23.9 s per striker)
"""
import collections, json, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
runs = [int(r) for r in sys.argv[2:]]
q = ",".join(str(r) for r in runs)
names = {g: n for g, n in db.execute("SELECT guid, name FROM bot")}
ROSTER = ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")
def party(bot):
    n = names.get(bot, "")
    for r in ROSTER:
        if n.startswith(r):
            return n[len(r):]
    return n
first, last, died = {}, {}, {}
hits = collections.defaultdict(set); dmg = collections.Counter()
def seen(g, t):
    first[g] = min(first.get(g, t), t); last[g] = max(last.get(g, t), t)
for t, bot, ty, p in db.execute(f"SELECT t, guid, type, payload FROM event WHERE run_id IN ({q}) AND feature='damage' AND type IN ('taken','done') AND payload LIKE '%Keen-Eyed Striker%'"):
    d = json.loads(p)
    if ty == "taken":
        if d.get("source_entry") not in (241816, 245752):
            continue
        g = (party(bot), d["source_guid"]); seen(g, t)
        if d.get("spell") == 1238439:
            dmg[g] += d.get("original") or 0
            if d.get("kind") == "spell":
                hits[g].add(t)
    else:
        if d.get("target_entry") not in (241816, 245752):
            continue
        g = (party(bot), d["target_guid"]); seen(g, t)
        if d.get("killed"):
            died[g] = t
lives, per_min, ivs = [], [], []
total_hits = total_dmg = total_life = 0
for g in first:
    life = max(1.0, ((died.get(g) or last[g]) - first[g]) / 1000)
    h = sorted(hits[g]); ivs += [(y - x) / 1000 for x, y in zip(h, h[1:])]
    lives.append(life); per_min.append(60 * len(h) / life)
    total_hits += len(h); total_dmg += dmg[g]; total_life += life
print(f"runs {q} | strikers {len(first)} (died {len(died)}) | life median {statistics.median(lives):.0f} s | Razor Dive hits {total_hits}"
      f" | casts per minute of life {60 * total_hits / max(1, total_life):.2f} (median per striker {statistics.median(per_min):.2f})"
      f" | interval median {statistics.median(ivs) if ivs else 0:.1f} s (n {len(ivs)}) | damage per striker-second {total_dmg / max(1, total_life) / 1000:.0f}k")
