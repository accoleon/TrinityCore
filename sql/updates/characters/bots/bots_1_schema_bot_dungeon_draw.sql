CREATE TABLE IF NOT EXISTS `bot_dungeon_draw` (
  `map_id` INT UNSIGNED NOT NULL COMMENT 'the instance map',
  `route` INT UNSIGNED NOT NULL COMMENT 'bot_dungeon_route.route',
  `pull` INT UNSIGNED NOT NULL COMMENT 'the route pull a gather of the log begins with (bot_dungeon_route_pull.pull)',
  `log_sec` FLOAT NOT NULL COMMENT 'second of the key in that log at which the party struck the gather first',
  PRIMARY KEY (`map_id`, `route`, `pull`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bots: when the log of a keystone route began each gather (BotGatherSpare)';
