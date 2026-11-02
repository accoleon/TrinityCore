# Item 820 - accept step steer-back (A) and TryFlyTo shared leg (B)

Slice i820, bot Barthilas (guid 23, Alliance paladin, level 14).

## A - quest 45 (Elwynn Forest (1-70) step_order 47, index 111)
Brief staging on the unfixed build (076a0a520b): **no stall**. `A-baseline-events.txt` (slice
bots-events.sqlite): step 110 (turnin 37) done ms 27117 (event 111); step 111 (accept 45) open event 112,
done event 113 **ms 32**; every `Travel.steer.leg` is `caller=router` toward (-9336,-986); none goes to
(-9468,-1305). Bots.log: `accepted quest 45 from gameobject 'A half-eaten body' (entry 55 ...)`.
Per the brief, A stops here without a fix.

Hypothesis (code read, not reproduced): `DoAccept` (BotQuestMgr.cpp ~8926) uses `state.LastInteractNpcId`
when the accept row has no npc_id (row 23314 accept 45: npc_id NULL). Quest 45 has no
creature_queststarter (only gameobject_queststarter 55), so `npcIsGuess` is true, but
`FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE=400)` still finds Marshal Patterson (42256, set as
LastInteractNpcId by step_order 46's `talk` row 23309) 345 yd away, and the found-but-out-of-range branch
`MoveTo`s the npc - before the gameobject source is tried. Staging at step_order 47 skips the step-46 talk,
so LastInteractNpcId is not 42256 and the path is not reached; a relog clears it (live relog_resume `done`).

## B - TryFlyTo
Unfixed: 23 `TryFlyTo leg (0,0)`, 0 `travelling by air`, 1 `accepted quest 176` (GO 68 at (-9668,683)).
Fixed: 22 `TryFlyTo target (...) leg (0,0)`, 0 `kept the in-air leg`, 0 `travelling by air`, 1 accept.
Fly.Enable=0: 0 TryFlyTo, 0 air, 1 accept. Every call had a short router-leg target, so no flight
launched and no second caller fired: the thrash is not reproduced; the fix stands on its code path.

## Rev 2

### A - root cause reproduced
Rev 1's staging rewarded 26152/123. `IsStepSatisfied` (BotQuestMgr.cpp:5516) treats a `talk` leg as done when
its group's quest is rewarded, so `SkipSatisfiedSteps` skipped the Patterson talk (row 23309) with the turn-ins
(`cursor skipped n:3 now_at 109`). The only writers of `LastInteractNpcId` reachable here are the `talk` leg
(BotQuestMgr.cpp:5123, `DoBoundTalk` 6960); `DoAccept`'s creature path (accept 147 at Patterson) does not set
it. Rev 1's run and this run's first try (accept 147 done, step 111 done ms 33) therefore never held 42256.

Staging with 26152 and 123 **added and completed** (not rewarded) runs the talk leg (event 264, step 106).
`rev2-A-baseline-counterfactual-events.txt`, binary 076a0a520b:
- step 111 (accept 45) open event 303; event 304 `steer leg caller=quest dst (-9468.15,-1305.78)` at +0 ms,
  314 at +16608 ms (arrived), 315 `steer fall`; no `done` 70 s after the open (bot standing at Patterson).
- counterfactual: `.bots logout` (event 316, parked), `.bots login` (334/335), cursor resumed at 110, skipped
  to 111 (open 339), router legs to (-9336,-986), `done` event 370 **ms 33049**; Bots.log
  `accepted quest 45 from gameobject 'A half-eaten body' (entry 55, quest level 15, bot level 15)`.

### A - fixed (cd79a10e3b)
`rev2-A-fixed-events.txt`: talk 106 done (452/455, and 712/714), turn-ins 26152/123, accept 147, turn-in 37,
then step 111 open 496 -> done 497 **ms 32**, and open 754 -> done 755 **ms 0** on the final HEAD binary.
Quest-caller steers to (-9468,-1305) after the accept open: 0. Bots.log since the final boot:
`Barthilas' accepted quest 45 from gameobject 'A half-eaten body' (entry 55` count 2.

### B - kept in-air leg (`rev2-B-keptleg-lines.txt`)
Build cd79a10e3b+ with BotQuestMgr.cpp checked out at 1982500e0f (B without A), same staging. A flight leg
to Patterson (-9468,-1306) launched; while it flew, a second caller with target (-9336,-986) logged
`TryFlyTo target (-9336,-986) kept the in-air leg (-9468,-1306)` and the leg ended with one
`landed at -9468,-1306,44 (0 yd from the target)`. The reverse leg to (-9336,-986) gave `kept the in-air
leg (-9336,-986)` for target (-9468,-1306) calls and one `landed at -9336,-986,67`. Archived window totals
(grep -c on the archived Bots.log): 2 `target (-9336,-986) kept the in-air leg (-9468,-1306)`,
40 `target (-9468,-1306) kept the in-air leg (-9336,-986)`, 3 `landed at` (one per launched leg).
On 076a0a520b (no B) the same window shows the leg re-armed and reset to `(0,0)` between ticks
(164 `leg (-9468,-1306)`, 151 `leg (0,0)` lines).

### vplan note
vplan steps 9/10 select the newest step `open` with `quest_id=45`. That is the turn-in step 114 (also quest
45), not the accept step 111, so step 9 can read the turn-in's `ms` and step 10 misses the accept window.
Adding `json_extract(payload,'$.action')='accept'` gives the accept step: 0 ms and 0 steers on the final run.
Live staging that leaves 26152/123 rewarded skips the talk leg and passes on an unfixed build too.
