-- JournalEncounterItem.db2 is a loaded store, so its hotfix rows are read from `journal_encounter_item`, not from
-- `hotfix_blob` (DB2Manager::LoadHotfixBlob skips a loaded store's blob). Records 47233 and 47487, build 69497, move from
-- the blob (one row per locale, the same 22 bytes: uint32 ID, uint16 JournalEncounterID, uint32 ItemID, int8 FactionMask,
-- int32 Flags, int8 DifficultyMask, uint16 Unknown1, int32 Unknown2) to the table; their hotfix_data rows stay.
--   47233: JournalEncounter 2880, item 276804, Flags 10
--   47487: JournalEncounter 2887 (The Twin Fangs), item 273070, Flags 4
DELETE FROM `journal_encounter_item` WHERE `ID` IN (47233, 47487) AND `VerifiedBuild` = 69497;
INSERT INTO `journal_encounter_item` (`ID`, `JournalEncounterID`, `ItemID`, `FactionMask`, `Flags`, `DifficultyMask`, `Unknown1`, `Unknown2`, `VerifiedBuild`) VALUES
(47233, 2880, 276804, -1, 10, -1, 0, 0, 69497),
(47487, 2887, 273070, -1, 4, -1, 0, 0, 69497);

DELETE FROM `hotfix_blob` WHERE `TableHash` = 0xF7ED685F AND `RecordId` IN (47233, 47487);
