CREATE TABLE IF NOT EXISTS `mcr_slot_x_mcr_category` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `ModifiedCraftingCategoryID` int NOT NULL DEFAULT '0',
  `Order` int NOT NULL DEFAULT '0',
  `ModifiedCraftingReagentSlotID` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
