#!/usr/bin/env python3
"""Maelstrom Weapon 344179 gains per minute by source and spends per minute by spender, one bot in one encounter.

Gains are the aura's applications plus refreshes (each stack gained refreshes it, at 10 stacks too), by the
`sources` column of encounter_aura; spends are the applications after the first (each full spend removes the aura)
and the spenders' casts: Lightning Bolt 188196 rotation casts, Lightning Bolt hits beyond them (Thorim's
Invocation), Primordial Storm 1218090."""
import sqlite3, sys, json, collections
db, enc, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
o, e = c.execute("SELECT opened_ms, ended_ms FROM encounter WHERE id=?", (enc,)).fetchone()
g = c.execute("SELECT guid FROM bot WHERE name=?", (name,)).fetchone()[0]
mins = (e - o) / 60000
apps, refr, src = c.execute("SELECT applications, refreshes, sources FROM encounter_aura WHERE encounter=? AND guid=? AND spell=344179", (enc, g)).fetchone()
gains = collections.Counter()
for part in src.split(";"):
    k, v = part.rsplit("=", 1)
    gains[k] += int(v)
casts = collections.Counter()
for (p,) in c.execute("SELECT payload FROM event WHERE guid=? AND subsystem='Combat' AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND t BETWEEN ? AND ?", (g, o, e)):
    casts[json.loads(p).get("spell")] += 1
lbhits = c.execute("SELECT COALESCE(SUM(hits),0) FROM encounter_spell WHERE encounter=? AND guid=? AND spell=188196 AND kind='damage'", (enc, g)).fetchone()[0]
print(f"encounter {enc} {name}: {mins*60:.1f} s; gains (applications+refreshes) {apps+refr} = {(apps+refr)/mins:.1f}/min; aura removals (full spends) {apps} = {apps/mins:.1f}/min")
names = {"none": "no spell (periodic / script)", "proc:187880/25504": "Windfury Attack", "proc:187880/swing": "melee swing",
         "spell:470057": "Voltaic Blaze", "spell:197214": "Sundering (Surging Elements)", "spell:17364": "Stormstrike (Elemental Assault)",
         "spell:60103": "Lava Lash (Elemental Assault)", "proc:187880/195592": "Crash Lightning discharge", "proc:187880/17364": "Stormstrike",
         "proc:187880/187874": "Crash Lightning", "proc:187880/60103": "Lava Lash", "proc:187880/32175": "Stormstrike MH",
         "proc:187880/32176": "Stormstrike OH", "proc:187880/467283": "Sundering (Surging Totem)"}
for k, v in gains.most_common():
    print(f"  gain {v/mins:6.1f}/min  {k:24} {names.get(k, '')}")
print(f"  spend Lightning Bolt rotation casts {casts[188196]/mins:.1f}/min, Lightning Bolt hits {lbhits/mins:.1f}/min, Primordial Storm {casts[1218090]/mins:.1f}/min")
