--
-- World data: Dungeon Finder entrance for map 2522 Vault of the Incarnates (roadmap item 234).
--
-- THE GAP. Map 2522 has no `lfg_dungeon_template` row and no `areatrigger_teleport` row, so
-- `LFGMgr::LoadLFGDungeons` (LFGMgr.cpp) finds no target for its nine client LFG entries and logs,
-- per finder id,
--
--   Failed to load dungeon Vault of the Incarnates (Id: ...), cant find areatrigger for map 2522;
--   it has no usable teleport target and is locked out of the finder's queue.
--
-- (live `DBErrors.log` baseline: 9 lines for map 2522), leaving the ids out of every finder pool
-- (roadmap item 92).
--
-- THE MECHANISM, unchanged from `2026_10_04_01_world_raid_entrances_midnight.sql` and
-- `2026_10_03_05_world_raid_entrances_unresolved.sql`. `ObjectMgr::LoadAreaTriggerTeleports`
-- validates `areatrigger_teleport.ID` against the client's `AreaTrigger` DB2 and `PortLocID` against
-- `world_safe_locs`, then `GetMapEntranceTrigger(map)` returns the first entry whose
-- `Loc.GetMapId() == map`. The destination map/coords/orientation come from the WORLD-SAFE, never
-- from the trigger id, so `PortLocID` is the whole payload and the trigger id only has to be a real
-- client `AreaTrigger` DB2 record (ContinentID 0, unplaced, so the client can never report it) that
-- no `areatrigger_teleport` row owns yet.
--
-- THE ANCHOR: LoreWalker TDB mine `world_safe_locs` 20154 (map 2522, -1465 -215 371, facing 0.311,
-- comment 'VaultofInc'). It is the mine's own instance-entrance row: it sits in the mine's block of
-- "<instance> Entrance" anchors - 20151 The Nokhud Offensive, 20152 Ruby Life Pools, 20153
-- Amirdrassil (the row `2026_10_03_05` used for map 2549), 20154 Vault of the Incarnates, 20155
-- Azure Vault - and its comment names the instance. The mine's other two 2522 rows (20129/20130,
-- comment 'Vault') sit in the unrelated 2444 Azure Span block of waypoint anchors, not the
-- entrance block.
--
-- The point was verified in-client (`.go xyz -1465 -215 371 2522` + `.gps`; see
-- `docs/evidence/234-raid-entrances/vault2522.md`): it lands on the walkable floor with
-- `Have height data (Map: 1 VMap: 1 MMap: 1)`, but the authored z 371 is 0.94 yd above the surface,
-- so it is corrected to the client's arrival `FloorZ` 370.059631 (the 2912/2913 precedent).
--
-- IDEMPOTENT: each DELETE names exactly the ids its INSERT then writes, so re-running the file
-- replaces only these two rows and cannot touch another map's entrance.
--

DELETE FROM `world_safe_locs` WHERE `ID` IN (200075);
INSERT INTO `world_safe_locs`
  (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `TransportSpawnId`, `Comment`) VALUES
-- map 2522 Vault of the Incarnates - LoreWalker TDB world_safe_locs 20154 ('VaultofInc'), facing 0.311
(200075, 2522, -1465, -215, 370.059631, 0.311, NULL, 'Vault of the Incarnates - Entrance (LoreWalker TDB world_safe_locs 20154)');

DELETE FROM `areatrigger_teleport` WHERE `ID` IN (3367);
INSERT INTO `areatrigger_teleport` (`ID`, `PortLocID`, `Name`) VALUES
-- map 2522 - client `AreaTrigger` DB2 3367 (ContinentID 0, unowned); PortLocID -> world_safe_locs 200075
(3367, 200075, 'Vault of the Incarnates - Entrance (world_safe_locs 200075)');
