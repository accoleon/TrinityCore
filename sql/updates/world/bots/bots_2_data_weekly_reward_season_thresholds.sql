-- The Great Vault slots of each season: the WeeklyRewardChestThreshold.db2 rows (Type 1 dungeons, 3 raid, 6 world)
-- the server offers while that DisplaySeason is active. The client data has no link from a threshold row to a season.
-- DisplaySeason 37 (Midnight Season 2): dungeons 10, 22, 56 (1, 4 and 8 runs).

DELETE FROM `weekly_reward_season_threshold` WHERE `DisplaySeasonID`=37 AND `ThresholdID` IN (10, 22, 56);
INSERT INTO `weekly_reward_season_threshold` (`DisplaySeasonID`, `ThresholdID`, `Comment`) VALUES
(37, 10, 'Midnight Season 2 dungeons: 1 run'),
(37, 22, 'Midnight Season 2 dungeons: 4 runs'),
(37, 56, 'Midnight Season 2 dungeons: 8 runs');
