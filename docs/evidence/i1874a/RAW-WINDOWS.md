# Raw windows (item 1874, slice i1874a)

Telemetry databases (`bots-events.sqlite`), final copy per slice (sqlite `.backup` after the slice was stopped), zstd,
under `$RUNTIME_ROOT/evidence/i1874a/`. Every BOTPERF window and questing/Den event of the tables is in these; run_id 2
on every slice.

| file | md5 | what |
|---|---|---|
| bots-events-i1874c-base-perf.sqlite.zst | 48feaaeb639800650d081a96e96ce532 | i1874c, base d0767a4453: perf-load.stage at 11:12:53 PST, steady 11:23:00-11:38:00 PST, its Den party |
| bots-events-i1874d-after-perf.sqlite.zst | eab34658364daf44b5361d5ce12670d6 | i1874d, after 401f9d86bd: the same load and window |
| bots-events-i1874e-base-perf.sqlite.zst | 6d95757a3291a5956aaaba929995684b | i1874e, base: perf-load.stage at 11:45:01 PST, steady 11:55:00-12:10:00 PST |
| bots-events-i1874f-base-perf.sqlite.zst | 4de34c8bb6ed571608ec1b61c1d159dd | i1874f, base: same |
| bots-events-i1874g-after-perf.sqlite.zst | d55604fa2a50c7a281181fb884fd398b | i1874g, after: same |
| bots-events-i1874h-after-perf.sqlite.zst | ce1409e58c75f91cf626e44cf59a5b2b | i1874h, after: same |
