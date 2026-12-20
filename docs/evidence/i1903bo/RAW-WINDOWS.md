# Raw windows (item 1903, i1903bo)

Archived under `$RUNTIME_ROOT/evidence/i1903bo/` (`/home/accoleon/wowmidnight-runtime/evidence/i1903bo/`), zstd -19.

| file | md5 | what |
|---|---|---|
| `i1903bo-bots-events.sqlite.zst` | 61d0e6426e1088e742d2ead720fdee02 | the slice's telemetry database, final copy (event id 1025716): run 2 = the first staging (a-d) cut by a rebuild, runs 3, 4, 5, 6 = rounds 1-4 (instances 5-8, 9-12, 13-16, 17-20; the first two of each round +2, the last two +5); `enemy_cast_begin` with caster position / nearest / victim, `guard_caster`, target orders with role `guard`, kick orders, `kick_unassigned`, facing `cast_refused` |
| `i1903bo-Server-round1.log.zst` | e7fcaae49a5e2f2465361b400b20288e | Server.log of round 1 (build 6c14774b59c: tank ring, guard casters once uncovered) |
| `i1903bo-Server-round2.log.zst` | dc673a8039a43c10cd572054a734e7a9 | round 2 (7461ed77ca9: + kick order by recent kicks, facing in Spell::prepare) |
| `i1903bo-Server-round3.log.zst` | 6373d9c782e8586337c09eb8ca223baa | round 3 (b8595ab478b: + healer kept for danger 1-3) |
| `i1903bo-Server-round4.log.zst` | dfaa4ffd84a8ea9fd7d6e168e296b5a3 | round 4 (d1e9ced8e9e: + guard casters from their first moment in the fight, carried creatures left to the carry) |
