# Raw windows (item 1897, slice i1897a)

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1897a/bots-events-i1897a.sqlite.zst` | 2c528e01a858c30bbd89853729828bb2 | the slice's bots-events.sqlite after both arms (`sqlite3 .backup`, zstd -19): run_id 3 = base arm (b03bbacb55), run_id 4 = changed arm (01c2e43d15) |

`den_runs.py <label> <sqlite>` and `arm_summary.py <label> <sqlite> <run_id> <until ms>` read it (until = the arm's last
`Group.run.end` row: run 3 1797639590291, run 4 1797641011659).

- `$RUNTIME_ROOT/evidence/i1897a/tidy-gate-round2.log` (round 2 tidy gate, base 183ee96b7d4, tip be3a3b759227: 30 TUs, 0 new, 16 existing), md5 8fa156480e3e87e55cc93cf95d41b274
