# Run 20 raw windows (Nek'zali the Soulcoiler, DungeonEncounter 3470)

Raw files live outside the tree, under
`stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run20-nekzali-mechanics/`:

| file | md5 | what |
|---|---|---|
| attempt1-Server.log | c17711a2aaf93ee492c02e4794790d5f | slice Server.log of attempt 1 (encounter 1, wipe 436.5 s; encounter 2 interrupted by the rebuild) |
| attempt1-Bots.log | 089763081920d64a86ef1d9990863f7f | Bots.log of the same window |
| attempt2-Server.log | b2264f2fdf897f75af28f3ccf32c7c3c | slice Server.log of attempt 2 (encounter 3, wipe 385.6 s) |
| attempt3-Server.log | 032efeaa1d83fc8fe2bf1dbcdbcf340c | slice Server.log of attempt 3 (encounter 6, wipe 267.7 s, Uncoiled Rage in Stage One) |
| wcl-nekzali.txt | 4fa93dae1da0d74de5f1a27834d34183 | `wcl_nekzali.py`: 3 raid finder kills, enemy casts, auras, energy, positions, damage by ability |
| wcl-nekzali-all.txt | 09e8de8413db7e9343da7ab142c0c64f | `wcl_nekzali_all.py`: 11 raid finder kills, energy changes, Amani rises, Rite hits, well hits, Corpse Blight |
| wcl-nekzali-waves.txt | 9818f2ae1468b3b837b919b89f5fa9b3 | `wcl_nekzali_waves.py`: Ritual, Echo deaths, Stage Two, Amani rises relative to them |
| wcl-nekzali-points.txt | 25fa96b5270b8c4ee05a56b2ead57191 | `wcl_nekzali_points.py`: Amani rise points, Echo points, well-hit radius |
| wcl-raw/ | (154 MB, the API cache) | every Warcraft Logs response, keyed by sha256 of query and variables |

Curated copies in this set: `attempt*-nekzali-lines.txt` (the `[3470 t=` lines without the per-hit spam),
`attempt*-encounter-*.txt/.json` (telemetry encounter reports), `wcl-nekzali-energy-waves.txt`,
`wcl-nekzali-waves.txt`, `wcl-nekzali-points.txt`.
