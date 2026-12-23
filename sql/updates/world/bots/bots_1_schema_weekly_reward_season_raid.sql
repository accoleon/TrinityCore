CREATE TABLE IF NOT EXISTS `weekly_reward_season_raid` (
  `DisplaySeasonID` int unsigned NOT NULL COMMENT 'DisplaySeason.db2 ID',
  `MapID` int unsigned NOT NULL COMMENT 'Map.db2 ID of the raid',
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`DisplaySeasonID`,`MapID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
