#!/usr/bin/env python3
"""Razor Dive 1238439 (the bleed of Keen-Eyed Striker's Razor Dive 1238440) damage on the party over WINDOW_S seconds from
each party's first stand (the tank's `pull chain` row with result `stand`): per party the damage before absorbs per
second, the bleed ticks and the distinct strikers whose bleed ticked.

Usage: razor_stand.py DB RUN WINDOW_S SUFFIX [SUFFIX ...]   (reference Rq8vjW6TXLaMwYPA#1: about 270k/s at the first stand)
"""
import json, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run, win = int(sys.argv[2]), float(sys.argv[3])
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g:
            return g
rates = []
print("party | Razor Dive damage /s | bleed ticks | strikers diving")
for suf in sys.argv[4:]:
    party = [g for g in (member(b, suf) for b in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")) if g]
    if not party:
        continue
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, party[0])).fetchone()
    if not st:
        print(f"{suf} | no stand"); continue
    q = ",".join("?" * len(party)); dmg = hits = 0; strikers = set()
    for (p,) in db.execute(f"SELECT payload FROM event WHERE run_id=? AND guid IN ({q}) AND t BETWEEN ? AND ? AND feature='damage' AND type='taken' AND payload LIKE '%1238439%'", (run, *party, st[0], st[0] + int(win * 1000))):
        d = json.loads(p)
        if d.get("spell") != 1238439:
            continue
        dmg += d.get("original") or d.get("amount") or 0
        hits += 1; strikers.add(d.get("source_guid"))
    rates.append(dmg / win)
    print(f"{suf} | {dmg / win / 1000:.0f}k | {hits} | {len(strikers)}")
if rates:
    print(f"median {statistics.median(rates) / 1000:.0f}k/s, worst {min(rates) / 1000:.0f}k/s over {len(rates)} parties")
