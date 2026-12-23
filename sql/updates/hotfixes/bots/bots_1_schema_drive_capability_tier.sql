CREATE TABLE IF NOT EXISTS `drive_capability_tier` (
  `ID` int unsigned NOT NULL,
  `Acceleration` float NOT NULL,
  `MaxSpeed` float NOT NULL,
  `DriveCapabilityID` int NOT NULL,
  `OrderIndex` int NOT NULL,
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
