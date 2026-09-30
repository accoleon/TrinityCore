# Stormwind Stockade (map 34): `world_safe_locs` 3599 moved onto the instance's own corridor floor

Slice `entrancez245` — stack `stacks/entrancez245`, branch `slice/entrancez245`, worktree
`stacks/entrancez245/tree`, binary `TrinityCore rev. 16489982b995+` (slice branch, built from the
tree; the same source rev the live image runs). One live unguided 5-bot self-queued run of LFG
dungeon **12** (The Stockade, instance map **34**), twice: once with row 3599 untouched and once
after the migration, which was hand-applied into the slice's own `world` DB (the slice's tree SQL
is not on the updater path) and picked up by a worldserver restart (`ObjectMgr::LoadWorldSafeLocs`
runs at startup only).

Raw windows: `pre-fix-window.txt`, `post-fix-window.txt`. Full `Server.log` snapshots:
`stacks/entrancez245/evidence/{pre,post}-fix-run.log` (53 MB / 277 k lines, kept by `stack.sh rm`).

## What was asked, and what the measurement says

The defect as item 241 handed it over: the row's point "lands on a spot with no navmesh polygon",
proved by 784/784 probes taking "the `BuildPolyPath` branch reachable only when `startPoly` was not
found" (`PathGenerator.cpp:334/345/420`). The move of the row to the nearest spawn's floor was to fix
that.

**The premise does not survive the measurement, and the branch argument behind it is wrong:**

* A fresh `PathGenerator` (the pack probe constructs one per probe: `PathGenerator path(bot);`) has
  `_polyLength == 0`, so `startPolyFound`/`endPolyFound` - which are *membership in the previous
  path array*, not validity of the polygons - are both false by construction. `(!startPolyFound &&
  !endPolyFound)` is therefore what a **first** path always logs; it says nothing about the mesh.
  Neither does the run's `(!startPolyFound && !endPolyFound)` count (484 in the archived log).
* The branch that would mean "no polygon" is the earlier one, `startPoly == 0 || endPoly == 0`
  (line 182). It fires **7** times in the pre-fix window, and never for the entrance's own column.
* The entrance point's column **has** a polygon. A throwaway probe of the pathfinder's own two
  search boxes (`GetPolyByLocation`, the `{3,5,3}` then `{3,50,3}` extents, detour axes
  `(y,z,x)`) logged, on **every one of the 670 probes made from that column**:

  `++ MESHPROBE game=(56.68,0.62,-19.27) box=3x5x3 FOUND dist=0.374 closest_game=(56.68,0.62,-18.90)`

  So the mesh under the old row is 0.374 yd away, at z = **-18.90** - and the old row's z is
  -19.2691, i.e. the row sits 0.37 yd *below* its own floor, while the party physically stood at
  -18.5. A 0.37-yd slip is invisible to a `{3,5,3}` box, let alone the 50-yd vertical one.
* What actually fails is the **point-path build**, from the old start point:

  `++ PathGenerator::BuildPointPath FAILED! path sized 74 returned` (2991 in the pre-fix window)
  `++ BuildShortcut :: making shortcut`
  `Bot 'Trailbot' passes over 'Petty Criminal' (entry 46382): the pathfinder finds no walk from (56.7, 0.6, -19.3) to it`

  `FindSmoothPath` ends `return nsmoothPath < MAX_POINT_PATH_LENGTH ? DT_SUCCESS : DT_FAILURE;`
  with its own comment *"this is most likely a loop"*, so a walk that fills the 74-point budget
  returns `DT_FAILURE`; `BuildPolyPath` then `BuildShortcut()`s and the type becomes
  `PATHFIND_NOPATH`, which is what the probe reports as "no walk". The failing walk was observed
  reaching x ≈ 105 (48 yd in, near its target) before the budget ran out
  (`Cannot find height at position X: 105.0265 Y: 4.9085503 Z: -25.951038`).

## The state the run was put in (item 241's, verbatim recipe)

```
Logger.maps=3,Server
Logger.mmaps.tiles=1,Server
Logger.maps.mmaps=1,Server
Logger.bots=2,Console Server          # the run's DEBUG bot lines; the conf's own default
Bot.Dungeon.Enabled = 1
Bot.Dungeon.QueueWithoutPlayer = 1
Bot.Dungeon.DungeonId = 12
Bot.Dungeon.PartySize = 5
Bot.Dungeon.MaxPackSize = 3           # the archived cap: the defect is a *start point* effect
Bot.ChromieTime.Expansion = "cata"    # + `.bots chromietime <bot> cata` for all 5 (the conf half is
                                      #  skipped for a bot that already carries a timeline)
```

`bot_dungeon_guide` emptied by hand in the slice's `characters` DB: the guide-loaded run walks the
party away from the entrance (`0 no walk` in item 241's §5), and the unguided state is the one the
defect was measured in. `lfg_data` / `group_member` / `groups` cleared before the restart.

## A/B: the before/after pair

| | pre-fix (row 3599 = 56.6821, 0.62376, -19.2691) | post-fix (row 3599 = 66.8395, 0.820416, -22.9799) |
|---|---|---|
| the run's own entrance line | `its entrance (the point a wipe re-forms the party at) is (56.7, 0.6, -19.3)` | `its entrance (the point a wipe re-forms the party at) is (66.8, 0.8, -23.0)` |
| `finds no walk` lines | **659** | **0** |
| distinct from-coordinates | **1** — `(56.7, 0.6, -19.3)` | — (none) |
| `passes over … over MaxPackSize` (the cap, not a path) | - | 33, only that reason |
| pulls / kills in the window | 1 pull / 13 kills, then `holds the run: no fightable creature within 60 yd` and `wipe 1` re-forming at the entrance | 3 pulls / 18 kills, the puller working the first room |
| start polygon at the point's own column | `box=3x5x3 FOUND dist=0.374 closest_game=(56.68,0.62,-18.90)` | `box=3x5x3 FOUND dist=0.431 closest_game=(66.84,0.82,-22.55)` |
| window | 1 453 848 lines | 277 394 lines (run still in progress at the snapshot) |

**Verdict: the migration passes the operational accept (the pre-fix window shows the signature at
the entrance point, the post-fix window has none), but the mechanism it was authored for is
falsified - the old point already had a polygon, 0.374 yd away.** The honest reading of the pair is
therefore not "the missing polygon is now present" but "the *start point* of the path build moved":
from the old point the walk loops and exhausts its 74-point budget (`DT_FAILURE`), from the new one
it does not. `BuildPointPath FAILED! path sized 74 returned` still occurs in the post-fix window
(345, run-wide - the window also carries the bots' open-world questing traffic), so that loop is
**not** fixed by the row move; the entrance is merely no longer one of its trigger points.

## The replacement point

Row `3599` -> `(66.8395, 0.820416, -22.9799)`, the near spawn of creature `53488`
(`Summon Enabler Stalker`): 10.16 yd from the old point, the nearest same-map spawn
(`world.creature` guid 375809), on the floor the corridor's own creatures stand on - `46417`
Rifle Commander Coe at z -25.523, `46406` Stockade Rifleman at z -25.523, `46408`/`46405` at
z -26.44, all tile (31,31), the real 82 988-byte `0034_31_31.mmtile`. Measured afterwards on the
same pathfinder: `FOUND dist=0.431` - the spawn's own z sits 0.43 yd *below* its floor
(-22.55), i.e. the spawn z is the snapped ground, as expected.

Per-axis sweep (asked for by the main session): **not run, and moot as posed** - the mesh question
("the first offset on each axis where the mesh exists") is answered at offset **0**: the entrance
column answers `FOUND dist=0.374` on every probe. What changes between 0 and 10.16 yd is the path
*build* (the `FindSmoothPath` loop), not the mesh, and the first offset at which the build stops
looping was **not** bisected. The spawn oracle was kept: it is measured, it is the nearest spawn,
and it is the point the main session chose.

## Files

* migration: `sql/updates/world/master/2026_09_30_07_world_entrance_z_stockade.sql`
  (sorts above the applied stream's newest `2026_09_30_06`; unique in the tree and in
  `local_sql_fixes/world`)
* the diagnostic `MESHPROBE` log lines came from a throwaway edit to
  `PathGenerator::GetPolyByLocation` in this slice's tree, reverted before the commit - the
  committed branch carries the migration and this evidence, no code change
* the live stack was never touched: the row was written and read inside the slice's own `world`
  DB only
