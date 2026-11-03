# Quest 28715 click step on the fixed compiler's routes (slice i854)

Routes compiled by main's `tools/guide-compiler/compile_guides.py` (f77f646) into a scratch dir, imported
into the slice characters DB only (`DB_CONTAINER=wow-i854-db`), slice worldserver restarted.

Compile: `gameobject index: 83022 entries`;
`click lines: 5229 steps (by id 5051, by display id 92, by name 86, unchecked 0), 669 stale id(s) and 7602 line(s) without one`.

Oracle: `bot_guide_step` id 10396 (quest 28715, click) gameobject_id = 195074; world 195074 displayId 323
"Melithar's Stolen Bags", type 3 (chest), Data1 (chestLoot) 0, Data30 (chestPersonalLoot) 27260;
`gameobject_questitem` 195074 -> 46700.

Bot Galthis (guid 32, Night Elf, level 3), staged 00:33:22 UTC 2026-11-03:
`.bots quest Galthis remove 28715`, `reward 28713`, `add 28715` (status 3),
`.bots teleport Galthis 10328.6 824.7 1326.4 1`,
`.bots guide stage Galthis 5 Leveling Guides\Starter Guides\Night Elf Starter` (step_order 5, index 10).

Result: the routing fix holds (the bot reaches and clicks 195074; 0 `objective_unreachable`), but the click
credits nothing: 1429 lines `clicked gameobject 'Melithar's Stolen Bags' (entry 195074) (no objective of
quest 28715 credited by it)`, 0 loot lines, objective 0 never written; `bot_stopped` at 00:39:47
`objective_no_credit` / `objective total 0 after 180000 ms in place` (bot_stopped.txt).
`acceptance.check`: 3 PASS, 2 FAIL (rows 3 and 4).

Hypothesis (not patched, per brief): the click step's fall-through in `BotQuestMgr.cpp` (~12733-12743)
calls `go->Use(bot)` and advances without taking the loot. For a chest whose quest item comes from
`chestPersonalLoot`, `Use` only generates and sends the loot; `BotLootMgr.cpp` (~150-170) is the path that
Uses then `StoreLootView`s it. Neither `CreditGameObjectObjective` (GAMEOBJECT objective) nor
`CreditGameObjectDeliveredObjective` (MONSTER) covers an ITEM objective delivered by chest loot.

## Fix run (slice i854, commits 56a265435c + b84e56e675)

`DoClick` now loots a chest whose loot holds an unfilled ITEM objective of the step's quest
(`LootQuestGameObject`), holds while the objective is short, advances (with DoKill's `completed objectives`
line) on the loot that completes the quest, and advances without the plain `Use` when every such objective
is already full. Other clicks keep the old fall-through.

Routes: main's compiler (0c02ff0) into a scratch dir, imported into `wow-i854-db` only. Compile printed
`gameobject index: 83022 entries`, `chest loot index: 2300 chests`, `1117 chest click(s) left unbound`.
Oracle: 10396 click 195074 quest 28715 bound 0; 10069 click 201705 quest 24492 bound 1.

Target A: Galthis (guid 32) staged as in the prior run at 02:31 UTC. 5 loots of 195074 for 46700, `completed
objectives for quest 28715`, turned in 54 s after staging; telemetry attempt 35 (click 28715) `done`. 10 min
window: 0 `objective_unreachable|objective_no_credit`, 0 old fall-through lines.

Target B: Berniy (guid 24, Dwarf; a Night Elf leaves the race-3 Dwarf Starter guide and abandons 24492)
put outside the pool cap with `.bots mode Berniy staged`, then `.bots quest Berniy reward 24491`, `add 24492`,
`.bots teleport Berniy -6110.0 375.0 395.5 0`, `.bots guide stage Berniy 45 ...Dwarf Starter` at 02:47 UTC.
One loot of 201705 for 49755, objective 1 data 1 after `saveall`, bound step 89 complete.
The next step (90, `collect 57541 |q 24492/2`, Zygor's wrong item) stops `no_drop_source` (bot_stopped.txt):
a route-data defect outside this change.

`acceptance.check` -> `acceptance.out`: 15 passed, 0 failed.
