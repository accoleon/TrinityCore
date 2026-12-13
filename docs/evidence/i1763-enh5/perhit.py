#!/usr/bin/env python3
"""Damage per hit of the Enhancement bot's main spells in one encounter against the retail player of YrXcwT3CxzbGtPQg#1."""
import sqlite3, sys
db, enc, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
retail = {60103: (3185900, 39), 188196: (2046655, 31), 333977: (2021973, 42), 195592: (1869979, 64), 458267: (1832535, 28),
          455622: (1693220, 47), 0: (1135851, 244), 3606: (798174, 61), 467283: (1111209, 35), 10444: (808998, 586),
          25504: (667628, 218), 469270: (756142, 33), 32175: (495324, 30), 188389: (751854, 167), 458147: (1125975, 57)}
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
g = c.execute("SELECT guid FROM bot WHERE name=?", (name,)).fetchone()[0]
print(f"encounter {enc} {name}: damage per hit, ours / retail")
for spell, (ra, rh) in retail.items():
    a, h, cr = c.execute("SELECT COALESCE(SUM(amount),0), COALESCE(SUM(hits),0), COALESCE(SUM(crits),0) FROM encounter_spell WHERE encounter=? AND guid=? AND spell=? AND kind='damage'", (enc, g, spell)).fetchone()
    if h:
        print(f"{spell:>8} ours {a/h:9.0f} (crit {100*cr/h:4.1f}%)  retail {ra/rh:9.0f}  ratio {a/h/(ra/rh):5.2f}")
