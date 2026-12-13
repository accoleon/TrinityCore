# Raw windows (not in the tree)

Archive root: `stacks/evidence-archive-2026-12-13/docs/evidence/i1764/` (the main checkout).

| window | file | md5 |
|---|---|---|
| wave 1, bots 95c523d1a5 (event log runs 1-2; the wave is run 2) | `wave1-base/bots-events.sqlite` | c99ba8eb97eba168e8d6937cadd2eae7 |
| wave 1 | `wave1-base/Server.log` | 09dc10bed522d652e408b7d8f5352499 |
| wave 2, slice/i1764 763cf6a801 (event log run 3) | `wave2-fix/bots-events.sqlite` | 81277284709198447eb35d4f3f0f765b |
| wave 2 | `wave2-fix/Server.log` | 4afe12603bd138c262e2a9a73b51a705 |
| waves 2 and 3, slice/i1764 763cf6a801 (event log run 3, instances 1-8) | `wave3-fix/bots-events.sqlite` | fcf4185ada41e66f326e60f010042d15 |
| waves 2 and 3 | `wave3-fix/Server.log` | e08872cd2dffc73cfe841802d30db6fa |

`wave1-base.txt`, `wave2-fix.txt` (instances 1-4) and `wave2-3-fix.txt` (instances 1-8) are `sqlite3 -header -column <bots-events.sqlite> < wave.sql` on these copies.
