# Harandar rift quests: two staged bots at Zygor step 83

Stage: `i2101.stage` (Mirel guid 95, Aldric guid 96, level 84, not grouped). Times PST, 2026-12-23.

## Final window: pass (binary 059c6c91c7b1, `event-rows-final.txt`)

Before the stage: goal `none` and `.bots quest <bot> remove 86862` and `86865`, the quests an earlier window had left
rewarded. No GM line after the stage.

| observable | Mirel | Aldric |
|---|---|---|
| 86860 objectives done (step 83) | 15:25:35 | 15:25:03 |
| 86860 turned in at 237284 (step 84) | 15:25:56 | 15:25:25 |
| 237658 killed (step 85) | 15:27:15, after its respawn | 15:25:52 |
| 527509 looted in the cave (step 86) | 15:27:27 | 15:25:56 |
| 86862 turned in at 237284 (step 87) | 15:27:50 | 15:26:17 |

No `step_timeout`, `mechanic_skip`, `objective_unhandled` or failed step for either bot; no `DBErrors.log` line names the
entries, the guids or the spell link. Objective 461914 (optional) and the spell link are not exercised: neither bot used
item 239131.

## Earlier windows

1. World SQL only (`event-rows.txt`): the bar fills, then both bots stop at step 84 with `hop_failed`: the point at the
   cave's mouth resolves to z 4436.4, the shell of the sky. The terrain has a hole there (`.bots floors`: grid height
   -100000, floors 4436.45, 4370.70, 724.57, 724.02, 702.00), so `BotSteer::NextSurfaceDown` found neither a model
   surface within 500 yd nor terrain, and the listing ended at the shell (`navmesh-floors.txt`).
2. With the full-depth search over a hole: both walk into the cave and turn 86860 in; Aldric turns 86862 in; Mirel gets
   one `step_timeout` at step 85, as 237658 had a 300 s respawn and the step's budget is 240 s. The respawn is 60 s, an
   estimate: the reference core has the creature in a quest phase.
3. With the 60 s respawn: Mirel passes; Aldric skipped 86862, left rewarded by window 2.

## Outside the window

Step 91 (94677, Ruia's Storage) fails with `hop_failed`: the point resolves to the terrain at 1284.43 under the
building's floor at 1290.05. The terrain has no hole there, so `NextSurfaceDown` answers it as before this change.
