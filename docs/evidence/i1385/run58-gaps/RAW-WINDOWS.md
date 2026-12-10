# Raw windows (outside the tree)

Archive: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run58-gaps/`

| file | md5 | what |
|---|---|---|
| ele-events.json | 34c3a32a430b527627f0ac31243960ba | Warcraft Logs Casts, DamageDone and Buffs events of the top 3 Nek'zali raid finder Elemental shamans (`scripts/ebevents.py 3`) |
| ww-events.json | 7656fa849e58476bc94e22ab875cf933 | Warcraft Logs Casts and Buffs events of the top 3 Nek'zali raid finder Windwalkers (`scripts/wwevents.py 3`) |

The dummy windows and the three pulls read the slice's `logs/worldserver/bots-events.sqlite` (slice `i1385-r58`, held):
dummy before 1796884947536 (Elemental, Windwalker) and 1796885519572 (Fury), binary 4390364fd8; after 1796886440555 (binary
8a5d16d2ad) and 1796886752210 (Fury, binary 096abad10d); pulls are encounters 1-3 of the same file (binary 096abad10d).
