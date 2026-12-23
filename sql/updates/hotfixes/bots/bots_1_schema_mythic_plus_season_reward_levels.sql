CREATE TABLE IF NOT EXISTS `mythic_plus_season_reward_levels` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `MythicPlusSeasonID` int unsigned NOT NULL DEFAULT '0',
  `ActivityTierID` int NOT NULL DEFAULT '0',
  `Level` int NOT NULL DEFAULT '0',
  `ItemLevel` int NOT NULL DEFAULT '0',
  `Unknown1` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
