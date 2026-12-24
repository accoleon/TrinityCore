# Accept row whose giver stands past an unwalkable step point

Stage: `i2098.stage` (guide step 68; A = outside approach, B = cave floor under the step point, C = deeper in the cave).
Events: `id|time UTC|bot|event|x|y|z|payload` from the slice's `bots-events.sqlite` (`RAW-WINDOWS.md`).

## Wave 1: hold only for a spawn within 100 yd of the bot

B1, B2 (`Kaisbone`, `Kaisbtwo`) and C1 (`Kaiscone`) accept 39773. A1, A2 (`Kaisaone`, `Kaisatwo`) start 130 yd from
the giver, walk to the step point and stop with `hop_failed`.

```
3037|02:13:20|Kaisbone|Guide.step.accept_starter_spawn|4755.2|4748.1|685.1|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
3048|02:13:20|Kaisaone|Travel.executor.trip_open|4710.2|4712.6|688.4|{"trip_no":1,"to_x":4755.2,"to_y":4748.1,"to_z":711.5}
3081|02:13:20|Kaisatwo|Travel.executor.trip_open|4710.2|4712.6|688.4|{"trip_no":1,"to_x":4755.2,"to_y":4748.1,"to_z":711.5}
3345|02:13:32|Kaisbone|Travel.executor.trip_close|4814.2|4785.2|704.8|{"trip_no":1,"outcome":"arrived","detail":"","ms":12117,"hops_done":1,"hops":1,"replans":0}
3346|02:13:32|Kaisbone|Guide.quest.accepted|4814.2|4785.2|704.8|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000B65"}
3350|02:13:32|Kaisbtwo|Travel.executor.trip_close|4814.3|4785.3|704.8|{"trip_no":1,"outcome":"arrived","detail":"","ms":12126,"hops_done":1,"hops":1,"replans":0}
3351|02:13:32|Kaisbtwo|Guide.quest.accepted|4814.3|4785.3|704.8|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000B65"}
3943|02:14:00|Kaiscone|Guide.step.accept_starter_spawn|4883.2|4777.9|695.3|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
3971|02:14:06|Kaiscone|Guide.quest.accepted|4822.1|4787.0|704.9|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000B65"}
4065|02:14:15|Kaisaone|Travel.executor.trip_close|4754.4|4746.6|685.2|{"trip_no":1,"outcome":"hop_failed","detail":"from map 1220 (4754, 4747, 685) to map 1220 (4755, 4748): walk hop 1/1 'walk' to (4755, 4748, 711) made no progress for 45 s (26 yd left, d3_nopath)","ms":55577,"hops_done":0,"hops":1,"replans":0}
4067|02:14:15|Kaisaone|Guide.step.failed|4754.4|4746.6|685.2|{"reason":"hop_failed","quest_id":39764}
4072|02:14:15|Kaisatwo|Travel.executor.trip_close|4755.9|4747.1|685.1|{"trip_no":1,"outcome":"hop_failed","detail":"from map 1220 (4756, 4747, 685) to map 1220 (4755, 4748): walk hop 1/1 'walk' to (4755, 4748, 711) made no progress for 45 s (26 yd left, d3_nopath)","ms":55627,"hops_done":0,"hops":1,"replans":0}
4074|02:14:15|Kaisatwo|Guide.step.failed|4755.9|4747.1|685.1|{"reason":"hop_failed","quest_id":39764}
```

## Wave 2: also a spawn within 100 yd of a point the navmesh does not walk to

Bot names carry the suffix `w`. No `Guide.step.failed`, `bot_stopped` or `hop_failed` row for any of them.
`Kaisbtwow` (B2) was logged out 4 s into its first trip and logged in again at (4768.9, 4758.5, 689.0) on the cave
floor; the hold and the trip to the giver are written in the second of the login.

```
6226|02:16:15|Kaisbonew|Guide.step.accept_starter_spawn|4755.2|4748.1|685.1|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6228|02:16:15|Kaisbonew|Travel.executor.trip_open|4755.2|4748.1|685.1|{"trip_no":1,"to_x":4817.5,"to_y":4786.3,"to_z":704.8}
6246|02:16:15|Kaisaonew|Guide.step.accept_starter_spawn|4710.2|4712.6|688.4|{"step":125,"quest":39764,"starter":97094,"why":"point_unwalkable","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6248|02:16:15|Kaisaonew|Travel.executor.trip_open|4710.2|4712.6|688.4|{"trip_no":1,"to_x":4817.5,"to_y":4786.3,"to_z":704.8}
6257|02:16:15|Kaisbtwow|Guide.step.accept_starter_spawn|4755.2|4748.1|685.1|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6259|02:16:15|Kaisbtwow|Travel.executor.trip_open|4755.2|4748.1|685.1|{"trip_no":1,"to_x":4817.5,"to_y":4786.3,"to_z":704.8}
6267|02:16:15|Kaisatwow|Guide.step.accept_starter_spawn|4710.2|4712.6|688.4|{"step":125,"quest":39764,"starter":97094,"why":"point_unwalkable","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6269|02:16:15|Kaisatwow|Travel.executor.trip_open|4710.2|4712.6|688.4|{"trip_no":1,"to_x":4817.5,"to_y":4786.3,"to_z":704.8}
6278|02:16:15|Kaisconew|Guide.step.accept_starter_spawn|4889.4|4933.7|693.3|{"step":126,"quest":39773,"starter":97094,"why":"point_unwalkable","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6280|02:16:15|Kaisconew|Travel.executor.trip_open|4889.4|4933.7|693.3|{"trip_no":1,"to_x":4817.5,"to_y":4786.3,"to_z":704.8}
6306|02:16:19|Kaisbtwow|Travel.executor.trip_close||||{"trip_no":1,"outcome":"logout","detail":"","ms":4059,"hops_done":0,"hops":1,"replans":0}
6484|02:16:25|Kaisbtwow|Pool.login.entered||||{"us":10050,"wait_ms":11,"queued":0}
6491|02:16:25|Kaisbtwow|Guide.step.accept_starter_spawn|4768.9|4758.5|689.0|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6493|02:16:25|Kaisbtwow|Travel.executor.trip_open|4768.9|4758.5|689.0|{"trip_no":1,"to_x":4817.5,"to_y":4786.3,"to_z":704.8}
6527|02:16:27|Kaisbonew|Travel.executor.trip_close|4814.0|4785.2|704.8|{"trip_no":1,"outcome":"arrived","detail":"","ms":12095,"hops_done":1,"hops":1,"replans":0}
6528|02:16:27|Kaisbonew|Guide.quest.accepted|4814.0|4785.2|704.8|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000A32"}
6596|02:16:30|Kaisbtwow|Travel.executor.trip_close|4813.9|4785.1|704.8|{"trip_no":1,"outcome":"arrived","detail":"","ms":5553,"hops_done":1,"hops":1,"replans":0}
6597|02:16:30|Kaisbtwow|Guide.quest.accepted|4813.9|4785.1|704.8|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000A32"}
6641|02:16:32|Kaisaonew|Travel.executor.trip_close|4813.4|4784.9|704.8|{"trip_no":1,"outcome":"arrived","detail":"","ms":16669,"hops_done":1,"hops":1,"replans":0}
6642|02:16:32|Kaisaonew|Guide.quest.accepted|4813.4|4784.9|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000A32"}
6646|02:16:32|Kaisatwow|Travel.executor.trip_close|4813.8|4785.1|704.8|{"trip_no":1,"outcome":"arrived","detail":"","ms":16707,"hops_done":1,"hops":1,"replans":0}
6647|02:16:32|Kaisatwow|Guide.quest.accepted|4813.8|4785.1|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000A32"}
6651|02:16:32|Kaisaonew|Guide.step.accept_starter_spawn|4816.9|4786.1|704.7|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6652|02:16:32|Kaisaonew|Guide.quest.accepted|4816.9|4786.1|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000A32"}
6655|02:16:32|Kaisatwow|Guide.step.accept_starter_spawn|4817.3|4786.3|704.7|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
6656|02:16:32|Kaisatwow|Guide.quest.accepted|4817.3|4786.3|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000A32"}
7004|02:17:01|Kaisconew|Travel.executor.trip_close|4819.7|4787.1|705.0|{"trip_no":1,"outcome":"arrived","detail":"","ms":46388,"hops_done":1,"hops":1,"replans":0}
7005|02:17:01|Kaisconew|Guide.quest.accepted|4819.7|4787.1|705.0|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000A32"}
```

## The hold near the bot or near the point does not reach a far bot

On the build of waves 1 and 2, three bots staged farther out (events 11300-14760): `Kaisfa`, 180 yd out, passes.
`Kaisfb`, 700 yd out, gets no hold, since the path to the giver is too long to be complete; its trip goes to the step
point, ends on the cave floor under it and stops with `hop_failed`. `Kaisfc` gets no hold either, flies to the step
point, lands under the cave roof, drops off the navmesh and stops with `hop_failed`.

The step point has no floor to walk on at z 711.45. `.bots guide floor` on rows 125 and 126 answers
`(4755.17, 4748.12, 711.45) rule step-creature`: the height is the one the quest's starter, 73 yd from the point, lends it.

## Wave 3: hold for a spawn that lent the point its height

The hold takes a row whose point has rule `step-creature` with a giver's spawn as the lender (farther than
INTERACTION_DISTANCE from the point), with no path test (`why` = `height_from_starter`); `walkable_beside` is as before.
Ten new bots (suffix `x`), one wave, staged at 02:26:44. `F1` = `Kaisfax`, `F2`/`F3` = `Kaisfbx`/`Kaisfcx`, `F4`/`F5` = `Kaisfdx`/`Kaisfex`.

All ten accept: A and F both quests, B and C 39773. No trip goes to the step point, and no `failed`, `hop_failed`,
`bot_stopped` or `walk_blocked` row or death is written for any of them.

| bot | to the giver | accepted 39764 / 39773 after |
|---|---|---|
| F1 `Kaisfax` | walked all the way | 20 s / 21 s |
| F2 `Kaisfbx` | flight `covered_exit`, landed at the open-sky point (4746, 4743, 685), walked in | 45 s / 46 s |
| F3 `Kaisfcx` | as F2 | 45 s / 46 s |
| F4 `Kaisfdx` | attacked on the way (two Bluewax Drumtaker fights won), then flight `open`, as F2 | 87 s |
| F5 `Kaisfex` | flight `runout`, landed at (4729, 4762, 689), walked in | 47 s |

The flight code plans these flights to a point under open sky and leaves the rest as a walk.

```
21434|02:26:44|Kaisconex|Guide.step.accept_starter_spawn|4889.4|4933.7|693.3|{"step":126,"quest":39773,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21449|02:26:44|Kaisbonex|Guide.step.accept_starter_spawn|4755.2|4748.1|685.1|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21479|02:26:44|Kaisaonex|Guide.step.accept_starter_spawn|4710.2|4712.6|688.4|{"step":125,"quest":39764,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21489|02:26:44|Kaisfex|Guide.step.accept_starter_spawn|3948.8|4360.3|756.7|{"step":125,"quest":39764,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21499|02:26:44|Kaisfcx|Guide.step.accept_starter_spawn|4117.8|4465.8|661.8|{"step":125,"quest":39764,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21510|02:26:44|Kaisfax|Guide.step.accept_starter_spawn|4653.5|4716.9|680.6|{"step":125,"quest":39764,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21520|02:26:44|Kaisatwox|Guide.step.accept_starter_spawn|4710.2|4712.6|688.4|{"step":125,"quest":39764,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21531|02:26:44|Kaisbtwox|Guide.step.accept_starter_spawn|4755.2|4748.1|685.1|{"step":126,"quest":39773,"starter":97094,"why":"walkable_beside","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21541|02:26:44|Kaisfdx|Guide.step.accept_starter_spawn|3948.8|4360.3|756.7|{"step":125,"quest":39764,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21551|02:26:44|Kaisfbx|Guide.step.accept_starter_spawn|4117.8|4465.8|661.8|{"step":125,"quest":39764,"starter":97094,"why":"height_from_starter","x":4817.4501953125,"y":4786.2998046875,"z":704.8060302734375,"step_x":4755.1650390625,"step_y":4748.1162109375}
21971|02:26:56|Kaisbtwox|Guide.quest.accepted|4812.8|4784.8|704.8|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
21983|02:26:56|Kaisbonex|Guide.quest.accepted|4814.3|4785.3|704.8|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22133|02:27:00|Kaisconex|Travel.flight.leg|4864.4|4825.9|692.9|{"how":"fly","result":"refused","from_x":4864.4208984375,"from_y":4825.90673828125,"from_z":692.8837280273438,"to_x":4817.4501953125,"to_y":4786.2998046875,"to_z":704.8060302734375,"why":"to the open-sky point (4746.0, 4742.8, 685.4): vmap obstacle on the climb; no run-out heading has a clear climb; no open-sky navmesh point within 40 yd on the approach line nor 60 yd around the target (indoor 0, roofed 0, no poly ...
22163|02:27:01|Kaisaonex|Guide.quest.accepted|4813.5|4785.0|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22172|02:27:01|Kaisatwox|Guide.quest.accepted|4813.7|4785.1|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22179|02:27:01|Kaisaonex|Guide.quest.accepted|4816.9|4786.1|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22186|02:27:01|Kaisatwox|Guide.quest.accepted|4817.1|4786.2|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22276|02:27:03|Kaisfex|Travel.flight.leg|4038.3|4398.1|768.2|{"how":"fly","result":"launched","from_x":4038.2724609375,"from_y":4398.05322265625,"from_z":768.2074584960938,"to_x":4817.4501953125,"to_y":4786.2998046875,"to_z":704.8060302734375,"dist":884.1856079101562,"cruise_z":848.2074584960938,"capability":494,"shape":"runout","shape_detail":"direct: vmap obstacle on the climb; run-out 60 yd at heading 163 deg to (3981.0, 4415.8, 808.2)","points":5,"length":1006.76947021484 ...
22333|02:27:04|Kaisfax|Guide.quest.accepted|4813.9|4785.1|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22346|02:27:05|Kaisfax|Guide.quest.accepted|4817.3|4786.2|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22365|02:27:05|Kaisconex|Guide.quest.accepted|4822.0|4787.0|704.9|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
22413|02:27:06|Kaisfdx|Combat.rotation.fight_end|4059.0|4413.4|768.2|{"ms":11609,"kills":1,"result":"won","hp_from":99.0506362915039,"hp_to":99.52531433105469,"entry":108145}
22470|02:27:07|Kaisfcx|Travel.flight.leg|4182.3|4404.1|660.3|{"how":"fly","result":"launched","from_x":4182.32421875,"from_y":4404.134765625,"from_z":660.2941284179688,"to_x":4817.4501953125,"to_y":4786.2998046875,"to_z":704.8060302734375,"dist":657.6129760742188,"cruise_z":809.8922119140625,"capability":494,"shape":"covered_exit","shape_detail":"exit (4192.2, 4405.6, 662.3) heading 9 at 10 yd; middle cruise","points":6,"length":827.6875610351562,"end":"open_sky","end_x":4746 ...
22471|02:27:07|Kaisfbx|Travel.flight.leg|4182.1|4404.0|660.3|{"how":"fly","result":"launched","from_x":4182.06298828125,"from_y":4404.033203125,"from_z":660.3012084960938,"to_x":4817.4501953125,"to_y":4786.2998046875,"to_z":704.8060302734375,"dist":657.8892211914062,"cruise_z":809.8512573242188,"capability":494,"shape":"covered_exit","shape_detail":"exit (4192.0, 4405.5, 662.3) heading 8 at 10 yd; middle cruise","points":6,"length":827.8850708007812,"end":"open_sky","end_x":4 ...
23274|02:27:23|Kaisfex|Travel.flight.leg|4729.1|4761.7|688.8|{"how":"fly","result":"landed","to_x":4729.06640625,"to_y":4761.70654296875,"to_z":688.7930297851562,"from_target_yd":0,"ground_z":688.7930297851562}
23277|02:27:23|Kaisfbx|Travel.flight.leg|4746.0|4742.8|685.4|{"how":"fly","result":"landed","to_x":4746,"to_y":4742.8447265625,"to_z":685.4068603515625,"from_target_yd":0,"ground_z":685.4068603515625}
23278|02:27:23|Kaisfcx|Travel.flight.leg|4746.0|4742.8|685.4|{"how":"fly","result":"landed","to_x":4746,"to_y":4742.8447265625,"to_z":685.4068603515625,"from_target_yd":0,"ground_z":685.4068603515625}
23300|02:27:24|Kaisfdx|Combat.rotation.fight_end|4071.0|4415.3|768.2|{"ms":17372,"kills":1,"result":"won","hp_from":100,"hp_to":55.209346771240234,"entry":108145}
23440|02:27:29|Kaisfbx|Guide.quest.accepted|4814.0|4785.2|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
23445|02:27:29|Kaisfcx|Guide.quest.accepted|4814.4|4785.3|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
23457|02:27:30|Kaisfbx|Guide.quest.accepted|4817.5|4786.3|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
23463|02:27:30|Kaisfcx|Guide.quest.accepted|4817.5|4786.3|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
23499|02:27:31|Kaisfex|Guide.quest.accepted|4815.4|4785.9|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
23511|02:27:31|Kaisfex|Guide.quest.accepted|4817.5|4786.3|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
23677|02:27:37|Kaisfdx|Combat.rotation.fight_end|4141.0|4417.6|768.2|{"ms":11191,"kills":1,"result":"won","hp_from":56.706424713134766,"hp_to":48.977603912353516,"entry":108145}
24163|02:27:49|Kaisfdx|Travel.flight.leg|4141.0|4417.6|768.2|{"how":"fly","result":"launched","from_x":4140.955078125,"from_y":4417.6044921875,"from_z":768.2305297851562,"to_x":4817.4501953125,"to_y":4786.2998046875,"to_z":704.8060302734375,"dist":686.9210815429688,"cruise_z":808.2305908203125,"capability":494,"shape":"open","end":"open_sky","end_x":4746,"end_y":4742.8447265625,"end_z":685.4068603515625,"cut":"95 yd of walk from (4817.5, 4786.3, 704.8) by the navmesh flood (f ...
24509|02:28:05|Kaisfdx|Travel.flight.leg|4746.0|4742.8|685.4|{"how":"fly","result":"landed","to_x":4746,"to_y":4742.8447265625,"to_z":685.4068603515625,"from_target_yd":0,"ground_z":685.4068603515625}
24609|02:28:11|Kaisfdx|Guide.quest.accepted|4814.2|4785.2|704.8|{"step":125,"quest":39764,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
24640|02:28:11|Kaisfdx|Guide.quest.accepted|4817.5|4786.3|704.7|{"step":126,"quest":39773,"quest_level":29,"from":"npc","entry":97094,"giver_guid":"Creature-0-1-1220-0-97094-0000000123"}
```
