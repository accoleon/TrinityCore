# Raw windows for docs/evidence/i1869 (slice i1869a)

Archive: `$RUNTIME_ROOT/evidence/i1869/` (`/home/accoleon/wowmidnight-runtime/evidence/i1869/`)

| file | md5 | what |
|---|---|---|
| bots-events-i1869a.sqlite.zst | 2ebc0c17da9e2f97977f175c0db9dcf8 | the slice's telemetry database, final copy (runs 1-5); every BOTPERF window is a `Debug.perf.window` row; baseline = run_id 3, 00:45-01:15 PST; LFG split = run_id 4 |
| Server.log.2026-12-18_09-16-55.zst | 1140d7534d31e8624031782821950ef4 | Server.log of run 3 (the baseline boot) |
| Server.log.2026-12-18_09-23-35.zst | f092daa2a50f3b36fe7a1d79f4cb74fb | Server.log of run 4 (the LFG split boot) |
| Bots.log.2026-12-18_08-25-24.zst | 6ed94d6915d4eec406d5a0403461ac6d | Bots.log rotation, run 3 |
| Bots.log.2026-12-18_09-03-24.zst | 645da25d3626b753cc803ef7baf4efa5 | Bots.log rotation, run 3 |
| Bots.log.2026-12-18_09-16-55.zst | 806ea1216df09ce100157237b07f5533 | Bots.log rotation, run 3 end |
| Bots.log.2026-12-18_09-23-35.zst | 2607c5bceab072b4534b4d65277539ce | Bots.log, run 4 |
| timeline.tsv | cd7c4f99a244c594572fe719015efc13 | 10 s samples: online, world update diff, docker CPU %, RSS; `#` lines: `.bots dungeon count` each minute |
| sampler.sh | 43b75e91063fe5dcc1c1cdf7526a7c6c | the script that wrote timeline.tsv |

Re-derive a table: `zstd -d bots-events-i1869a.sqlite.zst -o x.sqlite && python3 botperf_summary.py x.sqlite 3 1797583500000 1797585300000`.
