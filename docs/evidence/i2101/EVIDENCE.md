# Harandar rift quests: two staged bots at Zygor step 83

Stage: `i2101.stage`. Binary rev 630466b63473; the branch adds world SQL only, applied by the updater on the
first boot, before the stage ran. Key event rows: `event-rows.txt` (Mirel guid 95, Aldric guid 96).

## Result: fail at step 84

- Step 83 passes for both: objective 462165 full (`objectives_done` Aldric 15:00:22, Mirel 14:59:15),
  86860 status complete.
- Step 84 stops both: the quest-less `walk` row (guide point -380.0, -1207.7) resolves to z 4436.4. Mirel
  `step.failed` `hop_failed` 15:01:20, Aldric 15:03:49, `then: stop`.
- Not run: the turn-in of 86860, the accept and turn-in of 86862, the kill of 237658, the loot of 527509.
- Objective 461914 not exercised: no event names spell 1227652 or 1237190.
- No death, no `mechanic_skip` for either bot. DBErrors.log: no line for the entries, guids or spell link.

## Cause (read in the code, not tested by a change)

`ProbeFloors` (BotGuideMgr.cpp) finds floors top-down and steps with `BotSteer::NextSurfaceDown`
(BotSteer.cpp), which searches 500 yd under each surface. At the step 84 point the navmesh holds floors at
702.5 and 4434.7 (`navmesh-floors.txt`), the cave floor and the shell of the sky, 3730 yd apart. The chain
ends at the shell, so `DropSkyShell` has no lower floor to keep. No `Guide.step.floor` row is logged for the
step, which fits a single probed floor.

## Kills (distinct creatures killed, from `Combat.damage.done` with `killed`)

| bot | 237681 | 237684 | 241646 | 241639 | other |
|---|---|---|---|---|---|
| Mirel | 2 | 2 | 2 | 0 | |
| Aldric | 4 | 2 | 1 | 1 | 237605 x2 |
