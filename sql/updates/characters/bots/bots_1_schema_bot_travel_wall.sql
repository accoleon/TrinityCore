CREATE TABLE IF NOT EXISTS `bot_travel_wall` (
  `id` int NOT NULL,
  `uimap` int NOT NULL,
  `map` int NOT NULL,
  `points` text NOT NULL,
  `is_loop` tinyint NOT NULL,
  `gate_id` int DEFAULT NULL,
  `content_key` char(16) NOT NULL,
  `src_line` varchar(64) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
