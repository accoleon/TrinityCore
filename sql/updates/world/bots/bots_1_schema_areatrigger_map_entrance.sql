CREATE TABLE IF NOT EXISTS `areatrigger_map_entrance` (
  `PortLocID` int unsigned NOT NULL COMMENT 'world_safe_locs.ID; the entrance of the map this location is on',
  `Name` text COLLATE utf8mb4_unicode_ci,
  PRIMARY KEY (`PortLocID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Entrance-only map entrances (fork, item 455): GetMapEntranceTrigger fallback, never a walk-in trigger';
