# Raw windows (outside the tree)

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903br/bots-events-run3-8.sqlite.zst` | c60a43319587a60e8e411f00910ae79c | slice telemetry database, runs 3-8 (the dummy fights); `dummy_checks.py <db> <run> [last_seconds]` reads it |
| `$RUNTIME_ROOT/evidence/i1903br/server-log-spell-debug.txt.zst` | c4dfedf6a092e8358a107c3c13e3340c | last 5000 spell-script debug lines of the final boot (Blade Flurry, Between the Eyes, Slayer's Dominance, Reap the Storm, Niuzao Stomp, Breath of Fire, Healing Rain, Rampant Ferocity, Venomcursed) |

The final fight is run 8, last 155 s: `dummy-checks-run8.txt`, `fixes-check-run8.txt`.
