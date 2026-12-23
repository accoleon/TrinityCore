CREATE TABLE IF NOT EXISTS `perks_vendor_category` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `DisplayName` text,
  `PerksVendorType` int NOT NULL DEFAULT '0',
  `DefaultUIModelSceneID` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
