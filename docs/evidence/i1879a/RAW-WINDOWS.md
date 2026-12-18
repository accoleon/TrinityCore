# Raw windows for docs/evidence/i1879a

Archive: `$RUNTIME_ROOT/evidence/i1879a/` (`/home/accoleon/wowmidnight-runtime/evidence/i1879a/`). Each file is a slice's
telemetry database (`bots-events.sqlite`), final copy (sqlite `.backup` after `saveall`), zstd.

| file | md5 | what |
|---|---|---|
| bots-events-i1879a-pair1.sqlite.zst | 8762c4bf9e4fead06180988b50626249 | i1879a, after (move commit 1218d715fc): perf-load.stage 11:17:40 PST, steady window 11:28:40-11:43:40 PST (run_id 3) |
| bots-events-i1879b-pair1.sqlite.zst | eaa084a4fca4fa1e83f088ecd65fc574 | i1879b, base 7fd6b89252: same load and window (run_id 3) |
| bots-events-i1879c-pair2.sqlite.zst | 9b3c9de522c7fcb44efe673056da6c75 | i1879c, base 7fd6b89252: perf-load.stage 11:47:50 PST, steady window 11:57:55-12:12:55 PST (run_id 2) |
| bots-events-i1879d-pair2.sqlite.zst | 2fea3e2ec72361adee1e695ffe226e0b | i1879d, after (comment-trim tip 9be0ec8a15): same load and window (run_id 2) |
