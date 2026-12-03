-- WeeklyRewardChestThreshold.db2, WeeklyRewardChestActivityTier.db2, MythicPlusSeasonRewardLevels.db2 and
-- JournalEncounterItem.db2 stores (HOTFIX_SEL_WEEKLY_REWARD_CHEST_THRESHOLD, HOTFIX_SEL_WEEKLY_REWARD_CHEST_ACTIVITY_TIER,
-- HOTFIX_SEL_MYTHIC_PLUS_SEASON_REWARD_LEVELS, HOTFIX_SEL_JOURNAL_ENCOUNTER_ITEM): the tables the hotfix selects read.
-- Empty; the base DB2 files carry the data: the Great Vault slots, the vault activity tiers, the vault item level per
-- season, activity tier and level, and the Encounter Journal loot of each boss.

CREATE TABLE IF NOT EXISTS `weekly_reward_chest_threshold` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `Type` tinyint NOT NULL DEFAULT '0',
  `Threshold` int NOT NULL DEFAULT '0',
  `SlotIndex` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `weekly_reward_chest_activity_tier` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `TierIndex` int NOT NULL DEFAULT '0',
  `DifficultyID` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `mythic_plus_season_reward_levels` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `MythicPlusSeasonID` int unsigned NOT NULL DEFAULT '0',
  `ActivityTierID` int NOT NULL DEFAULT '0',
  `Level` int NOT NULL DEFAULT '0',
  `ItemLevel` int NOT NULL DEFAULT '0',
  `Unknown1` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `journal_encounter_item` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `JournalEncounterID` smallint unsigned NOT NULL DEFAULT '0',
  `ItemID` int unsigned NOT NULL DEFAULT '0',
  `FactionMask` tinyint NOT NULL DEFAULT '0',
  `Flags` int NOT NULL DEFAULT '0',
  `DifficultyMask` tinyint NOT NULL DEFAULT '0',
  `Unknown1` smallint unsigned NOT NULL DEFAULT '0',
  `Unknown2` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- MythicPlusSeasonID is the parent index of MythicPlusSeasonRewardLevels.db2, which the DB2 loader reads unsigned.
ALTER TABLE `mythic_plus_season_reward_levels` MODIFY `MythicPlusSeasonID` int unsigned NOT NULL DEFAULT '0';
