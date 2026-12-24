CREATE TABLE IF NOT EXISTS `bot_stopped` (
  `guid` bigint unsigned NOT NULL,
  `kind` enum('quest','route') NOT NULL DEFAULT 'quest',
  `guide_key` varchar(255) NOT NULL DEFAULT '',
  `step` int unsigned NOT NULL DEFAULT '0',
  `quest_id` int unsigned NOT NULL DEFAULT '0',
  `reason` varchar(64) NOT NULL DEFAULT '',
  `detail` text,
  `attempts` tinyint unsigned NOT NULL DEFAULT '0',
  `build` varchar(64) NOT NULL DEFAULT '',
  `stopped_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
