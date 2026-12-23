CREATE TABLE IF NOT EXISTS `crafting_difficulty_quality` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `Order` int NOT NULL DEFAULT '0',
  `CraftingQualityID` int NOT NULL DEFAULT '0',
  `QualityPercentage` float NOT NULL DEFAULT '0',
  `Field_10_0_0_44895_004` float NOT NULL DEFAULT '0',
  `CraftingDifficultyID` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
