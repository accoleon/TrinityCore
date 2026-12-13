#!/usr/bin/env python3
"""Enhancement bot's per-spell damage/hits and rotation casts in one encounter, beside retail YrXcwT3CxzbGtPQg#1 (156.1 s)."""
import sqlite3, sys, json, collections
db, enc, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
o, e = c.execute("SELECT opened_ms, ended_ms FROM encounter WHERE id=?", (enc,)).fetchone()
g = c.execute("SELECT guid FROM bot WHERE name=?", (name,)).fetchone()[0]
dur = (e - o) / 1000
# retail per-ability damage and hits of the Enhancement player (wcl-ref events --json, source Shaman-Enhancement#5 or its totems)
retail = {60103: (3185900, 39, "Lava Lash"), 195592: (1869979, 64, "Crash Lightning (discharge)"), 187874: (560361, 19, "Crash Lightning"),
          333977: (2021973, 42, "Fire Nova"), 458267: (1832535, 28, "Surging Bolt (Surging Totem)"), 25504: (667628, 218, "Windfury Attack"),
          32175: (495324, 30, "Stormstrike MH"), 32176: (246121, 29, "Stormstrike OH"), 197214: (297296, 5, "Sundering"),
          1218113: (288784, 5, "Primordial Fire"), 1218116: (275911, 5, "Primordial Frost"), 1218118: (391471, 5, "Primordial Lightning"),
          188196: (2046655, 31, "Lightning Bolt"), 10444: (808998, 586, "Flametongue Attack"), 469270: (756142, 33, "Doom Winds"),
          0: (1135851, 244, "Melee"), 188389: (751854, 167, "Flame Shock"), 467283: (1111209, 35, "Sundering (Surging Totem)"),
          455622: (1693220, 47, "Tremor (Surging Totem)"), 3606: (798174, 61, "Searing Bolt (Searing Totem)"),
          458147: (1125975, 57, "Searing Volley (Searing Totem)")}
amt = collections.Counter(); hits = collections.Counter()
for (spell, a, h) in c.execute("SELECT spell, SUM(amount), SUM(hits) FROM encounter_spell WHERE encounter=? AND guid=? AND kind='damage' GROUP BY spell", (enc, g)):
    amt[spell] += a; hits[spell] += h
casts = collections.Counter()
for (p,) in c.execute("SELECT payload FROM event WHERE guid=? AND subsystem='Combat' AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND t BETWEEN ? AND ?", (g, o, e)):
    casts[json.loads(p).get("spell")] += 1
tot = sum(amt.values())
print(f"encounter {enc} window {o}-{e} ({dur:.1f} s), {name} guid {g}: {tot} damage, {tot/dur/1000:.1f} k/s (retail 164.7 k/s over 156.1 s)")
print(f"{'spell':>8} {'name':30} {'ours M':>7} {'/min':>6} {'hits/min':>8} | {'retail M':>8} {'/min':>6} {'hits/min':>8}")
keys = sorted(set(amt) | set(retail), key=lambda k: -max(amt.get(k, 0) / dur, retail.get(k, (0, 0))[0] / 156.1))
for k in keys:
    r = retail.get(k, (0, 0, ""))
    nm = r[2] if len(r) > 2 and r[2] else ""
    print(f"{k:>8} {nm[:30]:30} {amt.get(k,0)/1e6:7.2f} {amt.get(k,0)/dur*60/1e6:6.2f} {hits.get(k,0)/dur*60:8.1f} | {r[0]/1e6:8.2f} {r[0]/156.1*60/1e6:6.2f} {r[1]/156.1*60:8.1f}")
print("rotation casts per minute (ours):", " ".join(f"{k}:{v/dur*60:.1f}" for k, v in casts.most_common(12)))
