CREATE TABLE IF NOT EXISTS `bot_dungeon_pace` (
  `map_id` INT UNSIGNED NOT NULL COMMENT 'the instance map',
  `route` INT UNSIGNED NOT NULL COMMENT 'bot_dungeon_route.route',
  `log_sec` INT UNSIGNED NOT NULL COMMENT 'second of the key in the log the route is taken from',
  `forces` INT UNSIGNED NOT NULL COMMENT 'the enemy forces it had then',
  `bosses` INT UNSIGNED NOT NULL COMMENT 'and the bosses it had killed',
  `pace` FLOAT NOT NULL COMMENT 'our parties'' seconds from there to the end of the route over the log''s, at key level 20',
  PRIMARY KEY (`map_id`, `route`, `log_sec`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bots: how far the log of a keystone route was at each second (BotGatherSpare)';
