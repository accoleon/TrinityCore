CREATE TABLE IF NOT EXISTS `prey_hunt_zone` (
  `Zone` tinyint unsigned NOT NULL COMMENT 'PlayerDataElementCharacter 141',
  `MapID` int unsigned NOT NULL,
  `AreaID` int unsigned NOT NULL COMMENT 'AreaTable id of the zone',
  `KillAnguishChance` float NOT NULL DEFAULT '0' COMMENT 'percent per kill',
  `Comment` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`Zone`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
