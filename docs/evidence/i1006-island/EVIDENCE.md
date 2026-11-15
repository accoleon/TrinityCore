# Item 1006: Sarsam over Shadowthread Cave - a separate navmesh island

Rows: `key-rows.txt` (slice-i1006 `bots-events.sqlite`, guid 19 Sarsam). Probe: `.bots navpath <bot> x y z [nodes] [polys] [corners]`
(PathGenerator::DescribeLongPath on a private dtNavMeshQuery, the bot's own filter; navmesh of terrain map 719).

## Connectivity

| from | to | nodes | status | searched | reached | searched extent |
|---|---|---|---|---|---|---|
| hilltop (10899, 917, 1444) | Githyiss floor (10945.1, 924.5, 1340.9) | 65535 | ok\|partial | 2785 | 0 | x 10131..10983, y 197..1280, z 1380..1525 |
| hilltop | Githyiss floor | 1024 (production) | ok\|partial\|out_of_nodes | 1024 | 0 | - |
| cave floor (10854.9, 985.6, 1338.7) | Githyiss floor | 65535 and 1024 | ok | 301 | 1 (45 polygons, 283.5 yd) | - |
| cave floor | hilltop | 65535 | ok\|partial | 5103 | 0 | x 10135..11000, y 469..1126, z 1301..1399 |

The 65535-node searches end without `out_of_nodes`: each start's whole reachable mesh was searched. The hilltop
search was repeated after `.bots place` loaded the grids west of the tile seam at x 10133 (the first searched extent
stopped at x 10135); it grew by 12 polygons to x 10131 and still did not reach the cave. The terrain over the cave
(z 1380-1525) and the Shadowglen valley with the cave (z 1301-1399) are two islands with no walk between them.

## Entry

Cave floor, `.bots moveto Sarsam 10818.0 1001.1 1338.7 30 steer`: `Travel.steer.blocked` tries
`direct:8:1338.7 ... st=no_poly ... ground:4:1429.1:-[straight_tail]` - the 1429.1 leg that lifted the bot on
2026-11-03 is refused by StraightTail (BotSteer.cpp:126, Walkable :162); the bot stays at z 1338.7.
`.bots moveto Sarsam 10945.1 924.5 1340.9 60 walk` from the cave floor: `Travel.moveto.result outcome=arrived`
at z 1340.9; Sarsam's Travel rows over that run stay within z 1321.9..1340.9, no leg with leg_z above 1360.

## Not run

The hilltop acceptance (trip_close other than hop_failed, quest 28727 credit) has no walk to reach: the task stops
after the trace for an island.
