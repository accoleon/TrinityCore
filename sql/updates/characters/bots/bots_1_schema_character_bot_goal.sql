CREATE TABLE IF NOT EXISTS `character_bot_goal` (
  `guid` bigint unsigned NOT NULL,
  `goal` tinyint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
