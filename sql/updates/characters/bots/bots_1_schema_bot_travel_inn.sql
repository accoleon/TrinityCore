CREATE TABLE IF NOT EXISTS `bot_travel_inn` (
  `id` int NOT NULL,
  `uimap` int NOT NULL,
  `floor` smallint DEFAULT NULL,
  `map` int NOT NULL,
  `x` float NOT NULL,
  `y` float NOT NULL,
  `faction` tinyint NOT NULL,
  `npcid` int NOT NULL,
  `name` varchar(128) NOT NULL,
  `npc` varchar(128) NOT NULL,
  `spawn_found` tinyint DEFAULT NULL,
  `content_key` char(16) NOT NULL,
  `src_line` varchar(64) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_uimap` (`uimap`),
  KEY `idx_content_key` (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
