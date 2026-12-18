# Raw windows (outside the tree)

| what | path | md5 |
|---|---|---|
| the slice's bot event database, final copy after run 7 (runs 4 and 6 baseline 73e7ce79a8, run 5 fix 1c840431b6, run 7 final fix 70be131a4a) | `$RUNTIME_ROOT/evidence/i1799/bots-events-runs4-7.sqlite.zst` | f8b129aafa8f0fb825a294d0a2b374f7 |

`walk_table.py` reads the decompressed file: `zstd -d bots-events-runs4-7.sqlite.zst` then
`python3 walk_table.py bots-events-runs4-7.sqlite --compare --base-run 4 --base-run 6 --run 7 --encounter-id 3470`.
