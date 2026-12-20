# Raw windows (item 1903, i1903bl)

Archived under `$RUNTIME_ROOT/evidence/i1903bl/` (`/home/accoleon/wowmidnight-runtime/evidence/i1903bl/`), zstd -19.

| file | md5 | what |
|---|---|---|
| `i1903bl-bots-events.sqlite.zst` | 3c9e0003c0ebb088bd1abadad872bbe5 | the slice's telemetry database, final copy (event id 1051308): runs 3, 5, 6, 7, 8 = rounds 1-5 (instances 1-4, 5-8, 9-12, 13-16, 17-20; the first two of each round +2, the last two +5), `enemy_cast_begin`, `kick_open_need`, `kick_unassigned` with distances, `stop_order` / `stop_cast` / `stop_dropped` |
| `i1903bl-Server-round1.log.zst` | 70de70c261eea64773dede648c2cd95c | Server.log of round 1 (build 469d14e2afc) |
| `i1903bl-Server-round2.log.zst` | f982685358b273f552a5ccf3c38a6117 | round 2 (c39ce0b2731) |
| `i1903bl-Server-round3.log.zst` | e2c45638c1854a68228ff86edba0381a | round 3 (336f47c459d) |
| `i1903bl-Server-round4.log.zst` | 001a4165297c999ef7bed47683f77363 | round 4 (b8b4f02b4f2) |
| `i1903bl-Server-round5.log.zst` | 8afd4a84b0546f9dbde3b39d4f5a49cb | round 5 (314fb7238cb): the Ascendant summon / success / failure lines, BotEncounterReport closes |
