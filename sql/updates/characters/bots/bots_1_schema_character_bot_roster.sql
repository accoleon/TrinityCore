CREATE TABLE IF NOT EXISTS `character_bot_roster` (
  `guid` bigint unsigned NOT NULL,
  `account_id` int unsigned NOT NULL DEFAULT '0',
  `enabled` tinyint unsigned NOT NULL DEFAULT '1',
  `last_login` timestamp NULL DEFAULT NULL,
  `last_logout` timestamp NULL DEFAULT NULL,
  `mode` enum('auto','staged') NOT NULL DEFAULT 'auto',
  `avg_item_level` float NOT NULL DEFAULT '0',
  `gear_pinned` tinyint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`),
  KEY `idx_enabled` (`enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
