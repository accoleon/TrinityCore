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

## Run 13 healer stand fix (code ca27fbd21d), two organic wing 4 raid finder attempts

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run13-coils/`

| file | md5 | what |
|---|---|---|
| Server.log | 330d8e90bea5da54d1d9983750d2e277 | the ca27fbd21d boot: attempt 1 (roster bx, instance 2) pulls 3 and 4, attempt 2 (roster cx, instance 3) pulls 5 and 6 |
| bots-events.sqlite | 66212307e23614d84a613151c355043b | `sqlite3 .backup` after attempt 2; pull.sh reads encounters 3-6 |

Encounters 1 and 2 of the store are The Coiled Altar pulls the redeploys interrupted (rosters with the base name and
`ax`, on the two earlier fix revisions); they are not measured. Each attempt's roster is a fresh set of bots
(wing4-bx.stage, wing4-cx.stage: run 12's classes, specs and gear lines under new names) that holds no raid finder
group, lockout or instance; the stage file logs the previous roster out. The raid finder re-balanced roles inside the
formed raid (Elrond Vengeance, five healers), as run 12's did. los-ground-truth.txt is `.bots eyes` / `.bots floors`
on map 3004 instance 1 at run 12's pull 4 positions.
