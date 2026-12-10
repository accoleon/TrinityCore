# Raw windows of run 55 (archived outside the tree)

Archive: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run55-overtuned/`

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 96bcbb94aac07a44040969ccd4d593f4 | the slice's bot events (metrics spellhit, rotation casts) of every window |
| bots-events.sqlite-wal | 525e21de03acb13018b4bfdc71f5c00a | its write-ahead log (copy beside the database before opening) |
| server.log | fab24926602a90db6e6f3153dcd5c10b | Server.log of the last boot (final windows) |
| wcl-72.json | f7a133b3a7ab7e9a7e373bf69c2bae6f | Warcraft Logs Nek'zali raid finder Fury damage tables (share, hits, casts, crits) per player |
| wcl-265.json | b24c4c6b4085852b228eaabffd21f6e5 | the same for Affliction |
| wcl-264-damage.json, wcl-264-healing.json | 91228c32863252cab9689840ab21e510, 2765ef2cd1c09f499d5272097e75ecfa | the same for Restoration shaman damage and healing |

Recompute a window: `python3 -I scripts/dummy_mix.py <bots-events.sqlite> <since epoch ms> 180 <bot> ...`
(final window 1: since 1796880767908; final window 2: since 1796880950000; binary2 windows: 1796880228721 / 1796880410000;
dummy-affliction-window1/2: 1796879311256 / 1796879491256; dummy-resto-window1/2: 1796879025512 / 1796879400000;
dummy-fury-window1: 1796879896075 (170 s); dummy-fury-850244-two-targets: 1796879637399).
