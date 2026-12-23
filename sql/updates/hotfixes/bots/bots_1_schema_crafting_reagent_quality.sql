CREATE TABLE IF NOT EXISTS `crafting_reagent_quality` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `OrderIndex` int NOT NULL DEFAULT '0',
  `ItemID` int NOT NULL DEFAULT '0',
  `CurrencyTypesID` int NOT NULL DEFAULT '0',
  `MaxDifficultyAdjustment` float NOT NULL DEFAULT '0',
  `ReagentEffectPct` float NOT NULL DEFAULT '0',
  `Field_12_0_0_64124_006` int NOT NULL DEFAULT '0',
  `ModifiedCraftingCategoryID` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
