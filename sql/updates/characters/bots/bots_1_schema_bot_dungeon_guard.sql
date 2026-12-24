CREATE TABLE IF NOT EXISTS `bot_dungeon_guard` (
  `map_id` INT UNSIGNED NOT NULL COMMENT 'the instance map',
  `route` INT UNSIGNED NOT NULL COMMENT 'bot_dungeon_route.route, 0 = the route with no name',
  `window` INT UNSIGNED NOT NULL COMMENT 'the window''s place in the key',
  `anchor` TINYINT UNSIGNED NOT NULL COMMENT '0: the stand of the gather that holds a route pull, 1: a boss''s first blow',
  `anchor_id` INT UNSIGNED NOT NULL COMMENT 'the route pull, or the boss''s creature entry',
  `anchor_ms` INT SIGNED NOT NULL DEFAULT 0 COMMENT 'the window starts this long after the anchor (negative: before it)',
  `spec` INT UNSIGNED NOT NULL COMMENT 'ChrSpecialization of the member',
  `step` INT UNSIGNED NOT NULL COMMENT 'the use''s place among the member''s in the window',
  `action` TINYINT UNSIGNED NOT NULL COMMENT '0: a spell, 1: a health potion, 2: a healthstone',
  `spell` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the spell of action 0, else 0',
  `target_spec` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'ChrSpecialization of the member it is cast on, 0: the member itself or no target',
  `offset_ms` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the use''s moment, from the window''s start',
  PRIMARY KEY (`map_id`, `route`, `window`, `spec`, `step`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bots: when each member of a keystone party uses its defensives, externals and healing cooldowns';
