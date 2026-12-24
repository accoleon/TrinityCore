CREATE TABLE IF NOT EXISTS `bot_travel_floor` (
  `id` int NOT NULL,
  `uimap` int NOT NULL,
  `name` varchar(128) NOT NULL,
  `floor` smallint NOT NULL,
  `is_default` tinyint NOT NULL,
  `content_key` char(16) NOT NULL,
  `src_line` varchar(64) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_uimap` (`uimap`),
  KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
