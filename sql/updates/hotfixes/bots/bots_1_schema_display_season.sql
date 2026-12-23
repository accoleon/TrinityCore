CREATE TABLE IF NOT EXISTS `display_season` (
  `Name` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci,
  `ID` int unsigned NOT NULL DEFAULT '0',
  `Season` int NOT NULL DEFAULT '0',
  `ExpansionSeason` int NOT NULL DEFAULT '0',
  `Expansion` int NOT NULL DEFAULT '0',
  `Unknown5` int NOT NULL DEFAULT '0',
  `Unknown6` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
