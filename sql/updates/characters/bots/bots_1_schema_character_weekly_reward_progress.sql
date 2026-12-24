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
