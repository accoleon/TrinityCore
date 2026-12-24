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
