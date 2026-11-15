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

## Run 2: island recovery (BotTravelMgr walk-stall branch)

Rows: `key-rows-run2.txt` (event ids below); counts: `run2-counts.sh <bots-events.sqlite> 7500`.
Staging: `.character level Sarsam 10`; quest 28727 was already complete from run 1's cave-floor kill, so
`.bots quest Sarsam remove 28727` + `.bots quest Sarsam add 28727` reset it to 0/1; `.bots guide stage Sarsam 13`
(the cursor skips 13's satisfied lines to step 32, Zygor 14) then `.bots place Sarsam 1 10899.0 917.0 1444.0`.
Staging step_order 14 directly while the cursor already sits on index 32 clears the trip and the step then walks
caller=quest with no trip, so the stall never fires; `.bots guide stage <bot> N` takes the Zygor step_order, not the
cursor index (32 is index 71, a talk step in Shadowglen).

| case | watchdog fired (island test) | island_recovery | trip_close | then |
|---|---|---|---|---|
| hearth ready | 7784 off_island searched=2773 us=766 | 7786 method=hearth home_us=338 cast_result=0 from (10901.3,920.4,1447.7) to/landed (10311.3,831.5,1326.6) ms=10049 | 7787 island_recovery | trip 8 from Shadowglen; one death to Webwood Spider 1986 (7936), revived in place (7938); 8044 objective 28727 0->1 at (10956.9,930.9,1340.6), 8046 step.done 32 |
| hearth on cooldown | 8312 off_island searched=2771 us=688 | 8314 method=graveyard hearth_skip=cooldown to/landed (10384.8,811.5,1317.5) ms=290 | 8315 island_recovery | trip 12 from the graveyard; 8595 objective 28727 0->1 at (10968.1,942.7,1338.5), 8597 step.done 32, no death |

No same-island stall was staged (no cheap staging found); no fired watchdog row this boot reads other than off_island.
Travel.underworld.recovered: 0 rows this boot (RecoverUnderworld's chain is the shared BotSteer::SafeSpot +
TeleportToSafeSpot, same order and same teleport).

## Run 3: once per step; an unloaded neighbour tile is not the island's edge

Rows: `key-rows-run3.txt`; counts: `run3-counts.sh <bots-events.sqlite> <since_id>` (the boot's ids, Sarsam guid 19).
Staging: Sarsam on the hilltop with step 32 open (place first, then `.bots quest Sarsam remove/add 28727` and
`.bots guide stage Sarsam 13`); `.bots place` back on the hilltop every 30 s holds the trip on the hilltop (each
place closes it `teleported` and a new one opens before the 45 s stall) until `.bots navpath` reads
`unloaded_edges=3 unloaded_tile=18,42:3@(9867,267)` (the grid west of x 10133 has unloaded, searched 2773).

Thread: BotTravelMgr::UpdateRoutedTrip runs on the bot's map's own update - MapUpdater worker
(MapUpdater.cpp:110 `request->call()` -> `m_map.Update`; MapUpdate.Threads = 4) -> Map::Update (Map.cpp:711
`player->Update`) -> Player::Update (Player.cpp:957 `Unit::AIUpdateTick`) -> Unit.cpp:10484 `ai->UpdateAI` ->
BotAI::UpdateAI (BotAI.cpp:567 `sBotQuestMgr->UpdateBot`) -> BotQuestMgr::UpdateTravelPlan (BotQuestMgr.cpp:9662)
-> BotTravelMgr::UpdateTrip -> UpdateRoutedTrip. That is the thread Map::PlayerRelocation (Map.cpp:1031) loads a grid
from when a player crosses into it, so Map::LoadGrid (Map.cpp:370 -> EnsureGridLoaded -> EnsureGridCreated ->
TerrainInfo::LoadMMap, the mmap tile of the map and its child terrain 719) is safe there. Map 1 has a navmesh per
instance (MMapManager.cpp GetInstanceIdForMeshLookup), so no other map thread reads the mesh being extended.

| case | watchdog fired (island test) | island_recovery | trip_close | then |
|---|---|---|---|---|
| hearth, west grid loaded | 10687 off_island searched=2785 edges_before=0 reload=0 us=677 | 10690 method=hearth moved=1 | 10691 island_recovery | credit not taken: the staging placed Sarsam back on the hilltop (the once-per-step case below) |
| second off_island on the same step | 12213 off_island searched 2773->2785 edges 3->0 reload=1 grids=1 can_recover=0 first_us=451 us=17081 | none | 12214 hop_failed | 12215 Pool.park.parked, 12216 Guide.step.failed reason hop_failed |
| graveyard (hearth on cooldown), west grid loaded | 12432 off_island searched=2785 edges_before=0 us=550 | 12434 method=graveyard hearth_skip=cooldown moved=1 | 12435 island_recovery | 12677 objective 28727 0->1, 12679 step.done 32 |
| reload off (`.bots islandreload off`) | 14964 unloaded_edge searched=2773 edges 3 reload_skip=disabled us=469 | none | 14965 hop_failed | 14966 parked, 14967 step.failed |
| graveyard (hearth on cooldown), with reload | 15179 off_island searched 2771->2783 edges 3->0 reload=1 grids=1 first_us=330 us=15150 | 15181 method=graveyard hearth_skip=cooldown moved=1 | 15182 island_recovery | 15395 objective 28727 0->1, 15397 step.done 32 |
| hearth, with reload | 17582 off_island searched 2773->2785 edges 3->0 reload=1 grids=1 first_us=416 us=24159 | 17584 method=hearth moved=1 | 17585 island_recovery | 18022 objective 28727 0->1, 18024 step.done 32 |

Every reload loaded one grid (unloaded tile 18,42, centre (9867, 267), the grid west of x 10133) and left 0 unloaded
edges; the searched count after it is 2785 (2783 from a start polygon two polygons off). Cost: the search alone 330-677
us; with the grid load and second search 15150-24159 us (the grid's spawns load with it). No moved=false landing was
staged. Other rows this boot: 9930 Guide.step.failed step_kills_bot (died 3 times to Webwood Spider 1986 on the cave
floor while the west grid was left to unload; not an island row).
