# Item 666 run 3 - mana rest staging (rows 2-3) and the travelling counterfactual (step 7)

Times UTC, 2026-10-27. Bot Paul (mage 15, frost), slice-consum666b.

## Migration
`2026_10_26_02_characters_bot_rotation_drink_resting.sql` = render of tooling/consum666 955e68f (94 rows,
91 `resting and self_mana_pct < 60`); `updates` row RELEASED 2026-10-27 03:50:13.

## Pre-staging defect found
Paul was step-stopped on this slice (UpdateBot returns at `IsStepStopped`, BotQuestMgr.cpp:4306): after
`.bots guide stage` his layer never ran (`last ran 0 ms ago`, `block ''`). `.bots resume Paul` cleared it.
The brief's step 1 needs `.bots resume <bot>` before staging.

## Row 2 - three staging attempts, all failed (row stopped per brief step 4)
1. stage 7 then `.bots teleport Paul -9721.5 1024.5` (the brief's point):
   `target 'Paul': situation objective_area (score 0.11, step 15, since 7 s), block 'lowest_health_in_reach'`
   He was pulled by the scout camp around the point (Riverpaw Scouts 26-27 yd from the hunt point on all
   sides, BotTargetMgr hint point (-9709, 1020) = spawn 276305). When I set mana (03:53:55) he was
   `situation travelling (score 0.00, step 15, since 4 s), block 'avoid_unless_caught'`. 120 s: no rest.
2. stage 7 then `.bots teleport Paul -9740 965` (63 yd from the point, 36 yd from the nearest scout):
   `situation travelling (score 0.00, step 15, since 52 s) ... point (-9709, 1020) 184 yd`.
   Cause: a staged step farther than the arrive radius from the bot opens a routed trip
   (`Travel.plan.planned` from (-9740,965) to the point, 3 hops, 418 yd, around the ridge), and
   RunTargetLayer runs with `step = nullptr` while `RouteTravelActive` (BotQuestMgr.cpp:4432), so
   UpdateSituation gets no ObjectiveLeg and the bot is `travelling`. Outside the arrive radius the
   objective_area situation cannot be staged by teleport.
3. teleport onto the point (-9709.2 1019.9), stage 7, `.bots set Paul power 0 420` at once (03:57:48):
   `situation travelling (score 0.34, step 15, since 13 s) ... point (-9709, 1020) 64 yd` (the read is
   before the layer saw the teleport), then
   03:58:26 `objective_area engage Riverpaw Scout lowest_health_in_reach:17`, 03:58:27 `...:7` - the
   scouts aggro him on the point before a rest decision. 110 s: no `rest ended`.
Conclusion: the hunt point of step 7 is inside the scout camp; there is no spot that is both inside the
arrive radius (no routed trip -> objective_area) and out of scout aggro. Not a code defect in the rest
rule (no decision ever reached it with 0 attackers in objective_area at < 60 % mana).

## Row 3 - not run
Same staging as row 2; stopped with it. The characters-DB drink deletion was not done.

## Step 7 - PASS
04:01:09 `.bots set Paul power 0 420` while
`target 'Paul': situation travelling (score 0.00, step 24, since 152 s), block 'avoid_unless_caught'`
(Paul carries 159 x10, 1645 x8). `observe wait --grep "Bot 'Paul' consumable used: drink" --timeout 60`:
`timeout after 60s: ... matched 0/1`. No drink while travelling (the 955e68f `resting` gate).

## Acceptance (acceptance-run3.check, --since-boot)
FAIL 1 rest ended:.*held for mana, consumed drink (0)
FAIL 2 rest ended:.*held for mana, consumed - (0)
PASS 3 Paul consumable used: drink == 0
PASS 4 ASSERT|Crash == 0
PASS 5 rest mana 95 target rows == 3
PASS 6 resting drink ladders == 91
PASS 7 updates row for 2026_10_26_02 == 1
