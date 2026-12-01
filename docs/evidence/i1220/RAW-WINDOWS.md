# Item 1220: raw windows

Archived under `stacks/evidence-archive-2026-11-30/docs/evidence/i1220/` (not in the tree).

| file | md5 | what |
|---|---|---|
| round-Server.log | 3546f4b0d70a1677675fefc6d7038d09 | round 1 (binary 4b1f98ce21 + game_ms), 9 finder parties, Server.log rotations 00-42-13, 01-22-46 and the current file concatenated; Hoardmonger, Sentinel of Winter and Nalorakk fights |
| bots-events.round.sqlite | f224eb51cdc9929124a203075996b314 | the slice's bot event log (`.backup`), window 1796083408604-1796088167481 |

Tally: `timeline-tally.py bots-events.round.sqlite round-Server.log -v` -> `round-tally.txt`.
| round2-Server.log | 3adff49bc9fc6f6b72976ebabc3dfc94 | round 2 (binary 7d0b77c7b8: enemy set + Maul credit), Server.log rotations 01-27-48, 02-01-09 and the current file; Hoardmonger and Sentinel of Winter fights, Nalorakk not reached |
| bots-events.round2.sqlite | 1eb7918ef05f5cdd250560c4167c9359 | the slice's bot event log (`.backup`; rounds 1 and 2 together, t 1796083408604-1796090470253) |
| round3-Server.log | 95c66c854739a3c88944890e531877b8 | round 3 (binary 5d821b529d: Maul predicted as 1242887, Hoardmonger energy held by casts), Server.log rotations 02-15-44, 02-58-09 and the current file; 9 instances through Hoardmonger, Sentinel of Winter and Nalorakk |
| bots-events.round3.sqlite | 7cc431750f562c2b5e39d6e0c9170b7e | the slice's bot event log (`.backup`, worldserver stopped); round 3 rows are t > 1796090470253 |

Round 3 tally: `timeline-tally2.py bots-events.round3.sqlite round3-Server.log --since-ms 1796090470253 -v` -> `round3-tally.txt`.
