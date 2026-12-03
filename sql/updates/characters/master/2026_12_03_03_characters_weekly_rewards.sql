-- The Great Vault (weekly rewards).
-- `character_weekly_reward_progress`: one row per activity a character completed toward the vault (a dungeon run,
-- later a raid boss or a world activity) in the week `period` (the weekly reset count since the epoch).
-- `character_weekly_reward_choice`: the rewards the weekly generation made from a week's progress, one row per reward
-- of a vault slot (the slot's WeeklyRewardChestThreshold ID); `claimed` marks the one the character took.
-- Both are cleared and refilled by the server; idempotent (created only when absent).

CREATE TABLE IF NOT EXISTS `character_weekly_reward_progress` (
  `guid` bigint unsigned NOT NULL COMMENT 'characters.guid',
  `runId` int unsigned NOT NULL COMMENT 'per-character counter',
  `period` int unsigned NOT NULL DEFAULT '0' COMMENT 'weekly reset count since the epoch of the week the activity was completed in',
  `displaySeasonId` int unsigned NOT NULL DEFAULT '0' COMMENT 'DisplaySeason.db2 ID',
  `thresholdType` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'WeeklyRewardChestThresholdType: 1 dungeons, 3 raid, 6 world',
  `activityTierId` int unsigned NOT NULL DEFAULT '0' COMMENT 'WeeklyRewardChestActivityTier.db2 ID',
  `level` int NOT NULL DEFAULT '0' COMMENT 'keystone level, 0 below Mythic Keystone',
  `mapId` int unsigned NOT NULL DEFAULT '0',
  `encounterId` int unsigned NOT NULL DEFAULT '0' COMMENT 'DungeonEncounter.db2 ID of a raid boss, 0 for a dungeon run',
  `completionTime` bigint NOT NULL DEFAULT '0' COMMENT 'unix time',
  PRIMARY KEY (`guid`,`runId`),
  KEY `idx_period` (`guid`,`period`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `character_weekly_reward_choice` (
  `guid` bigint unsigned NOT NULL COMMENT 'characters.guid',
  `thresholdId` int unsigned NOT NULL COMMENT 'WeeklyRewardChestThreshold.db2 ID of the slot (the client claimID)',
  `rewardIndex` tinyint unsigned NOT NULL DEFAULT '0',
  `period` int unsigned NOT NULL DEFAULT '0' COMMENT 'the week the progress was earned in',
  `displaySeasonId` int unsigned NOT NULL DEFAULT '0' COMMENT 'DisplaySeason.db2 ID',
  `activityTierId` int unsigned NOT NULL DEFAULT '0' COMMENT 'WeeklyRewardChestActivityTier.db2 ID of the activity that set the slot level',
  `level` int NOT NULL DEFAULT '0' COMMENT 'the slot level (keystone level, 0 below Mythic Keystone)',
  `mapId` int unsigned NOT NULL DEFAULT '0' COMMENT 'the map whose loot the item comes from',
  `rewardType` tinyint unsigned NOT NULL DEFAULT '1' COMMENT 'CachedRewardType: 1 item, 2 currency',
  `rewardId` int unsigned NOT NULL DEFAULT '0' COMMENT 'item or currency id',
  `quantity` int unsigned NOT NULL DEFAULT '1',
  `itemContext` tinyint unsigned NOT NULL DEFAULT '0',
  `bonusListIDs` text COMMENT 'space separated ItemBonusList ids',
  `itemLevel` int unsigned NOT NULL DEFAULT '0' COMMENT 'MythicPlusSeasonRewardLevels.db2 item level of the slot',
  `generatedTime` bigint NOT NULL DEFAULT '0' COMMENT 'unix time',
  `claimed` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1: the character took this reward',
  `claimTime` bigint NOT NULL DEFAULT '0' COMMENT 'unix time',
  PRIMARY KEY (`guid`,`thresholdId`,`rewardIndex`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
