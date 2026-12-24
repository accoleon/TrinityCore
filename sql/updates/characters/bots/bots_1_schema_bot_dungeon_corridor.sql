CREATE TABLE IF NOT EXISTS `bot_dungeon_corridor` (
  `map_id` smallint unsigned NOT NULL COMMENT 'the instance map',
  `route_id` int unsigned NOT NULL COMMENT 'bot_dungeon_route.route, 0 = the guide''s own route',
  `pull` int unsigned NOT NULL COMMENT 'the route pull the walk belongs to',
  `kind` enum('to','drag','stand') NOT NULL COMMENT 'to: from the end of the pull before through this pull''s creatures; drag: from the last creature to the stand; stand: where it is fought (one row)',
  `idx` int unsigned NOT NULL COMMENT 'the point''s place on the walk',
  `x` float NOT NULL,
  `y` float NOT NULL,
  `z` float NOT NULL,
  `half_width` float NOT NULL COMMENT 'yards the walk may lead off the line on either side',
  PRIMARY KEY (`map_id`,`route_id`,`pull`,`kind`,`idx`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='The way a dungeon party''s tank walks its pull route';
