--
-- World data: Dungeon Finder entrances for TWO of the seven raid maps that
-- `2026_09_30_03_world_raid_lfg_entrances.sql` deliberately declined (roadmap item 234, the
-- residue of item 154's entrance corpus): map 2481 Sepulcher of the First Ones and map 2549
-- Amirdrassil, the Dream's Hope.
--
-- THE GAP. Both maps have no `lfg_dungeon_template` row and no `areatrigger_teleport` row, so
-- `LFGMgr::LoadLFGDungeons` (LFGMgr.cpp:300-330) finds no target and logs, per finder id,
--
--   Failed to load dungeon Sepulcher of the First Ones (Id: 2481), cant find areatrigger for
--   map 2481; it has no usable teleport target and is locked out of the finder's queue.
--   Failed to load dungeon Amirdrassil, the Dream's Hope (Id: 2549), cant find areatrigger for
--   map 2549; ...
--
-- and leaves the ids out of every pool (roadmap item 92). The 2026_09_30_03 file could not author
-- these two because it had no VERIFIED point for them: the third-party `lfg_dungeon_template` it
-- trusted for Castle Nathria / Sanctum of Domination carries only (10,10,0) placeholders for the
-- seven, and for 2481 it carries a real-looking (2679.23 -2546.09 3292.85) that the client refutes
-- (`Map: 2481 ... Area: 0 (Unknown)`, `MMap: 0`, a black screen).
--
-- THE NEW ANCHOR (roadmap item 335, the LoreWalker-TDB pipeline). The live LoreWalker mine
-- (`lorewalker-mysql`, `world.world_safe_locs`) carries entrance rows our `world` lacks, and exactly
-- two of the seven maps are anchored by it:
--
--   map   instance                        word_safe_locs id   x       y       z     facing  client verdict
--   2481  Sepulcher of the First Ones     200071              -3830   -1689   140   4.708   GroundZ 140, MMap 1, Area 13228 (Sepulcher of the First Ones)
--   2549  Amirdrassil, the Dream's Hope   20153                3069   13116   350   0.01    GroundZ 350, MMap 1, Area 14088 (Amirdrassil, the Dream's Hope)
--
--   * 2481's point is corroborated by the instance's own placed creature (entry 178616, the same
--     z 140): 6.8 yd away, i.e. the creature stands at the arrival dais.
--   * 2549's point is corroborated twice: ~20 yd from the instance's placed creatures, and the
--     mine's own `lfg_dungeon_template` rows 2502-2504 carry the identical point (3069 13116 349.29).
--
-- THE FACING. `world_safe_locs.Facing` is in DEGREES in our DB (the existing rows that match
-- `lfg_dungeon_template`/`game_tele` all store degrees; e.g. 100040 "10.x Raid - Aberrus the Shadowed
-- Crucible - Entrance" stores 0.02). The two values below are the mine's own `Facing`, authored
-- verbatim - 2481 -> 4.708, 2549 -> 0.01. The client `.gps` after a `.go xyz` cannot measure an
-- entrance's facing (the go command does not carry the world-safe's orientation), so the mine's own
-- value is the source of record.
--
-- THE MECHANISM, in the loader's own terms (`ObjectMgr::LoadAreaTriggerTeleports`, ObjectMgr.cpp:7095).
-- `SELECT ID, PortLocID FROM areatrigger_teleport` is validated twice: `ID` against the client's
-- `AreaTrigger` DB2 (`sAreaTriggerStore.LookupEntry`) and `PortLocID` against `world_safe_locs`
-- (`GetWorldSafeLoc`). The store then holds `_areaTriggerStore[ID] = <that world-safe>`, and
-- `GetMapEntranceTrigger(map)` (the third rung of `Player::GetInstanceEntrance`, the whole of
-- `Player::GetDungeonEntrance`, and the `.go instance` scan in cs_go.cpp) returns the first entry
-- whose `Loc.GetMapId() == map` with `sAreaTriggerStore.HasRecord(ID)`. Two consequences decide this
-- file:
--   * the destination map, coordinates and orientation come from the WORLD-SAFE, never from the
--     trigger id (`Loc` is the `WorldSafeLocsEntry`), so `PortLocID` is the entire payload;
--   * the id only has to be a REAL client `AreaTrigger` DB2 record that no `areatrigger_teleport`
--     row owns yet (the table's primary key is `ID`), and it does NOT have to be placed on the map.
--
-- THE ID RULE, and why these ids are safe. Each `areatrigger_teleport.ID` below is a real record of
-- the client's `AreaTrigger` DB2 whose own `ContinentID` is 0 - i.e. one the client places on NO map
-- - and which no existing `areatrigger_teleport` row owns (ours has 372 rows, max id 10273).
-- `dev-tools/wowdb2 ... find AreaTrigger --where ContinentID=0` lists them; the lowest two not
-- already owned are 2746 and 2786, assigned in ascending map order (2481 -> 2746, 2549 -> 2786).
-- That matters for two live consumers of this table:
--   * `MiscHandler.cpp:597` (`HandleAreaTriggerOpcode`) teleports a player who enters the trigger id
--     the client reports. A record whose `ContinentID` is 0 is never placed in the world, so the
--     client can never report it: these rows cannot fire in the world by accident.
--   * `GetGoBackTrigger` requires the DB2 record's own `ContinentID` to equal the instance map
--     (`atEntry->ContinentID == Map`, ObjectMgr.cpp:7286), so an unplaced id can never be taken for
--     a map's EXIT trigger.
-- The `world_safe_locs` ids 200071 / 20153 are exactly the mine's own ids, free in ours (max
-- 100206) - reusing them keeps the two datasets' cross-references aligned.
--
-- WHAT IS NOT HERE, deliberately: the other five declined maps (1592 Sporefall, 2912 The Voidspire,
-- 2913 March on Quel'Danas, 2950 Vault of the Incarnates, 3004 The Venomous Abyss). The mine anchors
-- none of them, and a client-side search can only guess at a doorway.
--
-- IDEMPOTENT: each DELETE names exactly the ids its INSERT then writes, so re-running the file
-- replaces only these four rows and cannot touch another map's entrance.
--

DELETE FROM `world_safe_locs` WHERE `ID` IN (200071,20153);
INSERT INTO `world_safe_locs`
  (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `TransportSpawnId`, `Comment`) VALUES
-- map 2481 Sepulcher of the First Ones - the mine's world_safe_locs 200071; the placed creature
-- entry 178616 (same z 140) sits 6.8 yd away.
(200071, 2481, -3830, -1689, 140, 4.708, NULL, 'Sepulcher of the First Ones - Entrance (TDB world_safe_locs 200071)'),
-- map 2549 Amirdrassil, the Dream's Hope - the mine's world_safe_locs 20153; its lfg_dungeon_template
-- rows 2502-2504 carry the same point (3069 13116 349.29).
(20153, 2549, 3069, 13116, 350, 0.01, NULL, 'Amirdrassil, the Dream''s Hope - Entrance (TDB world_safe_locs 20153)');

DELETE FROM `areatrigger_teleport` WHERE `ID` IN (2746,2786);
INSERT INTO `areatrigger_teleport` (`ID`, `PortLocID`, `Name`) VALUES
-- map 2481 - client `AreaTrigger` DB2 2746 (ContinentID 0, unowned); PortLocID -> world_safe_locs 200071
(2746, 200071, 'Sepulcher of the First Ones - Entrance (world_safe_locs 200071)'),
-- map 2549 - client `AreaTrigger` DB2 2786 (ContinentID 0, unowned); PortLocID -> world_safe_locs 20153
(2786, 20153, 'Amirdrassil, the Dream''s Hope - Entrance (world_safe_locs 20153)');
