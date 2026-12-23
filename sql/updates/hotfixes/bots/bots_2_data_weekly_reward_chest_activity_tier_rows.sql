-- WeeklyRewardChestActivityTier.db2 is a loaded store, so its hotfix rows are read from
-- `weekly_reward_chest_activity_tier`, not from `hotfix_blob` (DB2Manager::LoadHotfixBlob skips a loaded store's blob).
-- Record 258 (TierIndex 6, DifficultyID 0), build 69497, moves from the blob (one row per locale, the same bytes:
-- int32 ID 258, int32 TierIndex 6, int32 DifficultyID 0) to the table; its hotfix_data row stays.

DELETE FROM `hotfix_blob` WHERE `TableHash`=4147192422 AND `RecordId`=258 AND `locale` IN ('deDE', 'enUS', 'esES', 'esMX', 'frFR', 'itIT', 'koKR', 'ptBR', 'ruRU', 'zhCN', 'zhTW');

DELETE FROM `weekly_reward_chest_activity_tier` WHERE `ID`=258;
INSERT INTO `weekly_reward_chest_activity_tier` (`ID`, `TierIndex`, `VerifiedBuild`) VALUES
(258, 6, 69497);
