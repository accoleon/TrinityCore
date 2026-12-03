-- Mythic+ keystones and runs.
-- `item_instance_modifiers` gains the keystone item modifiers (challenge map, keystone level, the four affixes), so a
-- Mythic Keystone keeps its dungeon, level and affixes across a save and a relog.
-- `character_mythic_plus_run`: one row per finished keystone run of a character; SMSG_MYTHIC_PLUS_ALL_MAP_STATS
-- answers the season best per map from it.
-- Idempotent: each column is added only when missing, the table only when absent.

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeMapID');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeMapID` int unsigned DEFAULT ''0'' AFTER `artifactKnowledgeLevel`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeKeystoneLevel');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeKeystoneLevel` int unsigned DEFAULT ''0'' AFTER `challengeMapID`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix1');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix1` int unsigned DEFAULT ''0'' AFTER `challengeKeystoneLevel`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix2');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix2` int unsigned DEFAULT ''0'' AFTER `challengeAffix1`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix3');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix3` int unsigned DEFAULT ''0'' AFTER `challengeAffix2`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix4');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix4` int unsigned DEFAULT ''0'' AFTER `challengeAffix3`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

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
