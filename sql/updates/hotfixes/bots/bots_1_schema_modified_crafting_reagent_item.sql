CREATE TABLE IF NOT EXISTS `modified_crafting_reagent_item` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `Description` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci,
  `ModifiedCraftingCategoryID` int NOT NULL DEFAULT '0',
  `ItemBonusTreeID` int NOT NULL DEFAULT '0',
  `Flags` int NOT NULL DEFAULT '0',
  `Field_9_1_0_38511_004` int NOT NULL DEFAULT '0',
  `ItemContextOffset` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
