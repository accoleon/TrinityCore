# Raw windows (not in the tree)

Archive root: `stacks/evidence-archive-2026-12-17/docs/evidence/i1777j/` (the main checkout). References:
`stacks/evidence-archive-2026-12-17/docs/evidence/i1777h/refs/*.json` (i1777h's schema 4 exports).

| window | file | md5 |
|---|---|---|
| before wave (a9978e750b, encounters 1-5) | `before/bots-events.sqlite` | 4e75fa34e1a7c9d2a9fa03009f0255f7 |
| before wave | `before/Server.log` | e5a804b8d49d7e64df389036b3f674a3 |
| before wave | `before/Bots.log` | 2ea022d7879077ed3aa3afcc7b033c0f |
| after wave (f493562af3, encounters 6-10; the event log holds 1-10) | `after/bots-events.sqlite` | c4ddbec7ad75f915f0197d6133c6aab5 |
| after wave | `after/Server.log` | fc6f1a3e61a072fba4809d089b696f9c |
| after wave | `after/Bots.log` | cc5d37ea7cf8f666b7a6189859c9f276 |
| wave 3 (217179eb7d, encounters 11-15; the event log holds 1-15) | `after2/bots-events.sqlite` | ee166e0040abda2273d0d98053f18546 |
| wave 3 | `after2/Server.log` | 43dc0aed8585d4d3de29427729a85188 |
| wave 3 | `after2/Bots.log` | 7fde3c3fca7f36ab2531ed5b1fd2c8ee |
| retail, every Nek'zali ability per reference kill (`wcl-ref events 3470 --difficulty raid-finder --ref CODE#FIGHT --ability <38 ids> --limit 0`) | `retail-events/<code>-<fight>.txt` | 4FPY 84918fba9acaa622fb433f0188a26701, 4Xyw bd7f733ff919a4afcf252f4c69390309, Qd8P 6090eca63a52e8c2418a323d97e3affc, T39w 38d496abd133c8a1b941ca7a086ca007, YrXc 39a56b1efe611c9560a779c5a7b0a37d, c8N6 27df7b30b20861cdb9855de94527153c, vA1k 476f84d3900361255746763672050944, vNkX fc96873ac2a3d1f1801e6f1feb8aa0c8 |
| retail, Ritual begincast / summon / tether per kill (`--ability 1295124,1289696,1289902,1295196`) | `retail-events/ritual-tether-all-refs.txt` | d0b4045bf99fa20bbdd3ea25f71342e0 |
| retail 4FPYv9xTKHgcLfrM#2, melee, Sunfire and the Ritual (`--ability 1,164815,1295124`) | `retail-events/4FPYv9xTKHgcLfrM-2-melee-sunfire-ritual.txt` | ba6d1acb316c61f9475fd4a7e4638a14 |

`uncoil-<w>.txt` is `uncoil.py <w>/bots-events.sqlite <w>/Server.log <ids> <refs> retail-events`; `nekzali-<w>.txt` is
`nekzali.py <w>/bots-events.sqlite <w>/Server.log <refs> <ids>`; `telemetry/encounter-N-ref.*` is
`telemetry <w>/bots-events.sqlite encounter N --ref [--json]`; `compare.txt` is `compare.py telemetry 1,2,3,4,5 6,7,8,9,10`.
`anguished.txt` is `anguished.py <refs> retail-events before=... after=... after2=...`; `compare-after2.txt` is `compare.py telemetry 1,2,3,4,5 11,12,13,14,15`.
