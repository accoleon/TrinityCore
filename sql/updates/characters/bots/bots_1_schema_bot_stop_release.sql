CREATE TABLE IF NOT EXISTS `bot_stop_release` (
  `guid` bigint unsigned NOT NULL,
  `guide_key` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `step` int unsigned NOT NULL DEFAULT '0',
  `quest_id` int unsigned NOT NULL DEFAULT '0',
  `reason` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `stop_build` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `release_build` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `released_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
