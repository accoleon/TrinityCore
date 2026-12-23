CREATE TABLE IF NOT EXISTS `guild_tabard_border` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `BorderID` int NOT NULL DEFAULT '0',
  `Tier` int NOT NULL DEFAULT '0',
  `Component` int NOT NULL DEFAULT '0',
  `FileDataID` int NOT NULL DEFAULT '0',
  `Color` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
