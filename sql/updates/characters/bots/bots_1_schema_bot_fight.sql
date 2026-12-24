CREATE TABLE IF NOT EXISTS `bot_fight` (
  `id` bigint unsigned NOT NULL,
  `guid` bigint unsigned NOT NULL,
  `level` tinyint unsigned NOT NULL DEFAULT '0',
  `spec` int unsigned NOT NULL DEFAULT '0',
  `map` int unsigned NOT NULL DEFAULT '0',
  `quest_id` int unsigned NOT NULL DEFAULT '0',
  `started_at` datetime NOT NULL,
  `duration_ms` int unsigned NOT NULL DEFAULT '0',
  `outcome` enum('won','died','retreated','retreat_died','evaded') COLLATE utf8mb4_unicode_ci NOT NULL,
  `peak_pressure` float NOT NULL DEFAULT '0',
  `peak_bucket` tinyint unsigned DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_guid_started` (`guid`,`started_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
