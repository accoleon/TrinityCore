-- EncounterEvent.db2 store (HOTFIX_SEL_ENCOUNTER_EVENT): the table the hotfix select reads.
-- Empty; the base DB2 file carries the data. Maps a dungeon encounter's boss spell to its client timeline entry.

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
