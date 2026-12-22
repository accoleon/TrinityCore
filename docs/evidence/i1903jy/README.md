# World updates of 1 to 4 s

Twelve +24 parties (`docs/evidence/i1903ea/den-key24.stage`), 20 minutes each, `Bot.Perf.Enable 1`.
Counts: [counts.txt](counts.txt) (`ticks.py`). Stacks and stuck threads: [stacks.txt](stacks.txt) (`stacks.py`, `threads.py`).
Raw files: [RAW-WINDOWS.md](RAW-WINDOWS.md).

| window | updates >= 150 ms | > 300 ms | > 1 s | longest | host load average (1 min) seen |
|---|---|---|---|---|---|
| before (traces only) | 67 | 27 | 8 | 1882 ms | 18 to 54 |
| after (terrain, Detour, spawn index) | 29 | 9 | 2 | 1186 ms | 15 to 42 |
| after2 (+ `Log.Async.Enable 1`, indexes at startup) | 9 | 0 | 0 | 285 ms | 12 to 31 |

One window per build. The host's load was lower in the later windows, so the rows that waited for a processor are not
shown to be corrected by the code. The rows named by a stack are.

| source | stack | before: n > 300 ms / > 1 s / longest | after2 |
|---|---|---|---|
| map 0 and 1 `transports` (also with no player and no bot) | `Map::Update < Transport::Update < TeleportTransport < TeleportPassengersAndHideTransport < GameObject::AddToWorld < TerrainInfo::GetAreaId < GetGrid < LoadMapAndVMapImpl` (each of 49 child terrains) `< LoadVMap < StaticMapTree::InitMap` | 11 / 3 / 1089 | none |
| world thread `terrain` | `World::Update < TerrainMgr::Update < UnloadMapImpl` (children) `< VMapManager::unloadMap < ~StaticMapTree` | 8 / 2 / 1882 | none |
| map 0 `relocation_notifies` | `LoadGridsInRange < EnsureGridCreated < TerrainInfo::LoadMMap < dtNavMesh::addTile < connectExtLinks < findConnectingPolys` | 2 / 1 / 1121 | none |
| map 2825 `players`, party start | `BotGateOrders::BuildSpawns < Decide < BotPullerOrders::PullerGuideWalk` (one walk of all world spawns per gate use) | 0 / 0 / 266 (359 with three parties) | none |
| map 0 `players`, quest indexes | `GetCreatureLootIdIndex`, `GetKillCreditIndex` (first use), `BotGuideMgr::FindTargetSnap` | 1 / 0 / 334 | none |
| map 2825 `players`, asleep | `/proc` wait channel of the map worker: btrfs `reserve_bytes` for 943 ms inside a 960 ms update with 6 ms of work: `AppenderFile::_write` on the map thread | 2 / 1 / 1383 (after: 6 / 2 / 1175) | none; the log's own thread waited 1254, 919 and 537 ms |
| map 2825 `players`, waits for a processor | none: the thread is ready and not run | 2 / 1 / 1054 (after: 4 / 0 / 476) | none (load was lower) |
| map 2825 `players`, work | `PathGenerator::CalculatePath < EscapeSpotUsable < BotAI::UpdateCombatHazardAvoidance` | 0 / 0 / 266 | 0 / 0 / 278: remains |

Only the 943 ms stretch was seen in the wait channel. The other sleeping stalls have the same shape (one or two waits,
1 to 6 ms of work) and none came back with the log written by its own thread; their file was not observed.

Not in the windows: the stage report's file is written on the world thread (`BotStageMgr::Report`, 1207 ms once while
the parties were being staged).

Detour, a 3x3 block of real tiles: map 0 (48,30) 48.6 to 4.9 ms, map 2694 137.8 to 7.4 ms, the same links.
