# Item 1887: voidspark strategy dropped, DSL shared kits (slice i1887a)

Commits on `slice/i1887a` (base `bots` 7585d4f5f1b):

1. e2f8a1ace9b - `contrib/bots/rotations/voidspark/` (40 files) deleted; the generated migration regenerated in place:
   94 rows -> 54, all `native`; the `DROP TABLE` + full re-insert form removes the strategy's rows on any database.
   Voidspark mentions that named the strategy are gone from the rotation tree's READMEs, `dslcheck.py`'s example header,
   the `[native]/[voidspark]` tag comment, the `VoidSparkStrategy` comments in `BotRotationMgr.{h,cpp}`, the offline
   file-count floor (`rotations.Files >= 90` -> `>= 50`) and the slice's bots.conf text. `_shared/recovery.dsl`'s header
   comment said "native and voidspark": it now says "native", so the `#` comment line inside each of the 54 native rows
   changed (rule lines identical; startup `steps 1419`, `specs 53`, `dsl_rules` 1990 native rules). No C++ path existed
   only for a second strategy: the config-default / first-loaded fallbacks in `BotRotationMgr` serve any strategy
   (`.bots strategy`), so they stay.
2. e458c5d54c9 - kits. `include _kits/<kit>.dsl <arg> ...` splices the kit's rules with `$1..$n` replaced; the kit's
   comments are dropped and no `# include` marker is written, so the row text is exactly the long form. 19 kits
   (buff, buff_nolevel, defend_hp, defend_deadly, kick, kick_pvp, taunt_peel, taunt_loose, group_cd, group_cd_raid,
   group_cd_assigned, dispel_assigned, external_assigned, external_deadly, aoe_combat, gather_self, rest_healthstone,
   rest_food, lust) replace 339 rule lines in the native files. Each kit carries its `knows(spell)` pre-check, so the
   known-spell gate is written once per shape. Result: `cmp` of the generated migration before/after the conversion:
   identical (0 changed rows of 54). The offline test splices kits the same way.

## Checks

- `SRC=<tree> python3 tools/tests/rotation-dsl-tree.py`: `ok dslcheck.py --check-engine`, `ok compile_dsl.py --verify-migrations` (54 rows).
- `docker exec -u 1000 wow-i1887a-builder bash /src/tests/run-offline-tests.sh /tmp/offtests`: `All tests passed (3588 assertions in 240 test cases)`; `rotation files parsed: strategy rows 54, shared 16, targeting 6`.
- Startup events (`bots-events.sqlite`): before `rotation_manager {"strategies":2,"spec_rotations":92,"steps":2747,... "dsl_rules":3696,"refused":0}`;
  after `{"strategies":1,"spec_rotations":53,"steps":1419,... "dsl_rules":1990,"refused":0,"default_strategy":"native"}`. Native
  `rotation_strategy` row: `steps 1419, specs 53` before and after.
- Rotation leg: step 2 changed no row. Step 1 changed one `#` comment line in each native row, no rule. One Den of Nalorakk,
  ten concurrent finder parties (`../i1897a/den10-after.stage`) on e458c5d54c9: 10/10 finished 3/3 bosses, 0 deaths, 0 wipes
  (`den-runs.tsv`; interrupts landed 32-40 per party, as the i1897a round 1 base and after arms: 33-42 and 34-39).
