CREATE TABLE IF NOT EXISTS `character_bot_route` (
  `guid` bigint unsigned NOT NULL,
  `guide_key` varchar(255) NOT NULL DEFAULT '',
  `step` int unsigned NOT NULL DEFAULT '0',
  `step_order` int unsigned DEFAULT NULL,
  `chained` tinyint unsigned NOT NULL DEFAULT '0',
  `goal` tinyint unsigned NOT NULL DEFAULT '0',
  `giveups` text,
  `step_played_s` int unsigned NOT NULL DEFAULT '0',
  `step_attempts` tinyint unsigned NOT NULL DEFAULT '0',
  `fail_step` int unsigned DEFAULT NULL,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
