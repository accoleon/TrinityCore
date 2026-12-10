# Raw windows (outside the tree)

Archive: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run57-dmg-gaps/`

| file | md5 | what |
|---|---|---|
| wcl72.json | f7a133b3a7ab7e9a7e373bf69c2bae6f | Warcraft Logs Fury per-ability table, 6 players per hero tree (`run55-overtuned/scripts/wclhits.py`) |
| wcl262.json | 39681505f7f60a73f8c3166638d79586 | the same for Elemental |
| wcl269.json | 3194c604b75024fbee8171684a0ecb00 | the same for Windwalker |
| Aksakal.json | 6630d2f382d48d90265e2dc9f7554fea | Warcraft Logs Resources table (rage, abilityID 101) of one Slayer Fury player (`scripts/rage.py`) |
| Billy.json | 47279a26ac169465c8f786339b5758be | the same, a second Slayer Fury player |

The dummy windows read the slice's `logs/worldserver/bots-events.sqlite` (`run55-overtuned/scripts/dummy_mix.py`): before
1796882074775 (binary c194646875), after 1796883136188 (binary 56b766bc47), 180 s from each bot's first dummy hit.
