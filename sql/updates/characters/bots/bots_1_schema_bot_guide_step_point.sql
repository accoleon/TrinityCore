CREATE TABLE IF NOT EXISTS `bot_guide_step_point` (
  `step_id` int unsigned NOT NULL,
  `idx` tinyint unsigned NOT NULL,
  `map_id` smallint unsigned NOT NULL,
  `x` float NOT NULL,
  `y` float NOT NULL,
  `z` float DEFAULT NULL,
  `source` enum('zygor','spawns') NOT NULL,
  PRIMARY KEY (`step_id`,`idx`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
