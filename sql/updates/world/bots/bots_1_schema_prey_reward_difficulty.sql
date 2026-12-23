CREATE TABLE IF NOT EXISTS `prey_reward_difficulty` (
  `Difficulty` tinyint unsigned NOT NULL,
  `ChestItemID` int unsigned NOT NULL COMMENT 'the first WeeklyChests hunts of the week',
  `SackItemID` int unsigned NOT NULL COMMENT 'the hunts after them',
  `WeeklyChests` int unsigned NOT NULL,
  `VaultSource` tinyint unsigned NOT NULL COMMENT 'weekly_reward_season_activity_tier.Source',
  `VaultLevel` int NOT NULL COMMENT 'MythicPlusSeasonRewardLevels level',
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`Difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
