# item 566: MMapManager per-map mutex

## Diff
src/common/mmaps_common/Management/MMapManager.cpp/.h
- `MMapData` gets `std::mutex mutex` (guards meshData, navMeshQueries, tile sets, navmeshes inside). MMapData objects
  are created in InitializeThreadUnsafe and never erased, so the address is stable.
- Locked with `std::scoped_lock`: loadMap (before loadMapData, which runs under it, no lock inside it),
  loadMapInstance (same), unloadMap(mapId,x,y), unloadMap(mapId), unloadMapInstance, GetNavMesh, GetNavMeshQuery.
  The lock is that of `loadedMMaps[meshMapId]`, the object the containers live in. No other lock is taken while held.
- `loadedTiles` is now `std::atomic<uint32>` (shared across all maps, was a plain ++/-- under different locks).
- parentMapData is read-only after init: no lock needed.

## Soak (slice mmaplock566, 15 bots, Bot.Dungeon.Enabled=1 as live; build f33c751fd3f4+)
Bots were teleported (`.bots teleport`) every 45 s, 8 to BRD (map 230) and 7 to Dire Maul (429): both are NOT in
GetInstanceIdForMeshLookup so all instances share one mesh. Each solo bot gets its own instance.
Snapshots (characters online, count of distinct instance_id): 230: 5 / 4 / 2 instances; 429: 4 / 3 / 4 instances.
LFG-queued parties were NOT used (QueueWithoutPlayer=0; teleport gave the same shared-mesh concurrency).
- soak ran 22 rounds, ~23 min; server uptime 26 min at the end
- RestartCount=0 (docker inspect), journalctl -k segfault/worldserver lines: 0
- Server.log Segmentation|ABORT|Assertion: 0 matches over 3 waits (~24 min)
- console `server info` answers, 15 online, "Update time diff: 1" -> no hang

## Out of scope / left
Pathfinding (PathGenerator/dtNavMeshQuery) reading a navmesh while another thread addTile()s it is still unsynchronised;
the shared_mutex version was deferred by the user. The soak is evidence, not proof, of a race fix.
