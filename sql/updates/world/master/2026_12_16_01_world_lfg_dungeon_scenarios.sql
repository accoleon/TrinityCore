-- The scenario of a finder dungeon, keyed by its LFGDungeons id: raid finder wings share one map and difficulty, so
-- the (map, difficulty) key of `scenarios` cannot name each wing's scenario.
CREATE TABLE IF NOT EXISTS `lfg_dungeon_scenarios` (
  `dungeon_id` int unsigned NOT NULL COMMENT 'LFGDungeons.ID',
  `scenario_A` int unsigned NOT NULL DEFAULT '0',
  `scenario_H` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`dungeon_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- The Venomous Abyss raid finder wings (map 3004, difficulty 17): The Soulcoilers, The Essence of Venom,
-- The Serpent Warren, The Tomb of Ula'tek.
DELETE FROM `lfg_dungeon_scenarios` WHERE `dungeon_id` IN (3316, 3317, 3318, 3319);
INSERT INTO `lfg_dungeon_scenarios` (`dungeon_id`, `scenario_A`, `scenario_H`) VALUES
(3316, 3505, 3505),
(3317, 3506, 3506),
(3318, 3507, 3507),
(3319, 3508, 3508);
