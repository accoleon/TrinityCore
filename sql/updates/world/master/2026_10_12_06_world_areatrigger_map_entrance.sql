-- Roadmap item 455: entrance-only map entrances.
--
-- 55 fork rows in `areatrigger_teleport` ('<Instance> - Entrance (world_safe_locs N)', from
-- 2026_09_30_02/03, 2026_10_03_05, 2026_10_04_01..03) existed only so ObjectMgr::GetMapEntranceTrigger
-- could resolve a map's entrance (LFG teleport coords, Player::GetInstanceEntrance, `.go instance`).
-- Each borrowed a client AreaTrigger id whose ContinentID is 0 - Eastern Kingdoms - so walking into it
-- (e.g. AreaTrigger 2746 in the Stormwind Trade District) teleported the player into the instance.
--
-- They move to an entrance-only table that the CMSG_AREA_TRIGGER handler never reads. The row is keyed
-- by the WorldSafeLocs id alone; the map it is the entrance of is that location's own map, so no client
-- AreaTrigger id is needed.

CREATE TABLE IF NOT EXISTS `areatrigger_map_entrance` (
  `PortLocID` int unsigned NOT NULL COMMENT 'world_safe_locs.ID; the entrance of the map this location is on',
  `Name` text,
  PRIMARY KEY (`PortLocID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Entrance-only map entrances (fork, item 455): GetMapEntranceTrigger fallback, never a walk-in trigger';

INSERT IGNORE INTO `areatrigger_map_entrance` (`PortLocID`, `Name`)
SELECT `PortLocID`, REPLACE(`Name`, CONCAT(' - Entrance (world_safe_locs ', `PortLocID`, ')'), '')
  FROM `areatrigger_teleport`
 WHERE `Name` LIKE '% - Entrance (world_safe_locs %)';

DELETE FROM `areatrigger_teleport` WHERE `Name` LIKE '% - Entrance (world_safe_locs %)';
