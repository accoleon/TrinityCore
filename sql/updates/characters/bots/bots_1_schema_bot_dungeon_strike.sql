CREATE TABLE IF NOT EXISTS `bot_dungeon_strike` (
  `map_id` INT UNSIGNED NOT NULL COMMENT 'the instance map',
  `route` INT UNSIGNED NOT NULL COMMENT 'bot_dungeon_route.route, 0 = the route with no name',
  `pull` INT UNSIGNED NOT NULL COMMENT 'the first route pull of the gather',
  `last_pull` INT UNSIGNED NOT NULL COMMENT 'and its last one',
  `spec` INT UNSIGNED NOT NULL COMMENT 'ChrSpecialization of the damage dealer',
  `step` INT UNSIGNED NOT NULL COMMENT 'the kind''s place in the member''s order',
  `entry` INT UNSIGNED NOT NULL COMMENT 'the creature entry it strikes',
  `lasts_ms` INT UNSIGNED NOT NULL COMMENT 'how long it stays on that kind',
  `to_death` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = and until the creature it strikes is dead',
  PRIMARY KEY (`map_id`, `route`, `pull`, `spec`, `step`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bots: the kinds of creature each damage dealer of a keystone party strikes in turn at a gather';
