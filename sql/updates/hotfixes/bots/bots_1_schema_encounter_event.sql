CREATE TABLE IF NOT EXISTS `encounter_event` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `SpellID` int NOT NULL DEFAULT '0',
  `Unk1` int NOT NULL DEFAULT '0',
  `BroadcastTextID` int NOT NULL DEFAULT '0',
  `Severity` tinyint NOT NULL DEFAULT '0',
  `Unk4` int NOT NULL DEFAULT '0',
  `Flags` int NOT NULL DEFAULT '0',
  `IconFileDataID` int NOT NULL DEFAULT '0',
  `DungeonEncounterID` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
