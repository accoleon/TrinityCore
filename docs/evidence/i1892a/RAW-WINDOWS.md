# Raw windows for docs/evidence/i1892a

Archive: `$RUNTIME_ROOT/evidence/i1892a/` (`/home/accoleon/wowmidnight-runtime/evidence/i1892a/`). Each file is a slice's
telemetry database (`bots-events.sqlite`), final copy (sqlite `.backup` after the slice was stopped), zstd. Every BOTPERF
window is a `Debug.perf.window` row (the `bots.perf` logger writes to the console appender only on these slices, so the
log files hold no BOTPERF lines); run_id 2 on every slice.

| file | md5 | what |
|---|---|---|
| bots-events-i1892b-base-perf.sqlite.zst | 4290a75ec1ae5229c4c0381031512206 | i1892b, base 77b78255ec: perf-load.stage at 09:38:35 PST, steady 09:48:40-10:03:40 PST, its Den party |
| bots-events-i1892a-after-perf.sqlite.zst | a25eb9c93f942719d3bcc6289f8e3024 | i1892a, after d60f304e3a: the same load and window |
| bots-events-i1892c-base-den.sqlite.zst | 2684e02c3f7a2272c3e7d6b813d5e45e | i1892c, base: nine Den copies (den.stage --suffix a..i), 09:30-09:58 PST |
| bots-events-i1892d-after-den.sqlite.zst | f415bde39a2fbdeeb63374d5464ae315 | i1892d, after: nine Den copies, 09:36-10:01 PST |
| bots-events-i1892e-base-rep.sqlite.zst | 413e14937445b657852347449f0158c7 | i1892e, base 77b78255ec (run_id 3): perf-load.stage at 10:11:20 PST, steady 10:21:20-10:36:20 PST |
| bots-events-i1892f-base-rep.sqlite.zst | 6f67503007ff0adea1cf6b9fc2b6b223 | i1892f, base (run_id 3): same |
| bots-events-i1892g-after-rep.sqlite.zst | fd51ca17420fa8566936ce74315c778f | i1892g, after d60f304e3a (run_id 2): same |
| bots-events-i1892h-after-rep.sqlite.zst | 12dc607574704d1b0782219ce2888d70 | i1892h, after (run_id 2): same |

Re-derive a table: `zstd -d bots-events-i1892a-after-perf.sqlite.zst -o x.sqlite && python3 botperf_summary.py x.sqlite 2
$(date -d '2026-12-18 09:48:40 PST' +%s000) $(date -d '2026-12-18 10:03:40 PST' +%s000)`.
