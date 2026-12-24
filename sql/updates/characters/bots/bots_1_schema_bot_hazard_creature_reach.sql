CREATE TABLE IF NOT EXISTS `bot_hazard_creature_reach` (
  `entry` int unsigned NOT NULL,
  `reach` float NOT NULL,
  `still_only` tinyint unsigned NOT NULL DEFAULT '0',
  `from_centre` tinyint unsigned NOT NULL DEFAULT '0',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
