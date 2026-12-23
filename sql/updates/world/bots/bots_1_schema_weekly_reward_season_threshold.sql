CREATE TABLE IF NOT EXISTS `weekly_reward_season_threshold` (
  `DisplaySeasonID` int unsigned NOT NULL COMMENT 'DisplaySeason.db2 ID',
  `ThresholdID` int unsigned NOT NULL COMMENT 'WeeklyRewardChestThreshold.db2 ID',
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`DisplaySeasonID`,`ThresholdID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
