# Item 1292 raw windows

The bots-events rows of each boot (one run_id each), cut from the slice's `logs/worldserver/bots-events.sqlite` with
the `bot` table; read with `sightpull.py <window> <t0>` and `../i1256/baron.py <window> <t0>`.

| set | path | md5 | run_id | t0 ms | rev |
|---|---|---|---|---|---|
| baseline | `stacks/evidence-archive-2026-11-30/docs/evidence/i1292/bots-events-i1292-baseline-window.sqlite` | 56a92b716c2facda0f616bbc40bcec3d | 4 | 1796061651775 | ccffdc38fe46 |
| run 1 | `stacks/evidence-archive-2026-11-30/docs/evidence/i1292/bots-events-i1292-run1-window.sqlite` | abf2e713122f56d4680c48ffcc4bd1a5 | 5 | 1796062604706 | ec4ff26eba76 |
| run 2 | `stacks/evidence-archive-2026-11-30/docs/evidence/i1292/bots-events-i1292-run2-window.sqlite` | c48426ab35f0ee7c2ccb3be2cf8290c9 | 6 | 1796063486056 | 0b3ebc713630 |
| run 3 | `stacks/evidence-archive-2026-11-30/docs/evidence/i1292/bots-events-i1292-run3-window.sqlite` | ebaea6c9402b1ca81edda129ea73a5e2 | 7 | 1796064439802 | 1a42d7c46b92 |

Each window ends at the next boot (run 3: cut at about +780 s, the server still running).
