CREATE TABLE IF NOT EXISTS `bot_talent_override` (
  `guid` bigint unsigned NOT NULL,
  `build_name` varchar(1024) NOT NULL,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
