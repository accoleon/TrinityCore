# Item 705 run 7 - 14212 Sacrifices: Crowley's Horse ride

Slice `slice-i705`, branch `slice/slice-i705`. The builds in order: 19bf72ccd0 (bot code, migration held back),
8d436cbf7b (+ migration), 7af5e45db5 (+ click reach), 829b14a914 (+ ride budget), 351ea8a6c0 (+ seat guard).
Staging: `.bots create <n> 22 1`, `.bots mode <n> staged`, `.bots quest <n> reward` for the 24 quests the organic
Wgwarr had rewarded, `.bots quest <n> add 14212`, `.bots teleport <n> -1737.7 1655.1 20.6 654`,
`.bots guide stage <n> 36` (step_order 36 = index 99, shown as `Worgen Starter@100/426`).

## Root cause, confirmed on the slice
- Horse still: the counterfactual Wcfride (19bf72ccd0, no migration) cast all 22 torches from (-1736.4, 1655.9)
  and (-1737.8, 1653.5), which is node 1.
- Torch refusals: Throw Torch 67063 is aimed at a point (ImplicitTarget 8, TARGET_UNIT_DEST_AREA_ENTRY).
  Spell::InitExplicitTargets drops the unit, so Spell::CheckRange measures the exact distance to the point against
  45 yd, with no combat reach. The bot's `GetDistance` subtracts both reaches (about 3 yd), so a stalker "at 42.0 yd"
  was out of range. Boot 1 (pre-patch tip): 745 `refused, result 118`, 38 cast.

## Acceptance (raw counts in run7-lines.txt; positions in the archive's *-pos.txt)
1. The horse moves: PASS for nodes 10 and 20, FAIL for node 30. The 2D distance from the closest 1 s position
   sample to each node, for Wridetri: n10 7.4 yd, n20 1.3 yd, n27 5.6 yd. The rider died at node 27-28 and never
   reached n30. Counterfactual: node 1 for the whole ride.
2. One ride: FAIL on the final build. Wride (8d436cbf7b) made 1 click at 19:54:20Z and turned in at 19:56:41Z.
   Wridebis (7af5e45db5) made 1 click at 20:07:34Z and turned in at 20:09:28Z. But both left the horse at node 18,
   when the turn-in step's budget ran out (`step_timeout` -> `step_relog`), not by the node-33 eject. After the budget
   fix, Wridetri (829b14a914) rode to node 27, and Wridequat (351ea8a6c0) rode to node 16. Each was killed on the
   horse by Bloodfang Stalkers (7 attackers, level 5 at 100% hp), and the death ejected it.
3. Casts in range: PASS. All patched boots: 0 refused, 103 cast. The farthest exact distance was 38.8 yd.
4. Message: PASS. On 19bf72ccd0 with the migration held back, organic Wgwarr gave up with "objective total 10
   after 180000 ms; credit arrives but too slowly: objective 267253 (creature 35582) 10/30". The same bot on the
   pre-patch boot, at 19:40:22Z, had "... has no spawn anywhere ... so nothing can credit it". SAI check:
   `SaiCreditsCreature` (BotQuestMgr.cpp) reads `smart_scripts action_type = 33` once. Note: action 134 is
   INVOKER_CAST, not a credit.
5. Data: PASS. The `updates` row is there, and all 10 rows have `event_flags` 512 (run7-acceptance.check).

## Open: rider killed on the ride
Seat 5106 (flags 0x6010880b) has no PASSENGER_NOT_SELECTABLE bit, so the rider can be targeted. The stalkers
(faction 2179) run at speed_run 1.14286, the same as the horse, so they keep pace. The seat guard took away the
rider's melee, but 7 full-health stalkers still pulled Wridequat by proximity. The fix needs a data decision:
the path velocity of 35231 (`waypoint_path.Velocity` is NULL), the stalkers' reaction to a mounted rider, or
retail sniff data.
