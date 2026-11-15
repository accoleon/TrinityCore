# item 1002 re-run (slice-i1002, bot Jayson guid 18, Alliance level 30)
Credit via SMART_ACTION_INVOKER_CAST (85) of spell 89694 (cast flag 2, target 7). Action 11 was tried first: spell 89694 has a second KILL_CREDIT effect (SpellEffect 102096, ImplicitTarget1 1 = caster), which SmartScriptMgr.cpp:1783 logs as "has invalid target for this Action" in DBErrors; action 85 has no such check. Action 33 logs the killcredit-spell error (1948).
z: `.bots position Jayson` at (-10986.3,-1258.9): ground vmap 13.24; teleport print at (-10993.9,-1253.0) 13.2 -> target_z 13.2.
Run (events table):
6526|Guide.quest.accepted|{"step":7,"quest":27003,"from":"npc","entry":44833}
6528|Guide.step.bound|{"step":8,"kind":"complete","quest":27003,"objective":1,"action":"talk"}  (credit landed; Lady Humps step skipped)
6541|Travel.plan.planned|from_map 1 from -10993.9,-1253,13.2 (planner's own read of the bot position 0.8 s after the turn-in; 3.2 yd from spawn guid 99307614 at -10993.89,-1249.81)
6535|Guide.quest.turned_in|{"step":10,"quest":27003,"to":"npc","entry":46873,"xp":4250}
then step 14 (click 206579 for 27922) hop_failed: walk 45 s no progress, 18 yd left (separate defect).
updates: 2026_11_14_02_world_easy_money_27003_caravan.sql RELEASED hash 14C01AB97418690C13338767C23F38B9DCAB05D5
DBErrors.log since boot, \b(44833|27003|89694)\b: 0
Not run: `.bots quest credit 27003` read (accept to turn-in is 0.5 s); `.bots position` at the point (the bot moves on at once).
