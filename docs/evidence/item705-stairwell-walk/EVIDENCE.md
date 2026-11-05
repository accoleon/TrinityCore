# item 705 - Worgen Starter stairwell (roof -> street) under Bot.Steer.WalkValidator = 2

Slice `slice-i705`, branch `slice/slice-i705`. Code: `src/server/game/Bots/BotWalkValidator.{h,cpp}`,
`BotSteer.cpp` (walk_reject `seg_a*`/`seg_b*`), `BotCommands.cpp` (`.bots walkcheck ... trace`, `slides=`).
Bots: Wfwarr (warrior 1) / Wfmage (mage 8), race 22, created fresh in the slice; they quested to cursor 73 on
their own (28850 turned in at step 67, 14154 at step 71), so no GM quest staging was needed.

## Root cause (walkcheck trace / walkprobe)

1. **The navmesh chord clips the spiral's inner edge and the up-flight over the landing.** Refused segments
   (from `walk_reject seg_a -> seg_b`), each `head_hit` with `detail=1.88` (collision height - 0.15):
   `(-1753.70,1423.18,52.99)->(-1756.71,1420.55,52.28)`, `(-1752.48,1426.23,42.89)->(-1756.13,1424.58,40.61)`,
   `(-1753.55,1419.69,50.94)->(-1749.58,1420.16,48.49)`, `(-1752.74,1423.99,52.99)->(-1755.76,1421.38,52.48)`.
   Along the chord the probe from line+2.5 reads a sloped block 1.2 yd over the line (43.57 -> 42.93) with its
   underside 1.3-1.7 yd under it (41.01 -> 40.08); at 0.5 yd lateral offset outward the tread is clean
   (`off=-0.5 top=41.93 under=41.93`, line 42.03) and 1.0 yd inward is the stairwell void (z 23.02). At the
   landing the up-flight (top 54.34 -> 52.89) sits over the down-flight (51.36), the landing (52.74) 1.0 yd
   to the side. The descend probe (walker + 0.5) starts inside that block, reads its underside as the next
   tread, and the head ray from the upper tread crosses the block. A player walks the tread beside the edge.
2. **The descend probe misreads a rising ramp as a fall.** `(-1793.02,1435.57,20.15)->(-1789.07,1436.21,21.19)`:
   the walker stands on 20.73, the line dips to 20.41, the probe from 21.23 misses the 21.41 tread and reads
   18.66: `FAIL fall ... detail=2.08` (315 refusals of Wfwarr at cursor 80 on the unfixed build).

## Fix

- A refused fine sample is judged again 0.5 yd, then 1.0 yd to either side of the line (`SLIDE_STEP_YD`,
  `SLIDE_MAX_YD`); a point that passes every check is walked and the walk returns to the line from it.
- A descend probe that reads a drop re-probes from one step-up over the walker and takes that surface when it
  lies within one step-up and closer to the line.

## Results

- Replays of all five refused segments: `verdict=ok` (`slides=1/2/4/2/0`), `key-lines.txt`.
- Fixed build, Wfmage from the roof `(-1692.5,1449.4,52.3)`: `trip_close arrived` to (-1767.06,1352.52,19.92)
  in 66373 ms, then `turned_in` step 74 (24930) and 76 (26129); trip 2 to (-1790.57,1437.83) arrived.
  Positions on the way down: 52.3 -> 38.2 at (-1757.2,1418.7) -> 23.2 -> 19.8 (`telemetry-lines.txt`; legs are
  sparse events, not per-steer samples).
- Fixed boot: 0 `head_hit`, 0 refusals inside x [-1760,-1748] y [1415,1430], 0 `walk_escape` for Wf*.
  Earlier boots (28e988037735, the trace-only build, two intermediate fix builds): `head_hit` 28 (all 28 in the stairwell), `step_up` 14, `fall` 852, two `walk_escape`
  per bot; Wfmage `hop_failed` twice "walk hop 1/1 'walk' to (-1767, 1353, 20) made no progress for 45 s".
  Wfwarr passed step 73 on the unfixed build only through its one-time `walk_escape` (head_hit, segment 23).
- item 914 regression: Galthis `(10999,951,1335)->(11039.1,948.6,1231.5)` `verdict=below_ground`; Sarsam cave
  `(10901,917,1445)->(10945,924,1341)` `verdict=no_ground` (also with `drop`).
- Non-Worgen straight legs: Elrond map 1481 `(538,2360,-358)->(593,2433,-72)` `step_up` at (539.2,2361.6), ray
  hit (539.3,2361.3,-353.6) 1.64 yd over the ground, the line rising 286 yd over 91 yd: true. Yves map 0
  `(-11070,537,28)->(-11128,568,32)` `below_ground` at (-11077.1,540.8) ground 31.1 line 28.5: the straight
  line runs under rising terrain: true. Both are trip endpoints, not the navmesh legs that stopped live.
- Cost (`WALKSTATS`, 3 bots, 736 s, includes the cursor-80 refusal storm): p50 17.3 us, p99 195.6 us,
  max 834.6 us, core 0.09 %.

## Next head (cursor 80, step 26 turn-in 14159 at Josiah Avery (-1813.55,1428.41) in the cellar)

816 `below_ground` (Wfwarr 534, Wfmage 282) on `(-1789.07,1436.21,21.19)->(-1789.68,1432.26,16.94)`: the
walker stands on a GameObject floor (`go=21.26 -> 22.12`) over the cellar stairs (vmap 20.65 -> 18.87, the
line). Two `Cellar Door` doors at (-1790,1435.5,21.7): guid 235509 entry 195430 state 0 PhaseGroup 379, and
guid 235538 entry 195621 state 1 (closed) PhaseId 170. The closed door's collision covers the stairs; a phase or
door-state question, not a walk rule.
