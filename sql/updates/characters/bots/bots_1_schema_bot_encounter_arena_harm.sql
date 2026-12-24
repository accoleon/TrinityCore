CREATE TABLE IF NOT EXISTS `bot_encounter_arena_harm` (
  `dungeon_encounter_id` int unsigned NOT NULL COMMENT 'DungeonEncounter.db2 ID, a row of bot_encounter_arena',
  `spell_id` int unsigned NOT NULL COMMENT 'the periodic damage of a player outside the floor; its period is the time to the first strike',
  `comment` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  PRIMARY KEY (`dungeon_encounter_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
