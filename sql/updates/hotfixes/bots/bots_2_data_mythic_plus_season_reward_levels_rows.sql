-- MythicPlusSeasonRewardLevels.db2 is a loaded store, so its hotfix rows are read from `mythic_plus_season_reward_levels`,
-- not from `hotfix_blob` (DB2Manager::LoadHotfixBlob skips a loaded store's blob). Record 490, build 69497, moves from
-- the blob (one row per locale, the same 20 bytes: int32 MythicPlusSeasonID 120, ActivityTierID 249, Level 8,
-- ItemLevel 305, Unknown1 0; the ID is the record id) to the table; its hotfix_data row stays.

DELETE FROM `hotfix_blob` WHERE `TableHash`=3893700160 AND `RecordId`=490 AND `locale` IN ('deDE', 'enUS', 'esES', 'esMX', 'frFR', 'itIT', 'koKR', 'ptBR', 'ruRU', 'zhCN', 'zhTW');

DELETE FROM `mythic_plus_season_reward_levels` WHERE `ID`=490;
INSERT INTO `mythic_plus_season_reward_levels` (`ID`, `MythicPlusSeasonID`, `ActivityTierID`, `Level`, `ItemLevel`, `VerifiedBuild`) VALUES
(490, 120, 249, 8, 305, 69497);
