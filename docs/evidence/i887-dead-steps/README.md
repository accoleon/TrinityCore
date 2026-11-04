# i887-dead-steps: server side of the offline TC probes

Slice `slice-i887`, final binary `c688fa5337` + evidence commit. Guide data: `build/guide-routes/` of the main
checkout (compiled 2026-11-03 17:41 PST), imported into the slice with the patched import-routes
(`root-tools.patch`, run from a copy with `DB_CONTAINER=wow-slice-i887-db`).

## Acceptance (`acceptance.check`, run with `observe slice-i887 check --since-boot`): 10/10 PASS

- `Server.log`: `BotGuideMgr: loaded 21019 dead guide steps (0 rejected as stale)`. 21019 is the dead count
  in the compile's `report.md` ("dead targets (in characters_bot_guide_step_defect.sql): 21019").
- `Bots.log` (staged `.bots guide stage Sarsam 104 Leveling Guides\Starter Guides\Night Elf Starter`):
  `Bot 'Sarsam' guide '...Night Elf Starter' step 104 quest 26385 is dead (starter_unspawned: accept quest 26385:
  no static spawn or runtime spawn path: creature 48736); skipped before any travel or search`. That line occurs once.
- Telemetry (`skip-timeline.txt`): `Guide.step.skipped` (row 234 talk, giver 48736) and `Guide.step.skipped`
  (row 235 accept 26385) are followed by `Guide.step.open` step 236 / zygor_step 105 (talk Tyrande 7999), all at
  03:03:20.077 UTC. No trip opens between the stage at 03:03:18 and step 105's open. The only trip_close there
  (03:03:19.850, `cleared`) is the stage clearing the step-32 trip to (10945, 924), not a trip toward 48736.
- Five 60-second BotPerf windows of this boot: `sync_db_phased_spawn_count`, `sync_db_phased_spawn_phases`,
  `sync_db_area_trigger`, `sync_db_gameobject_spawns` (and `cache_mutex_wait`) appear 0 times in Server.log and
  Bots.log. Those ids are deleted from `BotPerf.h`/`BotPerf.cpp`.
- Slice ids: step `10636` = (Night Elf Starter, 104, accept 26385); its defect row is `starter_unspawned`.
  Row `10635` = (104, talk 48736) has no defect row.

## Semantics check (index vs old SQL): 54825 / 54835 match

`semantics-check.txt` comes from `semantics-compare.py`, run in `stacks/active/slice-i887/work/` against the
archived dump and SQL answers. The scope is the entries and quests the slice's `bot_guide_step` rows reference.

- creature (npc_id): 26939/26939; gameobject (gameobject_id, count + phases + spawn positions): 3129/3129.
- quest area triggers: 24757/24767. All 10 mismatches have a known cause:
  - Quests 25, 9752 and 12575 have an SQL row that ObjectMgr drops at load. DBErrors.log says "Trigger is obsolete,
    skipped" for ids 2926, 4300 and 5030: the quest has neither the area-trigger flag nor an AREATRIGGER
    objective.
  - Quests 37811, 37852, 37885, 37914, 37992, 37993 and 37994 get an extra trigger in the index. ObjectMgr's store
    also holds each AREATRIGGER objective's ObjectID (`ObjectMgr::LoadQuestAreaTriggers`, the
    `_questObjectives` loop). `quest_objectives` Type 10 rows name AreaTrigger ids 10352/10355/10358/10359, which
    are not in `areatrigger_involvedrelation`. The index keeps only ids present in AreaTrigger.db2, so the
    objectives' -1 is dropped.
- No creature or gameobject entry differed. The spawn counts in ObjectMgr equal the table rows for every
  guide-referenced entry, so no referenced entry is a spawn that ObjectMgr rejected.
- The debug dump path (`I887-TEMP`) was removed before the hand-back (commit `c688fa5337`).

## A talk row tied to a dead row

Zygor step 104 has two rows: `talk Genn Greymane##48736` (10635) and `accept 26385` (10636). The compiler flags
only the accept row, because the talk row has no quest. The first stage of the run sent the bot to walk toward
48736 (trip 2, to (10313, 2445)). `DeadStepDefect` now skips a `talk` row together with a
`starter_unspawned`/`ender_unspawned` row of the same Zygor step when that row's quest's givers include the talk
row's npc. Every such giver has no spawn and no runtime spawn path, so the talk is dead too. The talk row gets its
own wording ("talk to npc 48736 goes with the dead row of quest 26385"), so the dead line still occurs once.

## Event gates

- Guide: the import puts 6 `bot_condition` rows (owner `guide`, kind `game_event`) into the slice.
- Travel: the rebuilt snapshot (key d41b538b..., 305 updates rows) plus `compile_travel.py --out
  build/travel-edges` give the same data as the committed `local_sql_fixes/characters/2026_10_31_01_characters_bot_travel_edges.sql`.
  Only its two header comment lines differ. No new migration id is needed.
- Evaluator (read, not run): `BotGuideCondition.cpp` maps kind `game_event` to `BotGuideCondKind::GameEvent`
  and evaluates it as `sGameEventMgr->IsActiveEvent(uint16(arg1))`. The compilers emit
  `_leaf("game_event", <event id>)` / `cond_row("game_event", e)`, which is the same kind with the event id in
  arg1. No fix was needed.

## Offline tests

- `guard-test.txt`: `tests/game/BotGuideStepDefect.cpp` (Catch2) was compiled with clang++ in the slice builder
  against a minimal Catch2 shim, because the image has no Catch2. 9 checks passed, 0 failed.
- `import-routes-test.txt`: `tools/guide-compiler/tests/test_item887.py` (in `root-tools.patch`) was run in a
  mirror of the patched script: 3 passed. Against the unpatched script all 3 fail.
- `check-fast.txt`: 57 passed, 2 failed. Neither failure comes from this item's files:
  - `compile_dsl.py --check`: `build/rotation/bot_rotation_strategies.sql` is stale.
  - `slice-rules.ts` "gm: no item": the selftest reads the running session's item-887 brief.
