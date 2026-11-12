# Item 931 - BotSteer air leg for a flying bot

Slice `slice-i931`, branch `slice/slice-i931`, fix commit `3b3ab3f953`. Bot Halsey (guid 9, level 14, map 0),
staged with `.bots place Halsey 0 -8853 -2540 137` + `.bots moveto ... fly` / `steer` / `walk` as the brief's
Staging block names; the worldserver was restarted between fly runs. Ground z at (-9200, -2400):
`.bots walkprobe Halsey -9200 -2400 160` -> `grid=100.88 vmap=-200000.00 height=100.88`.

## Result per case (fixed build; numbers from `cases.sql` over the archived events DB, output `cases.txt`)

| case | result event | outcome | final z (target) | legs_81 | below_ground | solid_hit | blocked | air legs / issued | first leg flying, z |
|---|---|---|---|---|---|---|---|---|---|
| 1 air target, build `1987346573d4+` (same source, pre-commit) | 1868 | arrived | 230.0 (230) | 0 | 0 | 0 | 0 | 5/5 | 1, 230.9 |
| 1 air target, `3b3ab3f953` | 5363 | arrived | 230.0 (230) | 0 | 0 | 0 | 0 | 3/3 | 1, 279.3 |
| 2a airborne -> ground | 2065 | arrived | 101.51 (100.88) | 0 | 0 | 0 | 0 | 3/3 | 1, 287.5 |
| 2b near the ground (i913 shape) | 3911 | arrived | 101.17 (100.88) | 0 | 0 | 0 | 0 | 5/5 (1 `air_cruise`) | 1, 66.6 |
| 2b, later start | 2776 | arrived | 101.18 (100.88) | 0 | 0 | 0 | 0 | 6/6 (1 `air_cruise`) | 1, 98.6 |
| 3 ground walk | 5099 | arrived | 56.78 (56.8) | 0 | 5 | 0 | 0 | 0/9 | 0, 131.6 |

Baseline (slice-i913 r2, `stacks/evidence-archive-2026-11-04/docs/evidence/item-913/bots-events-r2.sqlite`, md5
675642fc8a47b6359793897359239c67): case 1/2 shape - 8002 `steer.blocked` tries all `:8:`, 8014 path_type 81
`flying=1`, result 8032 `arrived` z 99.6 for target z 230, `below_ground 3`, `below_ground_81 3`, `solid_hit 2`,
`legs_81 1`. Case 3 baseline: item 913's fixed tip, result 9328: 14 legs, 0 path-81, below_ground 5.

Case 3's five `below_ground` hits (5029, 5063-5069) are all on navmesh legs (path_type 1, `flying=0`), the
same count as item 913's tip. The result row's `legs 6` undercounts: the run replaced a holding `walk` job to
another target, and `StartMoveTo` subtracts that job's 3 legs (`job.Base`); the events show 9 legs.

Each landing air leg cleared FLYING when its spline finished (`Travel.steer.air_land cleared=1`: 2068, 2778,
3913) and the bot's next leg was a navmesh ground leg with `flying=0` (2070, 2781, 3916).

## Live verification plan (`vplan.sql`, output `vplan.txt`)
`vplan1|1`, `vplan2|0`, `vplan3|0` on the last run (9); over all fixed runs 2..9: 3833 steer legs, 0 flying
NOT_USING_PATH legs, 0 flying blocked without an `air` try, 45 air legs, 5 landings that cleared FLYING.

## Staging notes
- The bot's own goal (a routed trip toward (-9615.7, -1825.9)) launches a `TryFlyTo` flight on the tick after
  `.bots place` and after a moveto ends. In runs 3 and 9 the `fly` moveto therefore started already airborne on
  that goal flight (its own `launched` row did not appear: TryFlyTo keeps the running leg); the steer cases
  still began with `flying=1`.
- Case 2b: the steer was sent while the `fly` moveto's flight was descending (a `wait --console` on the position);
  it reached the server just after the result, at (-9373.0, -2089.9, 66.6) `flying=1`, the i913 shape.
- Case 3: a `walk` sent after `.bots place` lost the race to the goal's flight twice (starts `flying=1`, 10 air
  legs). The counted run kept a moveto job owning the bot's update across the place: a grounded holding `walk` job
  (start 4757 `flying=0`), then `.bots place` and the case 3 `walk` sent together; its first leg 4798 is
  `flying=0` at the start point.
- Halsey died once to Redridge mobs on its own goal between runs (4670), not during a counted case.

Raw windows: `RAW-WINDOWS.md`.
