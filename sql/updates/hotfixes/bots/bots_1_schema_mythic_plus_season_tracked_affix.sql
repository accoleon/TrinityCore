CREATE TABLE IF NOT EXISTS `mythic_plus_season_tracked_affix` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `KeystoneAffixID` int NOT NULL DEFAULT '0',
  `BonusRating` int NOT NULL DEFAULT '0',
  `Unknown910` int NOT NULL DEFAULT '0',
  `DisplaySeasonID` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
