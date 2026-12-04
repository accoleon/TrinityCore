-- The Great Vault raid and world rows of Midnight Season 2 (DisplaySeason 37).
-- WeeklyRewardChestThreshold.db2: raid (Type 3) 62, 107, 108 at 2, 4 and 6 boss kills; world (Type 6) 137, 138, 139 at
-- 2, 4 and 8 activities; Concession (Type 5, Threshold 0, SlotIndex 0) 33, the alternative the vault offers beside the
-- slot items.
DELETE FROM `weekly_reward_season_threshold` WHERE `DisplaySeasonID` = 37 AND `ThresholdID` IN (33, 62, 107, 108, 137, 138, 139);
INSERT INTO `weekly_reward_season_threshold` (`DisplaySeasonID`, `ThresholdID`, `Comment`) VALUES
(37, 33, 'Midnight Season 2 Concession: the alternative to the slot items'),
(37, 62, 'Midnight Season 2 raid: 2 bosses'),
(37, 107, 'Midnight Season 2 raid: 4 bosses'),
(37, 108, 'Midnight Season 2 raid: 6 bosses'),
(37, 137, 'Midnight Season 2 world: 2 activities'),
(37, 138, 'Midnight Season 2 world: 4 activities'),
(37, 139, 'Midnight Season 2 world: 8 activities');

-- The raids whose boss kills count toward the raid row of a season. The client data has no link from a raid to a season.
CREATE TABLE IF NOT EXISTS `weekly_reward_season_raid` (
  `DisplaySeasonID` int unsigned NOT NULL COMMENT 'DisplaySeason.db2 ID',
  `MapID` int unsigned NOT NULL COMMENT 'Map.db2 ID of the raid',
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`DisplaySeasonID`,`MapID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `weekly_reward_season_raid` WHERE `DisplaySeasonID` = 37;
INSERT INTO `weekly_reward_season_raid` (`DisplaySeasonID`, `MapID`, `Comment`) VALUES
(37, 3004, 'The Venomous Abyss (JournalInstance 1320)');

-- The WeeklyRewardChestActivityTier of each world row source in a season (Source 1 delve, 2 Prey Normal, 3 Prey Hard,
-- 4 Prey Nightmare); the activity level is the delve tier or the Prey hunt's MythicPlusSeasonRewardLevels level.
-- Season 2 (MythicPlusSeasonRewardLevels season 120): tier 249 has levels 1-8 at 279-305, the delve tiers 1-8; tiers
-- 250, 251 and 252 have one level each (1, 5, 8 -> 279, 292, 305), the three Prey difficulties.
CREATE TABLE IF NOT EXISTS `weekly_reward_season_activity_tier` (
  `DisplaySeasonID` int unsigned NOT NULL COMMENT 'DisplaySeason.db2 ID',
  `Source` tinyint unsigned NOT NULL COMMENT '1 delve, 2 Prey Normal, 3 Prey Hard, 4 Prey Nightmare',
  `ActivityTierID` int unsigned NOT NULL COMMENT 'WeeklyRewardChestActivityTier.db2 ID',
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`DisplaySeasonID`,`Source`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `weekly_reward_season_activity_tier` WHERE `DisplaySeasonID` = 37;
INSERT INTO `weekly_reward_season_activity_tier` (`DisplaySeasonID`, `Source`, `ActivityTierID`, `Comment`) VALUES
(37, 1, 249, 'Delves: tiers 1-8 at 279-305, tiers 9-11 at the tier 8 level'),
(37, 2, 250, 'Prey Normal: 279'),
(37, 3, 251, 'Prey Hard: 292'),
(37, 4, 252, 'Prey Nightmare: 305');
