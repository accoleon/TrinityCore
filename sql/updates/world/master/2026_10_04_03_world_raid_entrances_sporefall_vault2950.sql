--
-- World data: Dungeon Finder entrance for map 1592 Sporefall (roadmap item 234).
--
-- THE GAP. Map 1592 has no `lfg_dungeon_template` row and no `areatrigger_teleport`
-- row, so `LFGMgr::LoadLFGDungeons` (LFGMgr.cpp) finds no target for the map's
-- client LFG entries and logs, per finder id,
--
--   Failed to load dungeon Sporefall (Id: ...), cant find areatrigger for map 1592;
--   it has no usable teleport target and is locked out of the finder's queue.
--
-- (slice `DBErrors.log` baseline: 4 lines for map 1592), leaving the ids out of every
-- finder pool (roadmap item 92).
--
-- THE MECHANISM, unchanged from `2026_10_04_01_world_raid_entrances_midnight.sql` and
-- `2026_10_04_02_world_raid_entrance_vault2522.sql`. `ObjectMgr::LoadAreaTriggerTeleports`
-- validates `areatrigger_teleport.ID` against the client's `AreaTrigger` DB2 and `PortLocID`
-- against `world_safe_locs`, then `GetMapEntranceTrigger(map)` returns the first entry whose
-- `Loc.GetMapId() == map`. The destination map/coords/orientation come from the WORLD-SAFE,
-- never from the trigger id, so `PortLocID` is the whole payload and the trigger id only has
-- to be a real client `AreaTrigger` DB2 record (ContinentID 0, unplaced, so the client can
-- never report it) that no `areatrigger_teleport` row owns yet.
--
-- THE ANCHOR: roadmap item 234 verified there is NO entrance anchor for 1592 anywhere
-- (no `world_safe_locs` / `areatrigger_teleport` / `game_tele` row; the fork's SQL and every
-- mine tree carry the name/map-id only). The delivered anchor is therefore the campaign's own
-- sanitised positional source: the compiled bot guide `Dungeon Guides\Midnight Raids\Sporefall`
-- (characters `bot_guide_step`, instance_map 1592), whose first positional step is world_x
-- 3900.3, world_y -8675.19. It is a GENUINE 1592 coordinate: it resolves against client
-- `UiMapAssignment` 68725, whose `MapID` is 1592 (unlike the 2950 twin below), and it lands on
-- the instance's walkable vmap floor with `Have height data (Map: 1 VMap: 1 MMap: 1)`.
--
-- The guide's first step is the lair of the first boss (Rotmire), not a portal; the only other
-- 1592 sources are a client `TaxiPathNode` flight path (PathID 11451, five aerial waypoints at
-- z ~ 58..73 that settle on the open ground at z 28..54) and a corroborating prior-slice probe
-- at (3980.209, -8565.625). All were measured in-client; the guide step was chosen because the
-- guide is the campaign's source of record and no entrance anchor exists (see
-- `docs/evidence/234-raid-entrances/sporefall-vault2950.md` for every verbatim `.gps` probe).
--
-- The guide has no z, and the authored coordinate at (3900.3, -8675.19) settles on the client's
-- arrival `FloorZ` 187.999313 (`GroundZ` 10.729248 is the raw terrain below the instance
-- platform), so the z is the client's `FloorZ` (the 2026_10_04_01/02 precedent). Facing 0, as
-- for 3004.
--
-- MAP 2950 DECLINED. The second client map named "Vault of the Incarnates" (map 2950) is NOT
-- authorable: it has no `UiMapAssignment` (so its guide coordinates are 2522-derived, not real
-- 2950 positions), no server zone/area, and no walkable floor anywhere measured - the player
-- falls to z ~ 0 (`FloorZ` 0.000000, `GroundZ` 0.000000, `Zone` 0 `<unknown>`) both at the
-- guide step and at 2522's own sourced entrance (-1465, -215, 371), while the same coordinate
-- on the real twin 2522 lands normally (`FloorZ` 370.059631). Its extracted map data is a 20-tile
-- stub against 2522's 182, and only 12 mmap tiles against 110. Authoring a `world_safe_locs`
-- row for it would resolve the finder lockout but teleport players into a floor-less void, so
-- no row is written and the single 2950 lockout line is left in place on purpose.
--
-- IDEMPOTENT: each DELETE names exactly the ids its INSERT then writes, so re-running the file
-- replaces only these two rows and cannot touch another map's entrance.
--

DELETE FROM `world_safe_locs` WHERE `ID` IN (200076);
INSERT INTO `world_safe_locs`
  (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `TransportSpawnId`, `Comment`) VALUES
-- map 1592 Sporefall - compiled bot guide (Midnight Raids) first positional step (3900.3, -8675.19)
(200076, 1592, 3900.3, -8675.19, 187.999313, 0, NULL, 'Sporefall - Entrance (compiled bot guide, Midnight Raids first step)');

DELETE FROM `areatrigger_teleport` WHERE `ID` IN (3530);
INSERT INTO `areatrigger_teleport` (`ID`, `PortLocID`, `Name`) VALUES
-- map 1592 - client `AreaTrigger` DB2 3530 (ContinentID 0, unowned); PortLocID -> world_safe_locs 200076
(3530, 200076, 'Sporefall - Entrance (world_safe_locs 200076)');
