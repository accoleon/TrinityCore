# Royal Coffers 375024 at step 550 of The Azure Span (Full Zone)

Read with: sqlite3 -readonly stacks/active/slice-i1592/logs/worldserver/bots-events.sqlite (telemetry of slice-i1592).

## Before the fix (binary 2b083e9c820b + loot.empty reason), bot Coffertest guid 91

```
2026-12-08 10:51:23|Items.loot.empty|{"entry":375024,"guid":4,"item":189126}
2026-12-08 10:51:23|Items.loot.skip|{"why":"emptied","entry":375024,"guid":4}
2026-12-08 10:52:25|Items.loot.empty|{"entry":375024,"guid":4,"item":189126,"why":"not_openable loot_state 1"}
2026-12-08 10:52:25|Items.loot.skip|{"why":"emptied","entry":375024,"guid":4}
(after the 5d5c90f847 fix build, same bot) 2026-12-08 10:57:21|Items.loot.looted|{"from":"gameobject","entry":375024,"guid":4,"name":"Royal Coffers","quest":65302,"item":189126,"via":"loot_view"}
```

PlayerCondition 94612 (gameobject_template 375024 Data17, chest conditionID1): ItemID1 188959 ItemCount1 1, 'You don't have a key for this chest.' Objective 422731 (item 188959) has Flags2 1 (QUEST_BOUND_ITEM): the key is held by the objective counter, never in the bags.

## After the fix (5d5c90f847), fresh bot Coffertestb guid 92, staged per the task's Staging block

```
2026-12-08 10:59:43|Items.loot.looted|{"from":"gameobject","entry":375513,"guid":11,"name":"Royal Key","quest":65302,"item":188959,"via":"loot_view"}
2026-12-08 10:59:43|Guide.quest.objective|{"step":548,"quest":65302,"objective":422731,"objective_type":1,"object":188959,"from":0,"to":1,"required":1}
2026-12-08 10:59:43|Items.loot.skip|{"why":"despawned_for_bot","entry":375513,"guid":11}
2026-12-08 10:59:43|Guide.step.done|{"guide":"Leveling Guides\\Dragonflight (10-70)\\Full Zones (Story + Side Quests)\\The Azure Span (Full Zone)","step":548,"zygor_step":295,"ms":254,"why":"item_objectives_full"}
2026-12-08 11:02:57|Items.loot.looted|{"from":"gameobject","entry":375024,"guid":4,"name":"Royal Coffers","quest":65302,"item":189126,"via":"loot_view"}
2026-12-08 11:02:58|Guide.quest.objective|{"step":550,"quest":65302,"objective":422740,"objective_type":1,"object":189126,"from":0,"to":1,"required":1}
2026-12-08 11:02:58|Guide.step.done|{"guide":"Leveling Guides\\Dragonflight (10-70)\\Full Zones (Story + Side Quests)\\The Azure Span (Full Zone)","step":550,"zygor_step":296,"ms":194405}
```
