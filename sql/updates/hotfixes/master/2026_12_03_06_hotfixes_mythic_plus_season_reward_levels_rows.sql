-- MythicPlusSeasonRewardLevels.db2 is a loaded store, so its hotfix rows are read from `mythic_plus_season_reward_levels`,
-- not from `hotfix_blob` (DB2Manager::LoadHotfixBlob skips a loaded store's blob). Record 490, build 69497, moves from
-- the blob (one row per locale, the same 20 bytes: int32 MythicPlusSeasonID 120, ActivityTierID 249, Level 8,
-- ItemLevel 305, Unknown1 0; the ID is the record id) to the table; its hotfix_data row stays.
DELETE FROM `mythic_plus_season_reward_levels` WHERE `ID` = 490 AND `VerifiedBuild` = 69497;
INSERT INTO `mythic_plus_season_reward_levels` (`ID`, `MythicPlusSeasonID`, `ActivityTierID`, `Level`, `ItemLevel`, `Unknown1`, `VerifiedBuild`) VALUES
(490, 120, 249, 8, 305, 0, 69497);

DELETE FROM `hotfix_blob` WHERE `TableHash` = 0xE8152640 AND `RecordId` = 490;
