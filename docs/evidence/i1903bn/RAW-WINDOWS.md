# Raw windows (outside the tree)

| what | path | md5 |
|---|---|---|
| slice telemetry database, final copy after wave 3 (runs 1-7, every boot of the slice; max event t 1797787771872) | `$RUNTIME_ROOT/evidence/i1903bn/bots-events.sqlite.zst` | `14c704a8f35fcb6899846b80cb4ea35e` |

`carry_rows.py <db> <since_ms>` reads the carry lane rows per party (wave 2 from 1797786171524, wave 3 from
1797786803458); `Travel carry round` rows carry `caller`, `result` (clear, before, round, hold, into, no_path),
`nearest_spawn` and `nearest_rim_yd` (how near the walked path comes to the nearest waiting creature's disk).
