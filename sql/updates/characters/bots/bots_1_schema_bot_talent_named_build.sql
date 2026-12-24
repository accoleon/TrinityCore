CREATE TABLE IF NOT EXISTS `bot_talent_named_build` (
  `name` varchar(64) NOT NULL,
  `spec_id` int unsigned NOT NULL,
  `export_string` varchar(1024) NOT NULL,
  `source` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
