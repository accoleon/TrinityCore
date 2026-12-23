CREATE TABLE IF NOT EXISTS `perks_activity_x_tag` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `PerksActivityTagID` int NOT NULL DEFAULT '0',
  `PerksActivityID` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
