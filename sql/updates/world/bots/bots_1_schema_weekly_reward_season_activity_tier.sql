CREATE TABLE IF NOT EXISTS `weekly_reward_season_activity_tier` (
  `DisplaySeasonID` int unsigned NOT NULL COMMENT 'DisplaySeason.db2 ID',
  `Source` tinyint unsigned NOT NULL COMMENT '1 delve, 2 Prey Normal, 3 Prey Hard, 4 Prey Nightmare',
  `ActivityTierID` int unsigned NOT NULL COMMENT 'WeeklyRewardChestActivityTier.db2 ID',
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`DisplaySeasonID`,`Source`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
