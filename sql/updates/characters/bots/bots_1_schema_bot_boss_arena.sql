CREATE TABLE IF NOT EXISTS `bot_boss_arena` (
  `entry` int unsigned NOT NULL,
  `radius` float NOT NULL,
  `centre_x` float DEFAULT NULL,
  `centre_y` float DEFAULT NULL,
  `centre_z` float DEFAULT NULL,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
