# Raw windows of the i1774 set

Archived under `stacks/evidence-archive-2026-12-12/docs/evidence/i1774/` (not in the tree).

| side | binary | file | md5 |
|---|---|---|---|
| attempt1 (first code commit f032982074 only) | f032982074db | attempt1/bots-events.sqlite (`VACUUM INTO`, taken right after the run; its Server.log was rotated away by the next boot) | 8e0a453072c0448d02270c0770374678 |
| after3 (the measured side, both commits) | 63dcc65f5eda | after3/Server.log (boot of the measured side) | c7f8600c1472eb56e9fe109b6d3f1845 |
| after3 | 63dcc65f5eda | after3/bots-events.sqlite (`VACUUM INTO`; also holds attempt1 and the aborted pulls) | cf43b17f3a4573f9cb95c586891b3411 |

Baseline: `stacks/evidence-archive-2026-12-12/docs/evidence/i1748i/after2/bots-events.sqlite` (i1748i RAW-WINDOWS.md; the
unlearned Pyre entry is in its first side's window, t=1797117161695).

Encounter ids in the files: 1-5 attempt1 (kills 5/5); 6-10 the aborted run (worldserver stopped to delete the learned Pyre row,
result interrupted, not counted); 11-15 the measured side (kills 5/5, `after3.stage`, suffixes pa..pe).
`bot_enemy_spell_damage` row deleted before the measured side (worldserver stopped, row written back by the attempt1 run):
entry 263050, spell 1289855, difficulty 17, avg_damage 131217.67, hits 236, casts 236 (1 row). Before attempt1: 0 rows.
Staging: `after.stage` (ma..me, attempt1), `after2.stage` (mf..mj, aborted), `after3.stage` (pa..pe, measured); the
`logout-*.stage` files log the earlier sides out. Scripts: `scripts/pyre.py`, `scripts/externals.py`, `scripts/multi_suffix.py`.

## after4 (binary b5fc12d9ccd1, the TargetA-reference rule of the cast-bar centre)

| file | md5 |
|---|---|
| after4/Server.log | 9466818c03b52163245e98be90536f56 |
| after4/bots-events.sqlite (`VACUUM INTO`) | 6568174b44003a13915420ae9ee53846 |

Encounters 16-20 (kills 5/5), `after4.stage` suffixes qa..qe; the earlier sides were logged out first
(`logout-before-after4.stage`). Row deleted before the side: bot_enemy_spell_damage entry 263050, spell 1289855, difficulty 17,
avg_damage 120281.95, hits 136 (1 row; the worldserver was stopped for the delete). Tables: pyre-after4.txt, externals-after4.txt.
