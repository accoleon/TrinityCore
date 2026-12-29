CREATE TABLE IF NOT EXISTS `character_bot_route` (
  `guid` bigint unsigned NOT NULL,
  `guide_key` varchar(255) NOT NULL DEFAULT '',
  `step` int unsigned NOT NULL DEFAULT '0',
  `step_order` int unsigned DEFAULT NULL,
  `chained` tinyint unsigned NOT NULL DEFAULT '0',
  `goal` tinyint unsigned NOT NULL DEFAULT '0',
  `giveups` text,
  `rewinds` text COMMENT 'the rewinds its quests have spent, quest=rewinds:turnin:total:relogged; each',
  `catch_up` text COMMENT 'the guide read again after a server start: build;step_order to return to;quests at work;quests that failed on the build',
  `step_played_s` int unsigned NOT NULL DEFAULT '0',
  `step_attempts` tinyint unsigned NOT NULL DEFAULT '0',
  `fail_step` int unsigned DEFAULT NULL,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_bot_route' AND COLUMN_NAME = 'rewinds') = 0,
  'ALTER TABLE `character_bot_route` ADD COLUMN `rewinds` text COMMENT ''the rewinds its quests have spent, quest=rewinds:turnin:total:relogged; each'' AFTER `giveups`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_bot_route' AND COLUMN_NAME = 'catch_up') = 0,
  'ALTER TABLE `character_bot_route` ADD COLUMN `catch_up` text COMMENT ''the guide read again after a server start: build;step_order to return to;quests at work;quests that failed on the build'' AFTER `rewinds`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
