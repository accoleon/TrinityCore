CREATE TABLE IF NOT EXISTS `bot_travel_zone_meta` (
  `id` int NOT NULL,
  `scope` varchar(16) NOT NULL,
  `uimap` int NOT NULL,
  `dark` tinyint DEFAULT NULL,
  `flyable` tinyint DEFAULT NULL,
  `hostile` tinyint DEFAULT NULL,
  `ms` text,
  `runspeed` float DEFAULT NULL,
  `flyspeed` float DEFAULT NULL,
  `raw` text,
  `content_key` char(16) NOT NULL,
  `src_line` varchar(64) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
