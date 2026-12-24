CREATE TABLE IF NOT EXISTS `bot_dungeon_gate_stage` (
  `map_id` int unsigned NOT NULL,
  `boss_entry` int unsigned NOT NULL,
  `use_type` enum('gameobject','creature') NOT NULL,
  `use_entry` int unsigned NOT NULL,
  `part` enum('gathers','spends') NOT NULL,
  `ws_id` int unsigned NOT NULL COMMENT 'the world state that counts what is gathered',
  `ws_value` int NOT NULL COMMENT 'its full value: the uses of each part the gate needs',
  `wakes` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'the use calls a creature onto its user',
  `calls_entry` int unsigned NOT NULL DEFAULT '0' COMMENT 'the creature the use calls',
  `guard_entry` int unsigned NOT NULL DEFAULT '0' COMMENT 'the creature held under a crowd control before the use',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map_id`,`boss_entry`,`use_type`,`use_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bots: the stages of a dungeon gate''s uses';
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_dungeon_gate_stage' AND COLUMN_NAME = 'calls_entry') = 0,
  'ALTER TABLE `bot_dungeon_gate_stage` ADD COLUMN `calls_entry` int unsigned NOT NULL DEFAULT ''0'' COMMENT ''the creature the use calls'' AFTER `wakes`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_dungeon_gate_stage' AND COLUMN_NAME = 'guard_entry') = 0,
  'ALTER TABLE `bot_dungeon_gate_stage` ADD COLUMN `guard_entry` int unsigned NOT NULL DEFAULT ''0'' COMMENT ''the creature held under a crowd control before the use'' AFTER `calls_entry`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
