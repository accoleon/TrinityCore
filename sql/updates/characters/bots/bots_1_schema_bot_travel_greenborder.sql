CREATE TABLE IF NOT EXISTS `bot_travel_greenborder` (
  `id` int NOT NULL,
  `uimap_a` int NOT NULL,
  `uimap_b` int NOT NULL,
  `two_way` tinyint NOT NULL,
  `gate_id` int DEFAULT NULL,
  `content_key` char(16) NOT NULL,
  `src_line` varchar(64) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
