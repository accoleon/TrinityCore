#!/usr/bin/env python3
"""The Feral bots' damage per ability, pooled per wave: k/s, hits/min, mean hit, casts/min, beside retail (retail-feral.txt:
vNkXcCVTYx2p8BZD#1, Druid-Feral 1). usage: feral_abilities.py <sqlite> <wave>=<id,id,id> [...]"""
import collections, os, re, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
retail = {}
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "retail-feral.txt")):
    m = re.match(r"Druid-Feral\s+(\d+)\s+(.+?)\s{2,}([\d.]+)\s+([\d.]+)\s+([\d.]+)", line)
    if m:
        retail[int(m.group(1))] = (m.group(2).strip(), float(m.group(3)), float(m.group(4)), float(m.group(5)))
waves = [(w.split("=")[0], [int(x) for x in w.split("=")[1].split(",")]) for w in sys.argv[2:]]
names = {}
table = {}
for wave, encs in waves:
    dmg = collections.Counter(); hits = collections.Counter(); casts = collections.Counter(); dur = 0
    for enc in encs:
        o, e = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
        dur += (e - o) / 1000
        for spell, kind, amount, h in db.execute(
                "select s.spell, s.kind, s.amount, s.hits from encounter_spell s join encounter_player p on p.encounter=s.encounter"
                " and p.guid=s.guid where s.encounter=? and p.spec=103", (enc,)):
            spell = spell or 1  # the reference names melee 1
            if kind == "damage":
                dmg[spell] += amount; hits[spell] += h
            elif kind == "cast":
                casts[spell] += h
    table[wave] = (dmg, hits, casts, dur)
spells = sorted({s for d, *_ in table.values() for s in d} | set(retail), key=lambda s: -retail.get(s, ("", 0))[1])
print("spell    name                    retail k/s hits/min mean_k | " + " | ".join(f"{w}: k/s hits/min mean_k casts/min" for w, _ in waves))
for s in spells:
    r = retail.get(s, ("", 0, 0, 0))
    row = f"{s:<8} {r[0][:22]:<22} {r[1]:9.1f} {r[2]:8.1f} {r[3]:6.1f} | "
    cells = []
    for w, _ in waves:
        d, h, c, dur = table[w]
        k = d[s] / dur / 1000 
        cells.append(f"{k:7.1f} {h[s]/dur*60:7.1f} {(d[s]/h[s]/1000 if h[s] else 0):6.1f} {c[s]/dur*60:6.1f}")
    print(row + " | ".join(cells))
tot = {w: sum(table[w][0].values()) / table[w][3] / 1000 for w, _ in waves}
print("total k/s per Feral: " + "  ".join(f"{w} {v:.1f}" for w, v in tot.items()) + "  (retail 204.9)")
