CREATE TABLE IF NOT EXISTS `bot_dungeon_gate` (
  `map_id` smallint unsigned NOT NULL COMMENT 'the instance map',
  `boss_entry` int unsigned NOT NULL COMMENT 'the creature entry of the boss the gate holds; the guide step that kills it waits',
  `use_type` varchar(16) NOT NULL COMMENT 'gameobject | creature',
  `use_entry` int unsigned NOT NULL COMMENT 'the entry of a spawn the party uses',
  `gossip_menu_id` int unsigned DEFAULT NULL COMMENT 'gossip menu to choose from (NULL = plain use / spellclick)',
  `gossip_option_id` int unsigned DEFAULT NULL COMMENT 'the option''s OrderIndex in that menu',
  `ws_id` int unsigned NOT NULL COMMENT 'done check: the world state id',
  `ws_value` int NOT NULL COMMENT 'done check: the gate is done when the world state reads >= this',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map_id`,`boss_entry`,`use_type`,`use_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Objects a dungeon party uses before a boss (item 1221)';
