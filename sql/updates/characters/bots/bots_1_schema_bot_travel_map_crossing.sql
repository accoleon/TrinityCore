CREATE TABLE IF NOT EXISTS `bot_travel_map_crossing` (
  `content_key` char(16) NOT NULL COMMENT 'bot_travel_edge.content_key',
  `src_z` float NOT NULL COMMENT 'floor at the edge source',
  `dst_z` float NOT NULL COMMENT 'floor at the edge destination',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`content_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
