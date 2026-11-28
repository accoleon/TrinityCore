-- Roadmap item 1221: a dungeon run uses a gameobject or a clickable creature.
--  (1) `bot_nav_link` gains the `use` kind: the crossing walks the bot to the object named by (use_type, use_entry)
--      near mouth A, uses it (plain Use / spellclick, or the gossip menu + option when named) and is crossed when the
--      server's script has put the bot at mouth B. use_type: 'gameobject' | 'creature'; NULL columns = a physical link.
--  (2) `bot_dungeon_gate`: a boss the instance holds behind objects the party uses (Den of Nalorakk: The Hoardmonger is
--      immune until six offerings are gathered). One row per spawn entry to use; done when world state ws_id >= ws_value.
-- The Den of Nalorakk (map 2825) rows (the two Ethereal Pyre uses, the offering gate of The Hoardmonger 241812) come
-- from the native guide migration (item 1231), not from this file.
-- Idempotent: the column is added when missing; the table is created when missing.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_nav_link' AND COLUMN_NAME = 'use_type');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_nav_link` ADD COLUMN `use_type` VARCHAR(16) NULL DEFAULT NULL COMMENT ''kind use: gameobject | creature'' AFTER `kind`, ADD COLUMN `use_entry` INT UNSIGNED NULL DEFAULT NULL COMMENT ''kind use: the entry to use'' AFTER `use_type`, ADD COLUMN `gossip_menu_id` INT UNSIGNED NULL DEFAULT NULL COMMENT ''kind use: gossip menu to choose from (NULL = plain use / spellclick)'' AFTER `use_entry`, ADD COLUMN `gossip_option_id` INT UNSIGNED NULL DEFAULT NULL COMMENT ''kind use: the option''''s OrderIndex in that menu'' AFTER `gossip_menu_id`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

CREATE TABLE IF NOT EXISTS `bot_dungeon_gate` (
  `map_id` smallint unsigned NOT NULL COMMENT 'the instance map',
  `boss_entry` int unsigned NOT NULL COMMENT 'the creature entry of the boss the gate holds; the guide step that kills it waits',
  `use_type` varchar(16) NOT NULL COMMENT 'gameobject | creature',
  `use_entry` int unsigned NOT NULL COMMENT 'the entry of a spawn the party uses',
  `gossip_menu_id` int unsigned NULL DEFAULT NULL COMMENT 'gossip menu to choose from (NULL = plain use / spellclick)',
  `gossip_option_id` int unsigned NULL DEFAULT NULL COMMENT 'the option''s OrderIndex in that menu',
  `ws_id` int unsigned NOT NULL COMMENT 'done check: the world state id',
  `ws_value` int NOT NULL COMMENT 'done check: the gate is done when the world state reads >= this',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map_id`,`boss_entry`,`use_type`,`use_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Objects a dungeon party uses before a boss (item 1221)';
