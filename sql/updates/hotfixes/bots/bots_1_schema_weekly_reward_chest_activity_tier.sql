CREATE TABLE IF NOT EXISTS `weekly_reward_chest_activity_tier` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `TierIndex` int NOT NULL DEFAULT '0',
  `DifficultyID` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
