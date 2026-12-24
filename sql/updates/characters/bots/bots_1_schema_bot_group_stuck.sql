CREATE TABLE IF NOT EXISTS `bot_group_stuck` (
  `map_id` int unsigned NOT NULL,
  `classification` varchar(32) NOT NULL,
  `detail` varchar(32) NOT NULL DEFAULT '',
  `context` text NOT NULL,
  `occurrences` int unsigned NOT NULL DEFAULT '1',
  `first_seen` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `last_seen` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `fixed` tinyint unsigned NOT NULL DEFAULT '0',
  `Decision` varchar(32) NOT NULL DEFAULT 'undecided',
  `proof` text,
  PRIMARY KEY (`map_id`,`classification`,`detail`),
  KEY `idx_last_seen` (`last_seen`),
  KEY `idx_fixed` (`fixed`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
