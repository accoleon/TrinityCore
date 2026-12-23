-- EncounterEvent.db2 store (HOTFIX_SEL_ENCOUNTER_EVENT): the table the hotfix select reads.
-- Holds the hotfixed EncounterEvent rows (moved out of hotfix_blob, which the server ignores for a loaded store). Maps a dungeon encounter's boss spell to its client timeline entry.

DELETE FROM `encounter_event` WHERE `ID` IN (370, 684, 803, 977, 978, 979, 980, 981, 982, 983, 984, 985, 986, 987, 995, 1001);
INSERT INTO `encounter_event` (`ID`, `SpellID`, `BroadcastTextID`, `Severity`, `Flags`, `DungeonEncounterID`, `VerifiedBuild`) VALUES
(370, 1260837, 0, 0, 256, 3379, 69497),
(684, 1310882, 0, 0, 0, 3429, 69497),
(803, 1299266, 317807, 1, 0, 3429, 69497),
(977, 1257717, 0, 2, 0, 3379, 69497),
(978, 1291555, 0, 1, 0, 3508, 69497),
(979, 1293824, 0, 2, 0, 3508, 69497),
(980, 1293825, 0, 1, 0, 3508, 69497),
(981, 1294963, 0, 2, 0, 3508, 69497),
(982, 1309418, 0, 1, 0, 3508, 69497),
(983, 1294984, 0, 1, 0, 3525, 69497),
(984, 1294983, 0, 2, 0, 3525, 69497),
(985, 1294982, 0, 1, 0, 3525, 69497),
(986, 1294981, 0, 1, 0, 3525, 69497),
(987, 1309418, 0, 1, 0, 3525, 69497),
(995, 1308556, 0, 2, 0, 3421, 69497),
(1001, 1237073, 299811, 1, 0, 3200, 69497);

DELETE FROM `hotfix_blob` WHERE `TableHash`=2575642838 AND (`RecordId`, `locale`) IN ((370, 'deDE'), (370, 'enUS'), (370, 'esES'), (370, 'esMX'), (370, 'frFR'), (370, 'itIT'), (370, 'koKR'), (370, 'ptBR'), (370, 'ruRU'), (370, 'zhCN'), (370, 'zhTW'), (684, 'deDE'), (684, 'enUS'), (684, 'esES'), (684, 'esMX'), (684, 'frFR'), (684, 'itIT'), (684, 'koKR'), (684, 'ptBR'), (684, 'ruRU'), (684, 'zhCN'), (684, 'zhTW'), (803, 'deDE'), (803, 'enUS'), (803, 'esES'), (803, 'esMX'), (803, 'frFR'), (803, 'itIT'), (803, 'koKR'), (803, 'ptBR'), (803, 'ruRU'), (803, 'zhCN'), (803, 'zhTW'), (977, 'deDE'), (977, 'enUS'), (977, 'esES'), (977, 'esMX'), (977, 'frFR'), (977, 'itIT'), (977, 'koKR'), (977, 'ptBR'), (977, 'ruRU'), (977, 'zhCN'), (977, 'zhTW'), (978, 'deDE'), (978, 'enUS'), (978, 'esES'), (978, 'esMX'), (978, 'frFR'), (978, 'itIT'), (978, 'koKR'), (978, 'ptBR'), (978, 'ruRU'), (978, 'zhCN'), (978, 'zhTW'), (979, 'deDE'), (979, 'enUS'), (979, 'esES'), (979, 'esMX'), (979, 'frFR'), (979, 'itIT'), (979, 'koKR'), (979, 'ptBR'), (979, 'ruRU'), (979, 'zhCN'), (979, 'zhTW'), (980, 'deDE'), (980, 'enUS'), (980, 'esES'), (980, 'esMX'), (980, 'frFR'), (980, 'itIT'), (980, 'koKR'), (980, 'ptBR'), (980, 'ruRU'), (980, 'zhCN'), (980, 'zhTW'), (981, 'deDE'), (981, 'enUS'), (981, 'esES'), (981, 'esMX'), (981, 'frFR'), (981, 'itIT'), (981, 'koKR'), (981, 'ptBR'), (981, 'ruRU'), (981, 'zhCN'), (981, 'zhTW'), (982, 'deDE'), (982, 'enUS'), (982, 'esES'), (982, 'esMX'), (982, 'frFR'), (982, 'itIT'), (982, 'koKR'), (982, 'ptBR'), (982, 'ruRU'), (982, 'zhCN'), (982, 'zhTW'), (983, 'deDE'), (983, 'enUS'), (983, 'esES'), (983, 'esMX'), (983, 'frFR'), (983, 'itIT'), (983, 'koKR'), (983, 'ptBR'), (983, 'ruRU'), (983, 'zhCN'), (983, 'zhTW'), (984, 'deDE'), (984, 'enUS'), (984, 'esES'), (984, 'esMX'), (984, 'frFR'), (984, 'itIT'), (984, 'koKR'), (984, 'ptBR'), (984, 'ruRU'), (984, 'zhCN'), (984, 'zhTW'), (985, 'deDE'), (985, 'enUS'), (985, 'esES'), (985, 'esMX'), (985, 'frFR'), (985, 'itIT'), (985, 'koKR'), (985, 'ptBR'), (985, 'ruRU'), (985, 'zhCN'), (985, 'zhTW'), (986, 'deDE'), (986, 'enUS'), (986, 'esES'), (986, 'esMX'), (986, 'frFR'), (986, 'itIT'), (986, 'koKR'), (986, 'ptBR'), (986, 'ruRU'), (986, 'zhCN'), (986, 'zhTW'), (987, 'deDE'), (987, 'enUS'), (987, 'esES'), (987, 'esMX'), (987, 'frFR'), (987, 'itIT'), (987, 'koKR'), (987, 'ptBR'), (987, 'ruRU'), (987, 'zhCN'), (987, 'zhTW'), (995, 'deDE'), (995, 'enUS'), (995, 'esES'), (995, 'esMX'), (995, 'frFR'), (995, 'itIT'), (995, 'koKR'), (995, 'ptBR'), (995, 'ruRU'), (995, 'zhCN'), (995, 'zhTW'), (1001, 'deDE'), (1001, 'enUS'), (1001, 'esES'), (1001, 'esMX'), (1001, 'frFR'), (1001, 'itIT'), (1001, 'koKR'), (1001, 'ptBR'), (1001, 'ruRU'), (1001, 'zhCN'), (1001, 'zhTW'));
