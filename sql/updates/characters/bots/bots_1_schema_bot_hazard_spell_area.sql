CREATE TABLE IF NOT EXISTS `bot_hazard_spell_area` (
  `trigger_spell_id` int unsigned NOT NULL,
  `trigger_kind` enum('aura','cast','cast_spots','cast_line','cast_members','ground_hold') NOT NULL,
  `area_spell_id` int unsigned NOT NULL,
  `gather_entry` int unsigned NOT NULL DEFAULT '0',
  `area_yd` float NOT NULL DEFAULT '0' COMMENT 'the area radius when the area spell names none (a scripted area), 0: the spell''s',
  `drop_edge` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'the bearer carries the aura to the outer edge of the floor, away from earlier drops',
  `by_centre` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1: strikes by the player centre, its combat reach not added',
  `launch_ms` smallint unsigned NOT NULL DEFAULT '0',
  `comment` varchar(160) NOT NULL DEFAULT '',
  PRIMARY KEY (`trigger_spell_id`,`trigger_kind`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_hazard_spell_area' AND COLUMN_NAME = 'by_centre') = 0,
  'ALTER TABLE `bot_hazard_spell_area` ADD COLUMN `by_centre` tinyint unsigned NOT NULL DEFAULT ''0'' COMMENT ''1: strikes by the player centre, its combat reach not added'' AFTER `drop_edge`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_hazard_spell_area' AND COLUMN_NAME = 'launch_ms') = 0,
  'ALTER TABLE `bot_hazard_spell_area` ADD COLUMN `launch_ms` smallint unsigned NOT NULL DEFAULT ''0'' AFTER `by_centre`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
ALTER TABLE `bot_hazard_spell_area` MODIFY `trigger_kind` enum('aura','cast','cast_spots','cast_line','cast_members','ground_hold') NOT NULL;
