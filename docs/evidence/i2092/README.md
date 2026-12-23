# Staged accept at a creature starter spawn

Stage: `kaisab.stage`, one bot, build 4989d4813abb. Guid 95, run 4 of the archived database. Times are UTC.

```
3722|22:37:51|Guide|step|accept_starter_spawn|3864.0|5146.0|646.0|{"step":0,"quest":38907,"starter":97666,"x":-822.8900146484375,"y":4292.14990234375,"z":746.2760009765625,"step_x":3864.030029296875,"step_y":5146.2001953125}
3724|22:37:51|Travel|executor|trip_open|3864.0|5146.0|646.0|{"trip_no":1,"site":"same","to_map":1220,"to_x":-822.8900146484375,"to_y":4292.14990234375,"to_z":746.2760009765625,"to_uimap":650,"from_uimap":650,"plan_to_uimap":650,"cost_s":816.7024536132812,"plan_len_yd":4764.09716796875,"straight_yd":4764.09716796875,"route":{"case_id":"Kaisab","oracle":"cpp","found":true,"total_cost_s":816.7025,"hops":[{"kind":"walk","content_key":null,"title":"walk","edge_
4181|22:39:55|Travel|executor|trip_close|-823.0|4292.0|746.0|{"trip_no":1,"outcome":"arrived","detail":"","ms":123799,"hops_done":1,"hops":1,"replans":0}
4182|22:39:55|Guide|quest|accepted|-823.0|4292.0|746.0|{"step":0,"quest":38907,"quest_level":27,"from":"npc","entry":97666,"giver_guid":"Creature-0-1-1220-0-97666-0000000A31"}
4183|22:39:55|Guide|step|done|-823.0|4292.0|746.0|{"guide":"RestedXP Midnight\\bd) Highmountain Speedrun Midnight 1 (A) 2","step":0,"zygor_step":0,"ms":134159}
4186|22:39:55|Travel|plan|planned|-823.0|4292.0|746.0|{"from_map":1220,"from_x":-822.8900146484375,"from_y":4292.14990234375,"from_z":746.2760009765625,"from_uimap":627,"to_map":1220,"to_x":4047.489990234375,"to_y":4475.8701171875,"to_z":663.3314819335938,"to_uimap":652,"found":true,"hops":1,"expanded":0,"ms":0,"us":109,"links":0,"cost_s":-1000000,"island_searches":0,"island_dropped":0,"island_start":false,"island_end":false,"island_shaped":false}
4187|22:39:55|Travel|executor|trip_open|-823.0|4292.0|746.0|{"trip_no":2,"site":"same","to_map":1220,"to_x":4047.489990234375,"to_y":4475.8701171875,"to_z":663.3314819335938,"to_uimap":652,"from_uimap":627,"plan_to_uimap":652,"cost_s":-1000000,"plan_len_yd":4873.84375,"straight_yd":4873.84375,"route":{"case_id":"Kaisab","oracle":"cpp","found":true,"total_cost_s":-1000000.0000,"hops":[{"kind":"walk","content_key":null,"title":"forcedirect","edge_id":0,"reve
6994|22:43:21|Travel|executor|trip_close|-861.0|4296.0|745.0|{"trip_no":2,"outcome":"island_recovery","detail":"from map 1220 (-616, 4445, 719) to map 1220 (4047, 4476): walk hop 1/1 'forcedirect' to (4047, 4476, 663) made no progress for 45 s (4673 yd left, path); off the navmesh island (searched 6491 nodes, 3416 us): flight_master to map 1220 (-861, 4296, 745)","ms":205438,"hops_done":0,"hops":1,"replans":0}
9938|22:46:38|Travel|executor|trip_close|-616.0|4445.0|719.0|{"trip_no":3,"outcome":"hop_failed","detail":"from map 1220 (-616, 4445, 719) to map 1220 (4047, 4476): walk hop 1/1 'forcedirect' to (4047, 4476, 663) made no progress for 45 s (4667 yd left, path)","ms":196442,"hops_done":0,"hops":1,"replans":0}
9939|22:46:38|Pool|park|parked|-616.0|4445.0|719.0|{"kind":"stop","stop_kind":"route","guide":"RestedXP Midnight\\bd) Highmountain Speedrun Midnight 1 (A) 2","step":2,"reason":"hop_failed","detail":"from map 1220 (-616, 4445, 719) to map 1220 (4047, 4476): walk hop 1/1 'forcedirect' to (4047, 4476, 663) made no progress for 45 s (4667 yd left, path)","quest_id":38907,"attempts":1}
9940|22:46:38|Guide|step|failed|-616.0|4445.0|719.0|{"guide":"RestedXP Midnight\\bd) Highmountain Speedrun Midnight 1 (A) 2","step":2,"quest_id":38907,"reason":"hop_failed","detail":"from map 1220 (-616, 4445, 719) to map 1220 (4047, 4476): walk hop 1/1 'forcedirect' to (4047, 4476, 663) made no progress for 45 s (4667 yd left, path)","then":"stop"}
```

The accept at the spawn works. The next row (`kill`, quest 38907, `notravel`) plans from Dalaran (uimap 627) to Highmountain on the same map as one forced walk hop (BotRouter.cpp:673, 1107-1121; BotQuestMgrTravel.cpp:3596 blocks the flight), which fails. The turn-in of 38907 and the accept of 38911 are not reached.

## Second round: the lift of `|notravel` until a row's point (build c7b8a6ddb15a)

A rule by position alone (e29eee57c39) does not survive the way back: guid 96 (`Kaisabel`, `kaisab.stage` under a new name) finds no route from Dalaran, casts the hearthstone, and at (2987, 6282), away from any starter spawn, plans the last leg as `forcedirect`, which fails. The lift therefore lasts until the bot is back at a row's point (`BotQuestMgr::State::NoTravelLiftedRoute`).

Guid 97 (`Kaisafel`, same stage under a new name), run of the archived database. Times are UTC.

| id | time | event |
|---|---|---|
| 24159 | 23:08:37 | `accept_starter_spawn` 38907, starter 97666 |
| 25110 | 23:10:41 | trip 1 `arrived` at (-822, 4292, 746) |
| 25111 | 23:10:41 | `accepted` 38907 from 97666 |
| 25121 | 23:10:41 | no route from Dalaran (uimap 627) to (4047, 4476): `no_route_hearth` cast |
| 26505, 30757 | 23:13:00, 23:19:40 | trips 2, 3 leave Stormwind towards (4047, 4476) |
| 30765 | 23:19:41 | trip 4 from (3675, 5862): planned, 3 hops, `walk` (not `forcedirect`) |
| 32169 | 23:22:09 | trip 4 `arrived` at (4047, 4475, 663) |
| 32361 | 23:23:09 | `mechanic_skip` 38907 objective 283696 (creature 106244); step 2 done |
| 32717 | 23:24:10 | step 3 (`kill`, 38907, Aludane Whitecloud 96813) failed `level_grind_failed`: the target is level 90, the bot 27 |

The turn-in of 38907 and the accept of 38911 are not reached. The later `|notravel` rows near their points are not measured.
