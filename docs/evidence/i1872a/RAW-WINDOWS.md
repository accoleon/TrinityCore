# Raw windows for docs/evidence/i1872a

Archive: `$RUNTIME_ROOT/evidence/i1872a/` (`/home/accoleon/wowmidnight-runtime/evidence/i1872a/`). Each file is the
slice's telemetry database (`bots-events.sqlite`), final copy, zstd; every BOTPERF window is a `Debug.perf.window`
row, run_id 2 on every slice.

| file | md5 | what |
|---|---|---|
| bots-events-i1872a-split.sqlite.zst | 39de960f4ed0b7484b12cf4a41373ef1 | i1872a, the cost split (490e335859), 01:36-01:58 PST; later rows are 8fce35974c after a restart |
| bots-events-i1872b-base.sqlite.zst | 278d44525b6dbbe4600b88b4894cd360 | i1872b, base 041f3fba97: perf window 01:44-02:04 PST, Den copy |
| bots-events-i1872d-mid-8fce359.sqlite.zst | c2f7f3496734aa5e39d51c6de2c3afd9 | i1872d, intermediate 8fce35974c, window 02:12-02:32 PST, Den copy |
| bots-events-i1872f-mid-2fd4c10.sqlite.zst | 861a710485a5d00589f1fa4030c8c298 | i1872f, intermediate 2fd4c1034d, Den copy |
| bots-events-i1872g-after.sqlite.zst | 2d3bb2f8ae23e3828c6836e344bdb3f0 | i1872g, after 5e099d1191: perf window 02:54:30-03:14:30 PST, Den copy |
| bots-events-i1872h-base-den.sqlite.zst | 8e1b484bb791c01b4c15cbc7204f942a | i1872h, base 041f3fba97, 8 Den copies (rotation leg) |
| bots-events-i1872i-after-den.sqlite.zst | 43a8d4dcd856ad0315c2d9d082ee35b0 | i1872i, after 5e099d1191, 8 Den copies (rotation leg) |

Re-derive a table: `zstd -d bots-events-i1872g-after.sqlite.zst -o x.sqlite && python3 botperf_summary.py x.sqlite 2 $(date -d '2026-12-18 02:54:30 PST' +%s000) $(date -d '2026-12-18 03:14:30 PST' +%s000)`.
