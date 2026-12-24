# Item 2110: guide `cast` rows with an Opening spell

`BotQuestMgr::OpenStepObject` (BotQuestMgrUse.cpp) opens the object at the step's point with the bot's lock spell of
the step spell's lock type, or skips the step.

Stage files: `open-lock.stage` (no object at the point: Nolvera; chest: Corvane; Bastelin holds no quest, so its route
passes over the `cast` row and it measures nothing) and `open-lock-goober.stage` (goober: Dravelin).

Command:

    sqlite3 -readonly -separator ' | ' stacks/active/i2110/logs/worldserver/bots-events.sqlite "SELECT e.id, time(e.t/1000,'unixepoch') utc, b.name, e.feature||'.'||e.type, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE (b.name='Nolvera' AND e.id IN (2774,3191,3192,3202)) OR (b.name='Corvane' AND e.id IN (2780,3193,3194,3214,3215,3216,3218,3279,3280)) OR (b.name='Dravelin' AND e.id IN (4001,5555,5556,5562,5563,5566)) OR (b.name='Corvane' AND e.feature='quest' AND e.type='objective' AND e.payload LIKE '%211415%') ORDER BY e.id"

```
2774 | 03:42:45 | Nolvera | step.open | {"guide":"RestedXP Midnight\\bd) Highmountain Speedrun Midnight 1 (A) 2","step":201,"zygor_step":115,"action":"cast","quest_id":0,"objective":-1,"npc_id":0,"npc_name":"","gameobject_id":0,"item_id":0,"from_step":-1,"step_map":1220,"step_x":4072.840087890625,"step_y":4359.06005859375}
2780 | 03:42:45 | Corvane | step.open | {"guide":"RestedXP War Within Loremaster\\af) The Wormlands (A)","step":17,"zygor_step":13,"action":"cast","quest_id":0,"objective":-1,"npc_id":0,"npc_name":"","gameobject_id":0,"item_id":0,"from_step":-1,"step_map":2601,"step_x":-196.0030059814453,"step_y":-330.5010070800781}
3191 | 03:44:19 | Nolvera | interact.cast | {"step":201,"entry":3365,"guid":"0000000000000000","quest":0,"result":"skipped","spell":3365,"reason":"open spell 3365: no object to open at the step's point"}
3192 | 03:44:19 | Nolvera | step.done | {"guide":"RestedXP Midnight\\bd) Highmountain Speedrun Midnight 1 (A) 2","step":201,"zygor_step":115,"ms":93651}
3193 | 03:44:19 | Corvane | interact.cast | {"step":17,"entry":414113,"guid":"GameObject-0-1-2601-0-414113-0000000011","quest":0,"result":"cast","spell":6477,"step_spell":6477,"gameobject":414113,"cast_result":0,"try":1}
3194 | 03:44:19 | Corvane | interact.use | {"step":17,"entry":414113,"guid":"GameObject-0-1-2601-0-414113-0000000011","gameobject":414113,"quest":0,"result":"report_use"}
3202 | 03:44:19 | Nolvera | step.open | {"guide":"RestedXP Midnight\\bd) Highmountain Speedrun Midnight 1 (A) 2","step":202,"zygor_step":116,"action":"kill","quest_id":38909,"objective":2,"npc_id":95078,"npc_name":"Highmountain Shaman","gameobject_id":0,"item_id":0,"from_step":201,"step_map":1220,"step_x":4082.889892578125,"step_y":4385.64990234375,"alive_within_reach":[{"entry":95078,"alive":1}],"reach_yd":45,"phase
3214 | 03:44:20 | Corvane | loot.looted | {"from":"gameobject","entry":414113,"guid":17,"name":"Sivstone Deposit","quest":0,"via":"lock_key","outcome":"go state 1 lock 899 loot state 2, loot LootObject-0-1-2601-0-0-0000000001 holds 1 item(s), gold 0: 211415x4; stored: took 1 left 1"}
3215 | 03:44:20 | Corvane | interact.cast | {"step":17,"entry":414113,"guid":"GameObject-0-1-2601-0-414113-0000000011","quest":0,"result":"opened","spell":6477,"gameobject":414113,"outcome":"go state 1 lock 899 loot state 2, loot LootObject-0-1-2601-0-0-0000000001 holds 1 item(s), gold 0: 211415x4; stored: took 1 left 1"}
3216 | 03:44:20 | Corvane | step.done | {"guide":"RestedXP War Within Loremaster\\af) The Wormlands (A)","step":17,"zygor_step":13,"ms":94638}
3217 | 03:44:20 | Corvane | quest.objective | {"step":18,"quest":78902,"objective":445059,"objective_type":1,"object":211415,"from":0,"to":4,"required":25}
3218 | 03:44:20 | Corvane | step.open | {"guide":"RestedXP War Within Loremaster\\af) The Wormlands (A)","step":18,"zygor_step":14,"action":"cast","quest_id":0,"objective":-1,"npc_id":0,"npc_name":"","gameobject_id":0,"item_id":0,"from_step":17,"step_map":2601,"step_x":-180.40499877929688,"step_y":-300.2239990234375}
3279 | 03:44:24 | Corvane | interact.cast | {"step":18,"entry":6477,"guid":"0000000000000000","quest":0,"result":"skipped","spell":6477,"reason":"open spell 6477: no object to open at the step's point"}
3280 | 03:44:24 | Corvane | step.done | {"guide":"RestedXP War Within Loremaster\\af) The Wormlands (A)","step":18,"zygor_step":14,"ms":4555}
3440 | 03:44:48 | Corvane | quest.objective | {"step":23,"quest":78902,"objective":445059,"objective_type":1,"object":211415,"from":4,"to":8,"required":25}
4001 | 03:45:34 | Dravelin | step.open | {"guide":"RestedXP Speed Leveling\\a) Behind Closed Doors","step":103,"zygor_step":86,"action":"cast","quest_id":0,"objective":-1,"npc_id":0,"npc_name":"","gameobject_id":0,"item_id":0,"from_step":-1,"step_map":2552,"step_x":3206.6201171875,"step_y":-2706.389892578125}
5555 | 03:47:07 | Dravelin | interact.cast | {"step":103,"entry":429561,"guid":"GameObject-0-1-2552-0-429561-0000000016","quest":0,"result":"cast","spell":3365,"step_spell":3365,"gameobject":429561,"cast_result":0,"try":1}
5556 | 03:47:07 | Dravelin | interact.use | {"step":103,"entry":429561,"guid":"GameObject-0-1-2552-0-429561-0000000016","gameobject":429561,"quest":0,"result":"report_use"}
5562 | 03:47:08 | Dravelin | interact.cast | {"step":103,"entry":429561,"guid":"GameObject-0-1-2552-0-429561-0000000016","quest":0,"result":"opened","spell":3365,"gameobject":429561,"outcome":"used"}
5563 | 03:47:08 | Dravelin | step.done | {"guide":"RestedXP Speed Leveling\\a) Behind Closed Doors","step":103,"zygor_step":86,"ms":94709}
5566 | 03:47:08 | Dravelin | step.open | {"guide":"RestedXP Speed Leveling\\a) Behind Closed Doors","step":104,"zygor_step":87,"action":"kill","quest_id":79529,"objective":4,"npc_id":220096,"npc_name":"Merrix","gameobject_id":0,"item_id":0,"from_step":103,"step_map":2552,"step_x":3221.60009765625,"step_y":-2701.139892578125,"alive_within_reach":[{"entry":220096,"alive":0}],"reach_yd":45,"phases":"22903,23314,23640,23
```

Rows of the four bots with `cast_step_failed`, a relog or stop event, or the drum 250903:

    sqlite3 -readonly stacks/active/i2110/logs/worldserver/bots-events.sqlite "SELECT count(*) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name IN ('Nolvera','Bastelin','Corvane','Dravelin') AND (e.payload LIKE '%cast_step_failed%' OR e.type LIKE '%relog%' OR e.type LIKE '%stop%' OR e.payload LIKE '%250903%')"

```
0
```

The count reads a relog from the event type only. One `step_relog` of these bots is in a payload: Corvane, row 6325
(03:47:50), after `step.failed` `step_kills_bot` at step 28 (`objective`; three deaths in the kill area), later than its
checked window and not a `cast` row. Nolvera's `credits_nothing` rows at step 202 follow from staging it past the row that
credits the quest's first objective.

Not exercised: an interrupted or refused cast (retry, then skip), the walk to the point, the close-in walk, a mounted
or flying arrival.
