-- EncounterEvent.db2 store (HOTFIX_SEL_ENCOUNTER_EVENT): the table the hotfix select reads.
-- Holds the hotfixed EncounterEvent rows (moved out of hotfix_blob, which the server ignores for a loaded store). Maps a dungeon encounter's boss spell to its client timeline entry.

CREATE TABLE IF NOT EXISTS `encounter_event` (
    `ID`                 INT UNSIGNED NOT NULL DEFAULT '0',
    `SpellID`            INT NOT NULL DEFAULT '0',
    `Unk1`               INT NOT NULL DEFAULT '0',
    `BroadcastTextID`    INT NOT NULL DEFAULT '0',
    `Severity`           TINYINT NOT NULL DEFAULT '0',
    `Unk4`               INT NOT NULL DEFAULT '0',
    `Flags`              INT NOT NULL DEFAULT '0',
    `IconFileDataID`     INT NOT NULL DEFAULT '0',
    `DungeonEncounterID` INT NOT NULL DEFAULT '0',
    `VerifiedBuild`      INT NOT NULL DEFAULT '0',
    PRIMARY KEY (`ID`, `VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


DELETE FROM `encounter_event` WHERE `ID` IN (370,684,803,977,978,979,980,981,982,983,984,985,986,987,995,1001);
INSERT INTO `encounter_event` (`ID`, `SpellID`, `Unk1`, `BroadcastTextID`, `Severity`, `Unk4`, `Flags`, `IconFileDataID`, `DungeonEncounterID`, `VerifiedBuild`) VALUES
(370, 1260837, 0, 0, 0, 0, 256, 0, 3379, 69497),
(684, 1310882, 0, 0, 0, 0, 0, 0, 3429, 69497),
(803, 1299266, 0, 317807, 1, 0, 0, 0, 3429, 69497),
(977, 1257717, 0, 0, 2, 0, 0, 0, 3379, 69497),
(978, 1291555, 0, 0, 1, 0, 0, 0, 3508, 69497),
(979, 1293824, 0, 0, 2, 0, 0, 0, 3508, 69497),
(980, 1293825, 0, 0, 1, 0, 0, 0, 3508, 69497),
(981, 1294963, 0, 0, 2, 0, 0, 0, 3508, 69497),
(982, 1309418, 0, 0, 1, 0, 0, 0, 3508, 69497),
(983, 1294984, 0, 0, 1, 0, 0, 0, 3525, 69497),
(984, 1294983, 0, 0, 2, 0, 0, 0, 3525, 69497),
(985, 1294982, 0, 0, 1, 0, 0, 0, 3525, 69497),
(986, 1294981, 0, 0, 1, 0, 0, 0, 3525, 69497),
(987, 1309418, 0, 0, 1, 0, 0, 0, 3525, 69497),
(995, 1308556, 0, 0, 2, 0, 0, 0, 3421, 69497),
(1001, 1237073, 0, 299811, 1, 0, 0, 0, 3200, 69497);
DELETE FROM `hotfix_blob` WHERE `TableHash` = 0x998530D6;
