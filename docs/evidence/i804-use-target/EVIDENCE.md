# Item 804 - a `use` row casts its item on the creature it names

Slice `slice-804`, binary `fd5317f538` (`./stack.sh status slice-804`: `TrinityCore rev. fd5317f538ad ... (slice/slice-804 branch)`).

## Setup
- Routes compiled and imported into the slice characters DB only:
  `DB_CONTAINER=wow-slice-804-db GUIDE_OUT=<slice>/guide-routes tools/guide-compiler/import-routes.sh --compile`
  -> `target-less use rows by item spell conditions: conditions=215, conditions_ambiguous=241, no_conditions=4897`
  (raw: `import-routes-compile.log`, RAW-WINDOWS.md).
- `Logger.spells.cast=3,Server` is already in the slice `configs/worldserver.conf` (line 4199).
- Staging (console, 2026-10-31T05:02:53Z): `.bots problems fix 26257 objective_no_credit`,
  `.bots quest Gerrick remove 26257`, `.bots quest Gerrick add 26257`, `.bots teleport Gerrick creature 42381`
  (-> (-10176.1, 1338.7, 38.0), spawn 275554, the Moest Farm golems), `.bots guide stage Gerrick 34`.
  Gerrick: Alliance (race 1) warrior, level 14.

## Result (`observe slice-804 check --since-boot docs/evidence/i804-use-target/acceptance.check`): 10 passed, 0 failed
- Row 34 `npc_id` = 42381.
- `spells.cast GO caster=Gerrick spell=79436 target=Overloaded Harvest Golem`; 0 `spells.cast FAIL ... spell=79436 result=13`.
- `Bot 'Gerrick' used quest item 57954 (spell 79436) on the step's creature 'Overloaded Harvest Golem' (entry 42381, 0.2 yd) for quest 26257`
  then `bound step complete: ... step 77 (use, quest 26257/1)` (objective 1, 42601, credited).
- Seated on 42601: 6 x `cast vehicle spell 79425 from 'Overloaded Harvest Golem' (entry 42601) at 'Energized Harvest Reaper' (entry 42342, 0.0-1.7 yd) ... : cast`
  (plus 79430 Rocket Boost), 0 refused.
- Step 35 (`kill` 25 Energized Harvest Reaper) `done` in 44095 ms (bot-events); 26257 turned in after the
  `talk` Farmer Saldean 233 step (bot-events step 79 npc 233 done, step 80 `turnin` done 2 ms later):
  `Bot 'Gerrick' turned in quest 26257 (quest level 15, bot level 15, 2100 xp)` - the core rewards only a
  complete quest, so objective 2 stood at 25/25.
- 0 `quest 26257, reason objective_no_credit`, 0 `bot_stopped` rows for 26257.

## Observed, not fixed
- Step 36 (`talk` Farmer Saldean, 243 yd away) failed once with `step_timeout` (interaction budget 30000 ms)
  while the bot rode the golem out of area 918 (DriveControlledVehicle's point-drive does not refresh the step
  budget; the golem's script despawns it outside The Moest Farm); the retry succeeded 91 s later.
