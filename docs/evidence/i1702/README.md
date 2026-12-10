# Bot encounter policies for Entombed Sentinels, The Lost Explorers, Vashnik the Malignant and Sszorak

Slice `i1702`. Raid finder wings come from the instance script: 3317 is Entombed Sentinels then Vashnik, 3318 is
The Lost Explorers then Sszorak.

## Files

| file | what it is |
|---|---|
| `the-venomous-abyss.guide` | the guide with the four new encounter blocks (copy of `dungeon_guides/the-venomous-abyss.guide`) |
| `dungeon-guide-encounters-i1702.patch` | the guide, the compiler's `arena` word, its README grammar and tests, as a diff against root main |
| `dump-before.txt`, `dump-after.txt`, `dump-compare.txt` | `.bots encounter dump` before and after; the four existing policies are unchanged |
| `wing-pa.stage` ... `wing-pg.stage`, `release-*.stage` | the Hero-track rosters, one fresh suffix per pull, and the releases of the previous rosters |
| `pull-3445.txt`, `pull-3497-pre-fix.txt`, `explorers-pb-damage-by-target.txt` | first pulls, before the RP-copy faction fix and the arena rule |
| `pull-*-fresh.txt/json` | fresh pc/pd pulls with 10 yd walk-outs |
| `pull-*-walkout16.txt/json` | fresh pe/pf pulls with 16 yd walk-outs |
| `vashnik-route-fall-pc.txt` | the pc party falling to z 0 on the route from Entombed Sentinels to Vashnik |
| `vashnik-route-liquid-loop-pe-pg.txt` | the pe and pg leaders stopped at the Deadly Venom liquid (1294, spell 1315732) at (673, -405) on the same route |
| `pull-3445-pg.txt/json` | the fresh pg pull of Entombed Sentinels, wing 3317 alone |
| `acceptance.check` | the load line, the migration rows, the RP-copy factions, no evade |
| `RAW-WINDOWS.md` | the archived raw logs with md5 |

## Kill times (Warcraft Logs raid finder kill median in brackets)

| boss | pull | time | deaths |
|---|---|---|---|
| Entombed Sentinels 3445 (217.2 s) | pc, 10 yd | 201.0 s | 0 |
| Entombed Sentinels 3445 | pe, 16 yd | 238.7 s | 0 |
| Entombed Sentinels 3445 | pg, 16 yd | 206.3 s | 0 |
| The Lost Explorers 3497 (153.8 s) | pd | 620.1 s | 0 |
| The Lost Explorers 3497 | pf | 630.5 s | 0 |
| Sszorak 3420 (259.0 s) | pd, 10 yd | 271.2 s | 0 |
| Sszorak 3420 | pf, 16 yd | 277.5 s | 0 |
| Vashnik the Malignant 3455 (176.8 s) | pc, pe, pg | not reached: route defects | - |

The Lost Explorers' long kill follows from their raid finder health (429,342,300 each, the same as Sszorak alone).
