# Raw windows (archived, not in the tree)

This set is a trace of run 12's raw windows; no new server run was made (the trace showed no Spectral Coils defect to fix).

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run12-health/` (run 12, code 9cc126a9ba)

| file | md5 | read by |
|---|---|---|
| Server.attempt1.log | 52cd78f2b8efd67f6d02eec4ed444a3e | coil-crashes.txt (pull 2) |
| Server.attempt2.log | eacc822c32ed62cb87ae1241de403237 | coil-crashes.txt (pulls 4, 5) |
| bots-events.attempt2.sqlite | 4168a1ad0ff680aa58c06d1bee9ef542 | trace.sh -> trace.out (pulls 4, 5) |

wcl-damage-taken.txt: wcl-damage-taken.py over 20 Warcraft Logs raid finder kills of encounter 3492 (the report codes of
characterRankings pages 1-5, shuffled with seed 1, as `telemetry encounter --wcl` samples them); the response cache is
`$RUNTIME_ROOT/cache/warcraftlogs/`.
