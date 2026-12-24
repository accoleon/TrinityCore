CREATE TABLE IF NOT EXISTS `bot_dungeon_burst` (
  `map_id` INT UNSIGNED NOT NULL COMMENT 'the instance map',
  `route` INT UNSIGNED NOT NULL COMMENT 'bot_dungeon_route.route, 0 = the route with no name',
  `window` INT UNSIGNED NOT NULL COMMENT 'the window''s place in the key',
  `anchor` TINYINT UNSIGNED NOT NULL COMMENT '0: the stand of the gather that holds a route pull, 1: a boss''s first blow',
  `anchor_id` INT UNSIGNED NOT NULL COMMENT 'the route pull, or the boss''s creature entry',
  `anchor_s` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the window starts this many seconds after the anchor',
  `spec` INT UNSIGNED NOT NULL COMMENT 'ChrSpecialization of the member',
  `step` INT UNSIGNED NOT NULL COMMENT 'the press''s place among the member''s in the window',
  `action` TINYINT UNSIGNED NOT NULL COMMENT '0: a spell, 1: a damage potion, 2: the on-use trinket, 3: the raid haste',
  `spell` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the spell of action 0, else 0',
  `offset_ms` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the press''s moment, from the window''s start',
  PRIMARY KEY (`map_id`, `route`, `window`, `spec`, `step`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bots: when a keystone party presses its major cooldowns together';
