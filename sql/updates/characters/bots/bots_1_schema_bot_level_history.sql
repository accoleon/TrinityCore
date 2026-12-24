CREATE TABLE IF NOT EXISTS `bot_level_history` (
  `guid` bigint unsigned NOT NULL,
  `level` tinyint unsigned NOT NULL,
  `played_s` int unsigned NOT NULL DEFAULT '0',
  `reached_at` datetime NOT NULL,
  `name` varchar(24) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`guid`,`level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
