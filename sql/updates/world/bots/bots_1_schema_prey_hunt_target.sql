CREATE TABLE IF NOT EXISTS `prey_hunt_target` (
  `QuestID` int unsigned NOT NULL,
  `Zone` tinyint unsigned NOT NULL COMMENT 'prey_hunt_zone',
  `Difficulty` tinyint unsigned NOT NULL COMMENT 'PlayerDataElementCharacter 140: 1 Normal, 2 Hard, 3 Nightmare',
  `TargetIndex` tinyint unsigned NOT NULL COMMENT 'PlayerDataElementCharacter 137, world state 28969 + index',
  `CrystalX` float NOT NULL,
  `CrystalY` float NOT NULL,
  `CrystalZ` float NOT NULL,
  `CrystalEntry` int unsigned NOT NULL,
  `TargetEntry` int unsigned NOT NULL COMMENT 'creature of the final fight',
  `AmbusherEntry` int unsigned NOT NULL,
  `TrapEntry` int unsigned NOT NULL,
  `Comment` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`QuestID`,`Zone`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
