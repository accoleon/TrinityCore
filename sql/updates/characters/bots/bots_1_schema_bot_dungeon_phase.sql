CREATE TABLE IF NOT EXISTS `bot_dungeon_phase` (
  `map_id` INT UNSIGNED NOT NULL COMMENT 'the instance map',
  `route` INT UNSIGNED NOT NULL COMMENT 'bot_dungeon_route.route, 0 = the route with no name',
  `ordinal` INT UNSIGNED NOT NULL COMMENT 'the phase''s place in the route, from 1',
  `kind` TINYINT UNSIGNED NOT NULL COMMENT '0 = a gather, 1 = a boss, 2 = a way, 3 = a phase of the boss''s fight',
  `name` VARCHAR(64) NOT NULL COMMENT 'its name in the guide',
  `chain` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'of a gather: bot_dungeon_pull_chain.chain, 0 = the route pulls of `pulls`',
  `pulls` VARCHAR(255) NOT NULL DEFAULT '' COMMENT 'of a gather without a chain: its route pulls, comma separated',
  `entry` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the boss',
  `x` FLOAT NOT NULL DEFAULT 0 COMMENT 'where the tank stops and fights a gather',
  `y` FLOAT NOT NULL DEFAULT 0,
  `z` FLOAT NOT NULL DEFAULT 0,
  `radius` FLOAT NOT NULL DEFAULT 0 COMMENT 'of a gather: a tank within this many yards of the point is at it, 0 = 10',
  `begins_on` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'of a phase of a fight: 1 = a cast, 2 = an aura, 3 = a health share',
  `begins_value` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the spell, or the percent',
  PRIMARY KEY (`map_id`, `route`, `ordinal`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bots: the phases of a dungeon route in its order';
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_dungeon_phase' AND COLUMN_NAME = 'radius') = 0,
  'ALTER TABLE `bot_dungeon_phase` ADD COLUMN `radius` FLOAT NOT NULL DEFAULT 0 COMMENT ''of a gather: a tank within this many yards of the point is at it, 0 = 10'' AFTER `z`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
