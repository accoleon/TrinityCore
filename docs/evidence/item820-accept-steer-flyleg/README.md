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
