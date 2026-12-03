-- The Great Vault slots of each season: the WeeklyRewardChestThreshold.db2 rows (Type 1 dungeons, 3 raid, 6 world)
-- the server offers while that DisplaySeason is active. The client data has no link from a threshold row to a season.
-- DisplaySeason 37 (Midnight Season 2): dungeons 10, 22, 56 (1, 4 and 8 runs).

CREATE TABLE IF NOT EXISTS `weekly_reward_season_threshold` (
  `DisplaySeasonID` int unsigned NOT NULL COMMENT 'DisplaySeason.db2 ID',
  `ThresholdID` int unsigned NOT NULL COMMENT 'WeeklyRewardChestThreshold.db2 ID',
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`DisplaySeasonID`,`ThresholdID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `weekly_reward_season_threshold` WHERE `DisplaySeasonID` = 37 AND `ThresholdID` IN (10, 22, 56);
INSERT INTO `weekly_reward_season_threshold` (`DisplaySeasonID`, `ThresholdID`, `Comment`) VALUES
(37, 10, 'Midnight Season 2 dungeons: 1 run'),
(37, 22, 'Midnight Season 2 dungeons: 4 runs'),
(37, 56, 'Midnight Season 2 dungeons: 8 runs');
