# Raw windows (outside the tree)

| what | path | md5 |
|---|---|---|
| slice telemetry database, final copy after the last wave (all six waves, every boot of the slice) | `$RUNTIME_ROOT/evidence/i1903bj/bots-events.sqlite.zst` | `5443a7ecc5c26304c71966b5fcc14328` |

`carry_rows.py <db> <since_ms>` reads its carry lane rows per party; `Travel carry round` rows (wave 6) hold each
`WaypointRound` decision.
