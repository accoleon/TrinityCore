CREATE TABLE IF NOT EXISTS `perks_activity_threshold` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `PerksActivityCount` int NOT NULL DEFAULT '0',
  `CurrencyAmount` int NOT NULL DEFAULT '0',
  `Unknown` int NOT NULL DEFAULT '0',
  `ThresholdGroupID` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
