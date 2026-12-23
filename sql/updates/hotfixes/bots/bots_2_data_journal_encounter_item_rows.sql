-- JournalEncounterItem.db2 is a loaded store, so its hotfix rows are read from `journal_encounter_item`, not from
-- `hotfix_blob` (DB2Manager::LoadHotfixBlob skips a loaded store's blob). Records 47233 and 47487, build 69497, move from
-- the blob (one row per locale, the same 22 bytes: uint32 ID, uint16 JournalEncounterID, uint32 ItemID, int8 FactionMask,
-- int32 Flags, int8 DifficultyMask, uint16 Unknown1, int32 Unknown2) to the table; their hotfix_data rows stay.
-- 47233: JournalEncounter 2880, item 276804, Flags 10
-- 47487: JournalEncounter 2887 (The Twin Fangs), item 273070, Flags 4

DELETE FROM `hotfix_blob` WHERE `TableHash`=4159531103 AND (`RecordId`, `locale`) IN ((47233, 'deDE'), (47233, 'enUS'), (47233, 'esES'), (47233, 'esMX'), (47233, 'frFR'), (47233, 'itIT'), (47233, 'koKR'), (47233, 'ptBR'), (47233, 'ruRU'), (47233, 'zhCN'), (47233, 'zhTW'), (47487, 'deDE'), (47487, 'enUS'), (47487, 'esES'), (47487, 'esMX'), (47487, 'frFR'), (47487, 'itIT'), (47487, 'koKR'), (47487, 'ptBR'), (47487, 'ruRU'), (47487, 'zhCN'), (47487, 'zhTW'));

DELETE FROM `journal_encounter_item` WHERE `ID` IN (47233, 47487);
INSERT INTO `journal_encounter_item` (`ID`, `JournalEncounterID`, `ItemID`, `FactionMask`, `Flags`, `DifficultyMask`, `VerifiedBuild`) VALUES
(47233, 2880, 276804, -1, 10, -1, 69497),
(47487, 2887, 273070, -1, 4, -1, 69497);
