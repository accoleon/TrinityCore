# Raw windows (outside the tree)

| what | path | md5 |
|---|---|---|
| the slice's bot event database, final copy after run 7 (runs 4 and 6 baseline 73e7ce79a8, run 5 fix 1c840431b6, run 7 final fix 70be131a4a) | `$RUNTIME_ROOT/evidence/i1799/bots-events-runs4-7.sqlite.zst` | f8b129aafa8f0fb825a294d0a2b374f7 |

`walk_table.py` reads the decompressed file: `zstd -d bots-events-runs4-7.sqlite.zst` then
`python3 walk_table.py bots-events-runs4-7.sqlite --compare --base-run 4 --base-run 6 --run 7 --encounter-id 3470`.

## Round 2 (slice i1799r2)

| what | path | md5 |
|---|---|---|
| the slice's bot event database, final copy after run 9 (runs 2-4 and 7-9 the round 2 builds, see README) | `$RUNTIME_ROOT/evidence/i1799/bots-events-round2-runs1-9.sqlite.zst` | 71a7e7f42b7f277d854641432d695a7e |

`round2-tables.md` reads both archives: decompress them, build the baseline from round 1's runs 4, 6 and 7 with the
`--base-db` option, e.g. `python3 walk_table.py bots-events-round2-runs1-9.sqlite --compare --base-db
bots-events-runs4-7.sqlite --base-run 4 --base-run 6 --run 9 --waves 2 --encounter-id 3470` and `--base-run 6 --run 9
--map 2825` for Den of Nalorakk; `--why --run 9` gives the unused reasons.

## Round 3 (slice i1799r3)

| what | path | md5 |
|---|---|---|
| the slice's bot event database, final copy after run 3 (run 2 the round-2 binary f45e5d3393, run 3 the round 3 build 27873b5810) | `$RUNTIME_ROOT/evidence/i1799/bots-events-round3-runs1-3.sqlite.zst` | ec73cff11064c2d182dd4d1b69f616ad |
| the world update samples (`server info` diff, worldserver CPU, every ~4 s) of both waves | `$RUNTIME_ROOT/evidence/i1799/perf-samples-round3.tar.zst` | 250f7d896e22a0c4137d35ed7b557f04 |

`round3-tables.md`: decompress, then e.g. `python3 walk_table.py bots-events-round3-runs1-3.sqlite --compare --base-db
bots-events-runs4-7.sqlite --base-run 4 --base-run 6 --run 3 --waves 2 --encounter-id 3470`, `--base-run 6 --run 3 --map
2825`, `--why --run 3` and `--no-call --run 3`.
