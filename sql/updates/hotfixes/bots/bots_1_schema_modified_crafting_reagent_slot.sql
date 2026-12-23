CREATE TABLE IF NOT EXISTS `modified_crafting_reagent_slot` (
  `Name` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci,
  `ID` int unsigned NOT NULL DEFAULT '0',
  `Flags` int NOT NULL DEFAULT '0',
  `PlayerConditionID` int NOT NULL DEFAULT '0',
  `ReagentType` int NOT NULL DEFAULT '0',
  `ReagentSource` tinyint unsigned NOT NULL DEFAULT '0',
  `Field_11_2_0_61476_006` int NOT NULL DEFAULT '0',
  `Field_12_0_0_63534_007` float NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
