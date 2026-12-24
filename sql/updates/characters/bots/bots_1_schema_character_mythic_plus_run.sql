CREATE TABLE IF NOT EXISTS `character_mythic_plus_run` (
  `guid` bigint unsigned NOT NULL COMMENT 'characters.guid',
  `runId` int unsigned NOT NULL COMMENT 'per-character run counter',
  `season` int NOT NULL DEFAULT '0' COMMENT 'DisplaySeason.db2 Season of the run (the season number the Mythic+ run packets carry)',
  `mapChallengeModeId` int NOT NULL DEFAULT '0' COMMENT 'MapChallengeMode.db2 id',
  `level` int unsigned NOT NULL DEFAULT '0' COMMENT 'keystone level',
  `durationMs` int NOT NULL DEFAULT '0',
  `startTime` bigint NOT NULL DEFAULT '0' COMMENT 'unix time',
  `completionTime` bigint NOT NULL DEFAULT '0' COMMENT 'unix time',
  `completedInTime` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1: finished within the MapChallengeMode timer',
  `affix1` int NOT NULL DEFAULT '0',
  `affix2` int NOT NULL DEFAULT '0',
  `affix3` int NOT NULL DEFAULT '0',
  `affix4` int NOT NULL DEFAULT '0',
  `runScore` float NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`,`runId`),
  KEY `idx_season_map` (`guid`,`season`,`mapChallengeModeId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
