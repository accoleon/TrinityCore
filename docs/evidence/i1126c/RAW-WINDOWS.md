# i1126c raw windows

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1126c/`:

| file | md5 |
|---|---|
| bots-events.sqlite (`sqlite3 .backup`) | dd4562d26c7944e9a1c083142075e914 |
| Bots.log (current file at the read; Bots.log.2026-11-20_20-41-02 holds the pop) | 58867b214e9bf0012816f069896a98bb |
| Server.log | a485c7d9cc59e0160d64bf281ef19ae8 |

`run_id = 1` (slice `slice-i1126c`, binary f32214ee5a00). Queue popped at 2026-11-20 20:41:03 UTC (the `reload config` that set
QueueWithoutPlayer = 1); all seven parties entered map 34 at t = 1795207263011 + ~5 s. `python3 -I analyze.py <sqlite> 1 > analysis.txt`.
Bots guid 84-118 (Alliance, level 22): see analysis.txt for the seats the finder actually made.

Seating note: the finder seats by spec (PreferSpecSeats); this run's mixed seats came from staging - `.bots spec` never ran (0 Combat.spec.spec_set why=gm rows), so the bots kept roster specs (Zbmtb/d/f Mistweaver 270, Zhpala Protection 66, Zrdrua Guardian 104, Zpevoa Preservation by lfg_role); parties 1/2 were Brewmaster + Mistweaver. Rerun: docs/evidence/i1126d.
