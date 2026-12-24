CREATE TABLE IF NOT EXISTS `bot_guide_class` (
  `guide` varchar(255) NOT NULL,
  `class` tinyint unsigned NOT NULL,
  `source` varchar(16) NOT NULL,
  PRIMARY KEY (`guide`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
