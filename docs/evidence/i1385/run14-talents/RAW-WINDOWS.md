# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run14-talents/`

| file | md5 | what |
|---|---|---|
| Server.attempts12.log | 5bf397fed258652995e3085212882b8a | the 5fe4863d82 boot: attempt 1 (raid.stage roster) pulls 1 (The Coiled Altar kill 439.6 s) and 2 (Ula'tek kill 556.7 s), attempt 2 (raid-b.stage, suffix bx) pulls 3 (The Coiled Altar kill 435.3 s) and 4 (Ula'tek kill 551.0 s) |
| bots-events.attempts12.sqlite | b1b76a58a0281dcb1b2d26eee14b312b | `sqlite3 -readonly ... .backup` after pull 4; `telemetry <file> encounter 1..4 --wcl --top 0`; `dummy-hits.sql` reads the dummy runs (run_id 5-16) from it into `dummy-hits.out` |
| Server.attempt3.log | d3e58689a93d02b336797bed6c53600b | the b3dd4d0638 boot (own-caster aura reads): attempt 3 (raid-c.stage, suffix cx) pull 5 (The Coiled Altar kill 552.4 s; three Balance druids recast Sunfire every global cooldown) |
| bots-events.attempt3.sqlite | fb7ee581324105fb8d0ac8797cc6ec09 | backup after pull 5 |
| Server.attempt4.log | af949bf597ef5a2d039e1dc9a7d3aa6b | the bbee7e6b31 boot (own-caster reads with the one-slot fallback): attempt 4 (raid-d.stage, suffix dx) pulls 6 (Ula'tek interrupted 3:32, the attempt 3 roster logged out mid-pull), 7 (The Coiled Altar kill 423.8 s), 8 (Ula'tek kill 683 s, 9 deaths to Rage of the Shackled / Necrotic Vapors) |
| bots-events.attempt4.sqlite | 3923ecd9c4d9f0af26bc6b5fb0dcc697 | backup after pull 8 |

## Talent census

`talent_census.py` reads Warcraft Logs through the stage-library client; every response is cached under
`$RUNTIME_ROOT/cache/warcraftlogs/` (sha256 of the query text). The raw playerDetails responses carry player names, so
they stay in that cache; `raw/players.tsv` is the per-character row the census counted (spec, encounter, report#fight,
encoded export string), no names. `builds.json` / `builds.tsv` / `builds.md` are its output, `write_migration.py`
writes the characters migration from `builds.json`, `build_spells.py <spec> <export> [<other>]` lists a string's
TraitDefinition spells (or the difference between two strings).

## Rotation source

`dsl/` is a copy of the root `bot_rotations_dsl/` at 76fe8957 with four files changed (native/62_arcane.dsl,
native/102_balance.dsl, native/265_affliction.dsl, native/1467_devastation.dsl);
`2026_12_08_17_characters_bot_rotation_retail_builds.sql` is `tools/rotation-dsl/compile_dsl.py --dir dsl --write`.

## Stage files

dummy.stage is run 13's dummy staging with Kozal moved to 26.8 yd from the Raider's Training Dummy (Deep Breath's
minimum range is 15 yd). raid.stage is run 13's raid.stage; raid-b/c/d.stage are the same roster under
new names (suffix bx, cx, dx), each bot logging its previous namesake out, so each attempt is a roster with no raid finder
group, lockout or instance. The census's builds apply through the `<spec>-default` rows (no `talents` line).
