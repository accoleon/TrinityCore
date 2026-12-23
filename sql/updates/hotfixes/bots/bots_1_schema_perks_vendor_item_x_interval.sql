CREATE TABLE IF NOT EXISTS `perks_vendor_item_x_interval` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `PerksVendorItemID` int NOT NULL DEFAULT '0',
  `PerksActivityThresholdID` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
