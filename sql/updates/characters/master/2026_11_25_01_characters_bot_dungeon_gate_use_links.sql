-- Roadmap item 1221: a dungeon run uses a gameobject or a clickable creature.
--  (1) `bot_nav_link` gains the `use` kind: the crossing walks the bot to the object named by (use_type, use_entry)
--      near mouth A, uses it (plain Use / spellclick, or the gossip menu + option when named) and is crossed when the
--      server's script has put the bot at mouth B. use_type: 'gameobject' | 'creature'; NULL columns = a physical link.
--  (2) `bot_dungeon_gate`: a boss the instance holds behind objects the party uses (Den of Nalorakk: The Hoardmonger is
--      immune until six offerings are gathered). One row per spawn entry to use; done when world state ws_id >= ws_value.
-- Den of Nalorakk (map 2825): hub Ethereal Pyre 616377 -> the dream (DreamArrival), snow Ethereal Pyre 616428 -> the hub
-- (HubArrival); the gate of The Hoardmonger 241812 is the offerings (world state 28803 'Offerings Acquired', 6 needed).
-- Idempotent: columns are added when missing; rows upsert on their unique keys.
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

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `use_type`, `use_entry`, `gossip_menu_id`, `gossip_option_id`, `comment`, `verified`, `created_by`)
VALUES
  (2825, 4480.7, -4912.0, 13.4, 4349.8, -4951.1, 104.9, 6, 0, 'use', 'gameobject', 616377, 40087, 0, 'Den of Nalorakk: the hub Ethereal Pyre, meditate -> DreamArrival (item 1221)', 1, 'slice-i1221'),
  (2825, 4583.8, -5181.0, 52.2, 4486.4, -4911.8, 13.4, 6, 0, 'use', 'gameobject', 616428, 40088, 0, 'Den of Nalorakk: the snow Ethereal Pyre (after Sentinel of Winter), meditate -> HubArrival (item 1221)', 1, 'slice-i1221')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`, `bidirectional` = `new`.`bidirectional`, `kind` = `new`.`kind`,
  `use_type` = `new`.`use_type`, `use_entry` = `new`.`use_entry`, `gossip_menu_id` = `new`.`gossip_menu_id`,
  `gossip_option_id` = `new`.`gossip_option_id`, `comment` = `new`.`comment`, `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;

INSERT INTO `bot_dungeon_gate`
  (`map_id`, `boss_entry`, `use_type`, `use_entry`, `gossip_menu_id`, `gossip_option_id`, `ws_id`, `ws_value`, `comment`)
VALUES
  (2825, 241812, 'creature', 244941, NULL, NULL, 28803, 6, 'Berry Bush (summons a Keen-Eyed Striker)'),
  (2825, 241812, 'creature', 245750, NULL, NULL, 28803, 6, 'Berry Bush'),
  (2825, 241812, 'creature', 245638, NULL, NULL, 28803, 6, 'Salmon Pool'),
  (2825, 241812, 'creature', 245698, NULL, NULL, 28803, 6, 'Salmon Pool'),
  (2825, 241812, 'creature', 245716, NULL, NULL, 28803, 6, 'Barrel of Apples (4 spawns inside the Barrel of Apples gameobjects)')
AS `new`
ON DUPLICATE KEY UPDATE
  `gossip_menu_id` = `new`.`gossip_menu_id`, `gossip_option_id` = `new`.`gossip_option_id`,
  `ws_id` = `new`.`ws_id`, `ws_value` = `new`.`ws_value`, `comment` = `new`.`comment`;
