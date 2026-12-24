CREATE TABLE IF NOT EXISTS `bot_dungeon_avoid` (
  `map_id` smallint unsigned NOT NULL COMMENT 'the instance map',
  `route_id` int unsigned NOT NULL COMMENT 'bot_dungeon_route.route, 0 = the guide''s own route',
  `spawn_id` bigint unsigned NOT NULL COMMENT 'creature.guid of a creature the route leaves standing',
  `keep_yd` float NOT NULL COMMENT 'yards the tank and the pack behind it keep from it',
  PRIMARY KEY (`map_id`,`route_id`,`spawn_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Creatures a dungeon route keeps away from';
