CREATE TABLE IF NOT EXISTS `lfg_dungeon_scenarios` (
  `dungeon_id` int unsigned NOT NULL COMMENT 'LFGDungeons.ID',
  `scenario_A` int unsigned NOT NULL DEFAULT '0',
  `scenario_H` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`dungeon_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
